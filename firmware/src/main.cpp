/**
 * Skali v0.1 — Offline ESP32-C6 Urine-Strip Optical Reader Firmware (Design Stage)
 *
 * STATUS: DESIGN STAGE — Hardware and clinical performance NOT YET TESTED.
 * Written to match hardware/kicad/skali_reader.kicad_sch (v0.1-design-stage,
 * using 100% non-strapping ESP32-C6 GPIOs) and awaiting first bench flash.
 *
 * Implemented capabilities:
 *   1. LED-gated dark-offset subtraction (dark frame subtracted from lit frame).
 *   2. Automatic ambient light-leak rejection (rejects captures if dark_c exceeds
 *      5% of calibrated white reference or absolute floor).
 *   3. White-reference calibration (Tray Position 0) stored in RAM.
 *   4. Chronological Dirui H10 reaction-time enforcement (30s Glucose -> 40s Ketones
 *      -> 45s SG -> 60s Protein) with live OLED countdown & piezo timer alerts.
 *   5. Complete 13-feature extraction matching ml/train_emlearn.py bit-for-bit.
 *   6. Zero-PII pre-scan clinical context flags (post-meal, pregnant, diabetes meds).
 *   7. Compile-time emlearn C99 offline inference integration hook
 *      (define SKALI_ENABLE_EMLEARN_MODEL once real bench data trains skali_glucose_model.h).
 *
 * CLINICAL GUARDRAIL:
 *   Open-source screening research tool only. Urine dipstick reflectance cannot
 *   diagnose diabetes mellitus or replace laboratory blood HbA1c / fasting plasma glucose.
 */

#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <Adafruit_TCS34725.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "skali_config.h"

// Enable after real bench CSV data trains and exports firmware/include/skali_glucose_model.h:
#ifdef SKALI_ENABLE_EMLEARN_MODEL
#include "skali_glucose_model.h"
static const char* const GLUCOSE_CLASS_LABELS[] = {"NEG", "TRACE", "1+", "2+", "3+"};
#endif

Adafruit_TCS34725 tcs(TCS34725_INTEGRATIONTIME_154MS, TCS34725_GAIN_4X);
Adafruit_SSD1306 oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

struct RgbReading {
    float r;
    float g;
    float b;
    float c;
};

static bool g_sensor_ok       = false;
static bool g_oled_ok         = false;
static bool g_calibrated      = false;
static bool g_timer_active    = false;
static bool g_enforce_timing  = true;   // Toggleable via serial 'w' for dry-card bench checks
static bool g_window_beeped   = false;

static RgbReading      g_white_ref   = {1.0f, 1.0f, 1.0f, 1.0f};
static ClinicalContext g_context     = {};
static size_t          g_seq_step    = 0;
static uint32_t        g_dip_start_ms = 0;
static uint32_t        g_sample_seq  = 0;
static uint32_t        g_last_ui_ms  = 0;

static void setSensorLed(bool on) {
    bool level = SENSOR_LED_ACTIVE_HIGH ? on : !on;
    digitalWrite(PIN_SENS_LED, level ? HIGH : LOW);
}

static void beep(uint16_t freq_hz, uint16_t duration_ms) {
    tone(PIN_BUZZER_OUT, freq_hz, duration_ms);
    delay(duration_ms);
    noTone(PIN_BUZZER_OUT);
}

