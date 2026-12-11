/**
 * Skali v0.1 — Offline ESP32-C6 Urine-Strip Optical Data Logger & Screening Scaffold
 *
 * STATUS: DESIGN STAGE — Hardware and clinical performance NOT YET TESTED.
 * This starter firmware implements:
 *   1. Exact ESP32-C6 GPIO/I2C initialization matching hardware/kicad/skali_reader.kicad_sch.
 *   2. Dark-offset subtraction (LED OFF read subtracted from LED ON read).
 *   3. White-reference calibration (Tray Position 0) stored in RAM for chromaticity normalization.
 *   4. Structured USB-Serial CSV logging for Phase 1 Kampala bench dataset collection.
 *   5. Placeholder hook for compiled emlearn C99 inference header (Phase 1 -> Phase 2).
 *
 * CLINICAL GUARDRAIL:
 *   This is an open-source research screening prototype. Urine dipstick reflectance
 *   cannot replace laboratory blood HbA1c, fasting plasma glucose, or clinical diagnosis.
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_TCS34725.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "skali_config.h"

// Uncomment once a real bench dataset has trained and exported ml/exported/skali_model.h:
// #include "skali_model.h"

Adafruit_TCS34725 tcs(TCS34725_INTEGRATIONTIME_154MS, TCS34725_GAIN_4X);
Adafruit_SSD1306 oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

struct RgbReading {
    float r;
    float g;
    float b;
    float c;
};

static bool g_sensor_ok = false;
static bool g_oled_ok = false;
static bool g_calibrated = false;
static RgbReading g_white_ref = {1.0f, 1.0f, 1.0f, 1.0f};
static size_t g_active_pad = 1;  // Default to Pad 1 (GLUCOSE) after White Ref
static uint32_t g_sample_seq = 0;

static void setSensorLed(bool on) {
    bool level = SENSOR_LED_ACTIVE_HIGH ? on : !on;
    digitalWrite(PIN_SENS_LED, level ? HIGH : LOW);
}

static void beep(uint16_t freq_hz, uint16_t duration_ms) {
    tone(PIN_BUZZER_OUT, freq_hz, duration_ms);
    delay(duration_ms);
    noTone(PIN_BUZZER_OUT);
}

static void showOled(const char* line1, const char* line2, const char* line3, const char* line4) {
    if (!g_oled_ok) return;
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(0, 0);   oled.println(line1);
    oled.drawFastHLine(0, 10, OLED_WIDTH, SSD1306_WHITE);
    oled.setCursor(0, 16);  oled.println(line2);
    oled.setCursor(0, 32);  oled.println(line3);
    oled.setCursor(0, 48);  oled.println(line4);
    oled.display();
}

static RgbReading readAveragedRaw(bool led_on) {
    setSensorLed(led_on);
    delay(LED_SETTLE_MS);

    double sr = 0, sg = 0, sb = 0, sc = 0;
    for (int i = 0; i < MULTI_SAMPLE_N; ++i) {
        uint16_t r, g, b, c;
        tcs.getRawData(&r, &g, &b, &c);
        sr += r;
        sg += g;
        sb += b;
        sc += c;
    }
    return {
        static_cast<float>(sr / MULTI_SAMPLE_N),
        static_cast<float>(sg / MULTI_SAMPLE_N),
        static_cast<float>(sb / MULTI_SAMPLE_N),
        static_cast<float>(sc / MULTI_SAMPLE_N)
    };
}

/**
 * Captures dark-subtracted optical reading:
 *   net_channel = max(1.0, lit_channel - dark_channel)
 * Ensures ambient stray light leakage through the strip slot is measured and removed.
 */
static void captureOpticalSample(RgbReading& dark_out, RgbReading& lit_out, RgbReading& net_out) {
    digitalWrite(PIN_STATUS_LED, HIGH);
    dark_out = readAveragedRaw(false);
    lit_out  = readAveragedRaw(true);
    setSensorLed(false);
    digitalWrite(PIN_STATUS_LED, LOW);

    net_out.r = max(1.0f, lit_out.r - dark_out.r);
    net_out.g = max(1.0f, lit_out.g - dark_out.g);
    net_out.b = max(1.0f, lit_out.b - dark_out.b);
    net_out.c = max(1.0f, lit_out.c - dark_out.c);
}

static void runWhiteCalibration() {
    showOled("SKALI v0.1 [CAL]", "Align Tray -> 0 REF", "Measuring dark + lit", "Keep box closed...");
    RgbReading dark_r, lit_r, net_r;
    captureOpticalSample(dark_r, lit_r, net_r);
    g_white_ref = net_r;
    g_calibrated = true;
    beep(1800, 120);

    Serial.printf("# CAL_WHITE_REF,r=%.2f,g=%.2f,b=%.2f,c=%.2f,dark_c=%.2f\n",
                  g_white_ref.r, g_white_ref.g, g_white_ref.b, g_white_ref.c, dark_r.c);

    char buf[32];
    snprintf(buf, sizeof(buf), "C=%.0f (Dark=%.0f)", g_white_ref.c, dark_r.c);
    showOled("SKALI v0.1 [CAL OK]", buf, "Slide to Pad 1 GLU", "Press CAPTURE");
}

