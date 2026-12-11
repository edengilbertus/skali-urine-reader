#pragma once
/**
 * Skali v0.1 — Hardware Pin & Optical Configuration
 * Matches KiCad schematic: hardware/kicad/skali_reader.kicad_sch (v0.1-design-stage)
 *
 * STATUS: Design stage — hardware and clinical performance not yet tested.
 */

// --- Shared 3.3V I2C Bus (LP_I2C on ESP32-C6-DevKitC-1 J1) ---
constexpr int PIN_I2C_SDA       = 6;   // J1 Pin 5 (3.3V logic ONLY!)
constexpr int PIN_I2C_SCL       = 7;   // J1 Pin 6 (3.3V logic ONLY!)

// --- Optical Sensor Control (TCS34725 @ 0x29 / Phase 2 AS7341 @ 0x39) ---
constexpr int PIN_SENS_INT      = 4;   // J1 Pin 3 (active-low ready interrupt)
constexpr int PIN_SENS_LED      = 5;   // J1 Pin 4 (illumination LED gate)

// Set true for Adafruit-style breakouts (HIGH = LED ON, LOW = LED OFF).
// Set false for inverted CJMCU/Waveshare clones (LOW = LED ON, HIGH = LED OFF).
constexpr bool SENSOR_LED_ACTIVE_HIGH = true;

// --- User Interface & Timing Feedback ---
constexpr int PIN_BTN_CAPTURE   = 10;  // J1 Pin 10 -> SW1 (Capture / Next Pad, INPUT_PULLUP)
constexpr int PIN_BTN_CAL       = 11;  // J1 Pin 11 -> SW2 (White-Ref Calibrate, INPUT_PULLUP)
constexpr int PIN_STATUS_LED    = 2;   // J1 Pin 12 -> R3 (330R) -> D1 Green LED
constexpr int PIN_BUZZER_OUT    = 3;   // J1 Pin 13 -> R4 (100R) -> BZ1 3.3V Piezo

// --- Reserved Phase 2 Electrochemical Blood-Glucose Potentiostat (ADC1) ---
// See hardware/phase2_potentiostat.md (unconnected on Phase 1 carrier PCB)
constexpr int PIN_BG_TIA_OUT    = 0;   // J1 Pin 7  -> ADC1_CH0 (TIA output V_OUT)
constexpr int PIN_BG_VREF_MON   = 1;   // J1 Pin 8  -> ADC1_CH1 (Bias reference V_WE)

// --- Non-Identifying Pre-Scan Clinical Context Flags (Reduces Urine False Positives) ---
struct ClinicalContext {
    bool post_prandial_2h = false;  // 1-2 hr post-meal increases urine glucose screening sensitivity
    bool pregnant         = false;  // Lowered renal threshold -> flag glycosuria for blood confirmation
    bool on_diabetes_meds = false;  // e.g. SGLT2 inhibitors cause therapeutic glycosuria
};

// --- I2C Addresses ---
constexpr uint8_t I2C_ADDR_TCS34725 = 0x29;
constexpr uint8_t I2C_ADDR_AS7341   = 0x39;  // Phase 2 drop-in spectral upgrade
constexpr uint8_t I2C_ADDR_OLED     = 0x3C;

// --- Display Geometry ---
constexpr int OLED_WIDTH        = 128;
constexpr int OLED_HEIGHT       = 64;

// --- Optical Acquisition Settings (Bench Tuning Starting Points) ---
constexpr int MULTI_SAMPLE_N    = 8;     // Averaged reads per pad capture to reduce ADC noise
constexpr int LED_SETTLE_MS     = 80;    // Illumination stabilization delay before integration

// --- Dirui H10 Target Pads & Recommended Reaction Read Windows (seconds) ---
struct PadSpec {
    uint8_t index;
    const char* name;
    uint16_t read_window_sec;
};

constexpr PadSpec SKALI_PADS[] = {
    {0, "WHITE_REF", 0},
    {1, "GLUCOSE",   30},
    {2, "KETONES",   40},
    {3, "PROTEIN",   60},
    {4, "SG",        45},
};
constexpr size_t SKALI_NUM_PADS = sizeof(SKALI_PADS) / sizeof(SKALI_PADS[0]);