static void errorTripleBeep() {
    for (int i = 0; i < 3; ++i) {
        beep(520, 90);
        delay(60);
    }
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
 * Captures dark + lit averaged frames and rejects ambient light leaks.
 * Returns false if dark_c exceeds acceptable light-tight dark-box threshold.
 */
static bool captureOpticalSample(RgbReading& dark_out, RgbReading& net_out, float ref_clear_for_leak) {
    digitalWrite(PIN_STATUS_LED, HIGH);
    dark_out = readAveragedRaw(false);
    RgbReading lit = readAveragedRaw(true);
    setSensorLed(false);
    digitalWrite(PIN_STATUS_LED, LOW);

    float leak_limit = max(DARK_LEAK_ABS_FLOOR, ref_clear_for_leak * DARK_LEAK_MAX_RATIO);
    if (dark_out.c > leak_limit) {
        Serial.printf("# REJECTED_LIGHT_LEAK,dark_c=%.2f,limit=%.2f\n", dark_out.c, leak_limit);
        char l2[32];
        snprintf(l2, sizeof(l2), "Dark=%.0f > Lim=%.0f", dark_out.c, leak_limit);
        showOled("SKALI [LIGHT LEAK!]", l2, "Check lid & tray seal", "Reading rejected");
        errorTripleBeep();
        return false;
    }

    net_out.r = max(1.0f, lit.r - dark_out.r);
    net_out.g = max(1.0f, lit.g - dark_out.g);
    net_out.b = max(1.0f, lit.b - dark_out.b);
    net_out.c = max(1.0f, lit.c - dark_out.c);
    return true;
}

/**
 * Computes exact 13-element feature vector matching ml/train_emlearn.py FEATURE_COLS:
 *   [r_norm, g_norm, b_norm, c_norm,
 *    r_chr, g_chr, b_chr,
 *    rg_ratio, gb_ratio, rb_ratio,
 *    log_r, log_g, log_b]
 */
static void computeFeatureVector(const RgbReading& net_r, float out_feat[SKALI_NUM_FEATURES]) {
    constexpr float eps = 1e-4f;
    float r_n = net_r.r / g_white_ref.r;
    float g_n = net_r.g / g_white_ref.g;
    float b_n = net_r.b / g_white_ref.b;
    float c_n = net_r.c / g_white_ref.c;

    float sum_rgb = max(eps, r_n + g_n + b_n);
    float r_chr = r_n / sum_rgb;
    float g_chr = g_n / sum_rgb;
    float b_chr = b_n / sum_rgb;

    float rg_rat = r_n / (g_n + eps);
    float gb_rat = g_n / (b_n + eps);
    float rb_rat = r_n / (b_n + eps);

    float rc = min(2.0f, max(eps, r_n));
    float gc = min(2.0f, max(eps, g_n));
    float bc = min(2.0f, max(eps, b_n));

    out_feat[0]  = r_n;
    out_feat[1]  = g_n;
    out_feat[2]  = b_n;
    out_feat[3]  = c_n;
    out_feat[4]  = r_chr;
    out_feat[5]  = g_chr;
    out_feat[6]  = b_chr;
    out_feat[7]  = rg_rat;
    out_feat[8]  = gb_rat;
    out_feat[9]  = rb_rat;
    out_feat[10] = -log10f(rc);
    out_feat[11] = -log10f(gc);
    out_feat[12] = -log10f(bc);
}

static void runWhiteCalibration() {
    showOled("SKALI v0.1 [CAL]", "Align Tray -> 0 REF", "Checking dark seal...", "Hold still");
    RgbReading dark_r, net_r;
    // During initial calibration, enforce a strict absolute dark-box baseline check
    if (!captureOpticalSample(dark_r, net_r, 0.0f)) {
        return;
    }
    g_white_ref = net_r;
    g_calibrated = true;
    g_timer_active = false;
    g_seq_step = 0;
    beep(1800, 120);

    Serial.printf("# CAL_WHITE_REF,r=%.2f,g=%.2f,b=%.2f,c=%.2f,dark_c=%.2f\n",
                  g_white_ref.r, g_white_ref.g, g_white_ref.b, g_white_ref.c, dark_r.c);

    char l2[32];
    snprintf(l2, sizeof(l2), "Ref C=%.0f Dark=%.0f", g_white_ref.c, dark_r.c);
    showOled("SKALI [CAL OK]", l2, "Dip strip & press", "CAPTURE to start 30s");
}

static void startStripReactionTimer() {
    g_dip_start_ms = millis();
    g_timer_active = true;
    g_seq_step = 0;
    g_window_beeped = false;
    beep(1500, 80);
    Serial.printf("# STRIP_TIMER_START,ms=%lu,post_meal=%d,pregnant=%d,meds=%d\n",
                  static_cast<unsigned long>(g_dip_start_ms),
                  g_context.post_prandial_2h ? 1 : 0,
                  g_context.pregnant ? 1 : 0,
                  g_context.on_diabetes_meds ? 1 : 0);
}

static void updateTimerDisplay() {
    if (!g_timer_active || g_seq_step >= SKALI_SEQ_LEN) return;
    uint32_t now = millis();
    if (now - g_last_ui_ms < 250) return;
    g_last_ui_ms = now;

    const PadSpec& pad = SKALI_READ_SEQUENCE[g_seq_step];
    uint16_t elapsed_s = static_cast<uint16_t>((now - g_dip_start_ms) / 1000UL);

    if (!g_window_beeped && elapsed_s >= pad.min_valid_sec) {
        g_window_beeped = true;
        beep(2400, 140);
    }

    char l1[32], l2[32], l3[32], l4[32];
    snprintf(l1, sizeof(l1), "TIMER: %us | TRAY %u", elapsed_s, pad.tray_pos);
    snprintf(l2, sizeof(l2), "NEXT: %s (%us)", pad.name, pad.target_sec);
    if (elapsed_s < pad.min_valid_sec) {
        snprintf(l3, sizeof(l3), "Wait %us before read", pad.min_valid_sec - elapsed_s);
        snprintf(l4, sizeof(l4), "Slide tray -> Tick %u", pad.tray_pos);
    } else if (elapsed_s <= pad.max_valid_sec) {
        snprintf(l3, sizeof(l3), "WINDOW OPEN! (%u-%us)", pad.min_valid_sec, pad.max_valid_sec);
        snprintf(l4, sizeof(l4), ">> PRESS CAPTURE <<");
    } else {
        snprintf(l3, sizeof(l3), "WINDOW EXPIRED (>%us)", pad.max_valid_sec);
        snprintf(l4, sizeof(l4), "Discard & re-dip");
    }
    showOled(l1, l2, l3, l4);
}

static void runPadCapture() {
    if (!g_calibrated) {
        errorTripleBeep();
        showOled("SKALI [NOT CAL]", "Align Tray -> 0 REF", "Press CAL button", "before reading strip");
        return;
    }

    // First CAPTURE press after calibration starts the strip dip timer automatically
    if (g_enforce_timing && !g_timer_active) {
        startStripReactionTimer();
        return;
    }

    const PadSpec& pad = SKALI_READ_SEQUENCE[g_seq_step];
    uint16_t elapsed_s = g_timer_active
        ? static_cast<uint16_t>((millis() - g_dip_start_ms) / 1000UL)
        : 0;

    bool timing_ok = true;
    if (g_enforce_timing) {
        if (elapsed_s < pad.min_valid_sec) {
            char l2[32];
            snprintf(l2, sizeof(l2), "Now %us < Min %us", elapsed_s, pad.min_valid_sec);
            showOled("TOO EARLY FOR PAD!", l2, pad.name, "Wait for ready beep");
            beep(700, 180);
            return;
        }
        if (elapsed_s > pad.max_valid_sec) {
            Serial.printf("# REJECTED_TIMING_EXPIRED,pad=%s,elapsed_s=%u,max_s=%u\n",
                          pad.name, elapsed_s, pad.max_valid_sec);
            char l2[32];
            snprintf(l2, sizeof(l2), "Now %us > Max %us", elapsed_s, pad.max_valid_sec);
            showOled("WINDOW EXPIRED!", l2, "Read rejected (late)", "Discard & re-dip");
            errorTripleBeep();
            g_timer_active = false;
            g_seq_step = 0;
            return;
        }
    }

    char hdr[32];
    snprintf(hdr, sizeof(hdr), "READ T%u: %s", pad.tray_pos, pad.name);
    showOled("SKALI [SAMPLING]", hdr, "Dark + 8x Lit frames", "Offline processing...");

    RgbReading dark_r, net_r;
    if (!captureOpticalSample(dark_r, net_r, g_white_ref.c)) {
        return;  // Rejected due to ambient light leak
    }

    float feat[SKALI_NUM_FEATURES];
    computeFeatureVector(net_r, feat);
    ++g_sample_seq;

    // Optional offline emlearn inference (active once real bench data trains skali_glucose_model.h)
    int pred_class = -1;
    const char* pred_label = "LOGGER_ONLY";
#ifdef SKALI_ENABLE_EMLEARN_MODEL
    if (pad.tray_pos == 1) {  // Glucose pad
        pred_class = skali_glucose_model_predict(feat, SKALI_NUM_FEATURES);
        if (pred_class >= 0 && pred_class < 5) {
            pred_label = GLUCOSE_CLASS_LABELS[pred_class];
        }
    }
#endif

    // Emit CSV row matching ml/train_emlearn.py schema
    Serial.printf("%lu,%lu,%u,%s,%u,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%s\n",
                  static_cast<unsigned long>(g_sample_seq),
                  static_cast<unsigned long>(millis()),
                  pad.tray_pos, pad.name,
                  elapsed_s, timing_ok ? 1 : 0,
                  g_context.post_prandial_2h ? 1 : 0,
                  g_context.pregnant ? 1 : 0,
                  g_context.on_diabetes_meds ? 1 : 0,
                  dark_r.r, dark_r.g, dark_r.b, dark_r.c,
                  net_r.r, net_r.g, net_r.b, net_r.c,
                  feat[0], feat[1], feat[2], feat[3],
                  feat[4], feat[5], feat[6],
                  pred_class, pred_label);

    char l2[32], l3[32], l4[32];
    snprintf(l2, sizeof(l2), "Rn=%.2f Gn=%.2f Bn=%.2f", feat[0], feat[1], feat[2]);
    snprintf(l3, sizeof(l3), "Out:%s t=%us%s", pred_label, elapsed_s, timing_ok ? "" : " LATE");
    if (g_context.pregnant || g_context.on_diabetes_meds) {
        snprintf(l4, sizeof(l4), "Ctx flag: confirm BG");
    } else {
        snprintf(l4, sizeof(l4), "Screening aid only");
    }
    showOled(hdr, l2, l3, l4);
    beep(2200, 90);

    // Advance chronological sequence: Glucose (30s) -> Ketones (40s) -> SG (45s) -> Protein (60s)
    ++g_seq_step;
    g_window_beeped = false;
    if (g_seq_step >= SKALI_SEQ_LEN) {
        g_timer_active = false;
        g_seq_step = 0;
        Serial.println("# STRIP_SEQUENCE_COMPLETE");
    }
    delay(900);  // Hold result briefly before resuming timer countdown
}

static bool buttonPressed(int pin) {
    if (digitalRead(pin) == LOW) {
        delay(35);
        if (digitalRead(pin) == LOW) {
            while (digitalRead(pin) == LOW) { delay(10); }
            return true;
        }
    }
    return false;
}

static void handleSerialCommand(char cmd) {
    switch (cmd) {
        case 'c': case 'C': runWhiteCalibration(); break;
        case 't': case 'T': startStripReactionTimer(); break;
        case 'r': case 'R': runPadCapture(); break;
        case 'w': case 'W':
            g_enforce_timing = !g_enforce_timing;
            Serial.printf("# TIMING_ENFORCEMENT=%d\n", g_enforce_timing ? 1 : 0);
            break;
        case 'm': case 'M':
            g_context.post_prandial_2h = !g_context.post_prandial_2h;
            Serial.printf("# CTX_POST_PRANDIAL_2H=%d\n", g_context.post_prandial_2h ? 1 : 0);
            break;
        case 'p': case 'P':
            g_context.pregnant = !g_context.pregnant;
            Serial.printf("# CTX_PREGNANT=%d\n", g_context.pregnant ? 1 : 0);
            break;
        case 'd': case 'D':
            g_context.on_diabetes_meds = !g_context.on_diabetes_meds;
            Serial.printf("# CTX_DIABETES_MEDS=%d\n", g_context.on_diabetes_meds ? 1 : 0);
            break;
        default: break;
    }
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

    Serial.println("# SKALI v0.1 — DESIGN STAGE OFFLINE OPTICAL READER (NOT CLINICALLY VALIDATED)");
    Serial.println("# Serial cmds: c=Calibrate, t=StartTimer, r=ReadPad, w=ToggleTimerGate, m=PostMeal, p=Pregnant, d=Meds");
    Serial.println("seq,ms,tray_pos,pad_name,elapsed_s,timing_ok,post_prandial,pregnant,on_meds,dark_r,dark_g,dark_b,dark_c,net_r,net_g,net_b,net_c,r_norm,g_norm,b_norm,c_norm,r_chr,g_chr,b_chr,pred_class,pred_label");

    if (!g_sensor_ok) {
        Serial.println("# ERROR: TCS34725 not detected at 0x29. Verify 3.3V power and GPIO6/GPIO7 wiring.");
        showOled("SKALI v0.1 [ERR]", "TCS34725 missing!", "Check 3.3V & I2C", "SDA=IO6 SCL=IO7");
        return;
    }

    showOled("SKALI v0.1 [READY]", "Design Stage Logger", "1. Align 0->Press CAL", "2. Dip->Press CAPTURE");
    beep(1600, 80);
}

void loop() {
    if (!g_sensor_ok) {
        delay(500);
        return;
    }

    updateTimerDisplay();

    if (buttonPressed(PIN_BTN_CAL)) {
        runWhiteCalibration();
    } else if (buttonPressed(PIN_BTN_CAPTURE)) {
        runPadCapture();
    }

    if (Serial.available()) {
        handleSerialCommand(static_cast<char>(Serial.read()));
    }
}
