#pragma once
/**
 * Skali v0.1 — Hardware Pin, Optical, and Timing Configuration
 * Matches KiCad schematic: hardware/kicad/skali_reader.kicad_sch (v0.1-design-stage)
 *
 * STATUS: Design stage — hardware and clinical performance not yet tested.
 *
 * ESP32-C6-DevKitC-1 STRAPPING PIN SAFETY:
 *   ESP32-C6 strapping pins are GPIO4, GPIO5, GPIO8, GPIO9, and GPIO15.
 *   NONE of those 5 strapping pins are used in this design, ensuring external
 *   breakouts and switches cannot interfere with boot mode or reset sampling.
 */

#include <stdint.h>
#include <stddef.h>

// --- Shared 3.3V I2C Bus (LP_I2C on ESP32-C6-DevKitC-1 J1, non-strapping) ---
constexpr int PIN_I2C_SDA       = 6;   // J1 Pin 5 (3.3V logic ONLY!)
constexpr int PIN_I2C_SCL       = 7;   // J1 Pin 6 (3.3V logic ONLY!)

// --- Optical Sensor Control (J2/DevKit J3, 100% non-strapping GPIOs) ---
constexpr int PIN_SENS_INT      = 19;  // J2 (DevKit J3) Pin 9  -> TCS34725/AS7341 INT
constexpr int PIN_SENS_LED      = 18;  // J2 (DevKit J3) Pin 10 -> TCS34725/AS7341 LED gate

// Set true for Adafruit-style breakouts (HIGH = LED ON, LOW = LED OFF).
// Set false for inverted CJMCU/Waveshare clones (LOW = LED ON, HIGH = LED OFF).
constexpr bool SENSOR_LED_ACTIVE_HIGH = true;

// --- User Interface & Timing Feedback (J1, non-strapping GPIOs) ---
constexpr int PIN_BTN_CAPTURE   = 10;  // J1 Pin 10 -> SW1 (Capture / Next Pad, INPUT_PULLUP)
constexpr int PIN_BTN_CAL       = 11;  // J1 Pin 11 -> SW2 (Calibrate / Start Timer, INPUT_PULLUP)
constexpr int PIN_STATUS_LED    = 2;   // J1 Pin 12 -> R3 (330R) -> D1 Green LED
constexpr int PIN_BUZZER_OUT    = 3;   // J1 Pin 13 -> R4 (100R) -> BZ1 3.3V Piezo

// --- I2C Addresses (All 3.3V Logic) ---
constexpr uint8_t I2C_ADDR_TCS34725 = 0x29;  // Phase 1 RGBC sensor
constexpr uint8_t I2C_ADDR_AS7341   = 0x39;  // Phase 2 drop-in 11-channel spectral upgrade
constexpr uint8_t I2C_ADDR_OLED     = 0x3C;  // 0.96" SSD1306 128x64 OLED

// --- Display Geometry ---
constexpr int OLED_WIDTH        = 128;
constexpr int OLED_HEIGHT       = 64;

// --- Optical Acquisition & Light-Leak Rejection Thresholds ---
constexpr int   MULTI_SAMPLE_N       = 8;      // Averaged reads per pad capture
constexpr int   LED_SETTLE_MS        = 80;     // LED illumination stabilization delay
constexpr float DARK_LEAK_MAX_RATIO  = 0.05f;  // Reject if dark_c > 5% of white-reference net_c
constexpr float DARK_LEAK_ABS_FLOOR  = 80.0f;  // Minimum absolute dark_c floor before rejection

// --- Non-Identifying Pre-Scan Clinical Context Flags (Zero PII) ---
struct ClinicalContext {
    bool post_prandial_2h = false;  // 1-2 hr post-meal specimen (higher glycosuria sensitivity)
    bool pregnant         = false;  // Lowered renal glucose threshold -> note for blood follow-up
    bool on_diabetes_meds = false;  // e.g., SGLT2 inhibitors cause therapeutic glycosuria
};

// --- Dirui H10 Target Pads in Chronological Reaction Order (30s -> 40s -> 45s -> 60s) ---
struct PadSpec {
    uint8_t tray_pos;          // Alignment tick printed on sliding tray handle (0..4)
    const char* name;
    uint16_t target_sec;       // Nominal manufacturer reaction time (seconds)
    uint16_t min_valid_sec;    // Earliest valid capture (prevents under-reacted reads)
    uint16_t max_valid_sec;    // Latest valid capture (prevents over-reacted color drift)
};

// Ordered chronologically so all 4 target pads can be read in sequence on a single dipped strip
constexpr PadSpec SKALI_READ_SEQUENCE[] = {
    {1, "GLUCOSE", 30, 25, 36},
    {2, "KETONES", 40, 36, 44},
    {4, "SG",      45, 42, 52},
    {3, "PROTEIN", 60, 55, 68},
};
constexpr size_t SKALI_SEQ_LEN = sizeof(SKALI_READ_SEQUENCE) / sizeof(SKALI_READ_SEQUENCE[0]);
constexpr size_t SKALI_NUM_FEATURES = 13;