static void runPadCapture() {
    if (!g_calibrated) {
        beep(600, 200);
        showOled("SKALI v0.1 [WARN]", "Not calibrated yet!", "Align Tray -> 0 REF", "Press CAL first");
        return;
    }

    const PadSpec& pad = SKALI_PADS[g_active_pad];
    char hdr[32];
    snprintf(hdr, sizeof(hdr), "READ PAD %u: %s", pad.index, pad.name);
    showOled("SKALI v0.1 [READ]", hdr, "Sampling 8x frames", "Offline logger...");

    RgbReading dark_r, lit_r, net_r;
    captureOpticalSample(dark_r, lit_r, net_r);

    // White-reference normalized reflectance (0.0 .. ~1.2)
    float r_norm = net_r.r / g_white_ref.r;
    float g_norm = net_r.g / g_white_ref.g;
    float b_norm = net_r.b / g_white_ref.b;
    float c_norm = net_r.c / g_white_ref.c;

    // Normalized chromaticity ratios (invariant to small LED drift)
    float sum_rgb = max(1e-4f, r_norm + g_norm + b_norm);
    float r_chr = r_norm / sum_rgb;
    float g_chr = g_norm / sum_rgb;
    float b_chr = b_norm / sum_rgb;

    ++g_sample_seq;

    // Emit clean machine-readable CSV row matching ml/train_emlearn.py schema
    Serial.printf("%lu,%lu,%u,%s,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",
                  static_cast<unsigned long>(g_sample_seq),
                  static_cast<unsigned long>(millis()),
                  pad.index, pad.name,
                  dark_r.r, dark_r.g, dark_r.b, dark_r.c,
                  net_r.r, net_r.g, net_r.b, net_r.c,
                  r_norm, g_norm, b_norm, c_norm,
                  r_chr, g_chr, b_chr);

    char l2[32], l3[32];
    snprintf(l2, sizeof(l2), "Rn=%.2f Gn=%.2f Bn=%.2f", r_norm, g_norm, b_norm);
    snprintf(l3, sizeof(l3), "Seq #%lu Logged CSV", static_cast<unsigned long>(g_sample_seq));
    showOled(hdr, l2, l3, "Research Mode Only");
    beep(2200, 90);

    // Advance to next analyte pad (1 -> 2 -> 3 -> 4 -> 1)
    g_active_pad = (g_active_pad + 1 >= SKALI_NUM_PADS) ? 1 : (g_active_pad + 1);
}

static bool buttonPressed(int pin) {
    if (digitalRead(pin) == LOW) {
        delay(35);  // Simple debounce paired with hardware C3/C4 (100 nF)
        if (digitalRead(pin) == LOW) {
            while (digitalRead(pin) == LOW) { delay(10); }
            return true;
        }
    }
    return false;
}

void setup() {
    Serial.begin(115200);
    delay(400);

    pinMode(PIN_SENS_LED, OUTPUT);
    setSensorLed(false);
    pinMode(PIN_STATUS_LED, OUTPUT);
    digitalWrite(PIN_STATUS_LED, LOW);
    pinMode(PIN_BUZZER_OUT, OUTPUT);
    pinMode(PIN_BTN_CAPTURE, INPUT_PULLUP);
    pinMode(PIN_BTN_CAL, INPUT_PULLUP);

    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

    g_oled_ok = oled.begin(SSD1306_SWITCHCAPVCC, I2C_ADDR_OLED);
    g_sensor_ok = tcs.begin(I2C_ADDR_TCS34725, &Wire);

    Serial.println("# SKALI v0.1 — DESIGN STAGE BENCH DATA LOGGER (NOT CLINICALLY VALIDATED)");
    Serial.println("seq,ms,pad_idx,pad_name,dark_r,dark_g,dark_b,dark_c,net_r,net_g,net_b,net_c,r_norm,g_norm,b_norm,c_norm,r_chr,g_chr,b_chr");

    if (!g_sensor_ok) {
        Serial.println("# ERROR: TCS34725 not detected at 0x29. Verify 3.3V power and GPIO6/GPIO7 wiring.");
        showOled("SKALI v0.1 [ERR]", "TCS34725 missing!", "Check 3.3V & I2C", "SDA=IO6 SCL=IO7");
        return;
    }

    showOled("SKALI v0.1 [READY]", "Design Stage Logger", "1. Align 0->Press CAL", "2. Slide -> CAPTURE");
    beep(1600, 80);
}

void loop() {
    if (!g_sensor_ok) {
        delay(500);
        return;
    }

    if (buttonPressed(PIN_BTN_CAL)) {
        runWhiteCalibration();
    } else if (buttonPressed(PIN_BTN_CAPTURE)) {
        runPadCapture();
    }

    // Optional serial commands for bench automation: 'c' = calibrate, 'r' = read pad
    if (Serial.available()) {
        char cmd = Serial.read();
        if (cmd == 'c' || cmd == 'C') runWhiteCalibration();
        if (cmd == 'r' || cmd == 'R') runPadCapture();
    }
}
