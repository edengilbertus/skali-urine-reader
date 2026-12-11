# Skali Firmware (Design Stage Starter)

> **Status:** Design stage — written to match the KiCad 10 hardware pinout (`hardware/kicad/skali_reader.kicad_sch`, using 100% non-strapping ESP32-C6 GPIOs), **not yet compiled on hardware or bench-tested**.

## Implemented Features in [`src/main.cpp`](src/main.cpp)

- **Strapping-safe ESP32-C6 pin mapping (`include/skali_config.h`):** `GPIO6` (SDA), `GPIO7` (SCL), `GPIO19` (Sensor INT), `GPIO18` (Sensor LED gate), `GPIO10` (Capture), `GPIO11` (Calibrate), `GPIO2` (Status LED), `GPIO3` (Piezo buzzer). Avoids all five ESP32-C6 strapping pins (`GPIO4`, `GPIO5`, `GPIO8`, `GPIO9`, `GPIO15`).
- **Dark-offset subtraction & light-leak rejection:** Measures `LED OFF` dark frame before every `LED ON` 8-sample average; rejects captures if `dark_c > max(80, 5% * white_ref_c)` with an OLED `LIGHT LEAK!` warning and triple beep.
- **Chronological Dirui H10 reaction-time enforcement:** Live OLED countdown + piezo ready beep guiding single-strip reads in exact chronological order (**30 s Glucose → 40 s Ketones → 45 s Specific Gravity → 60 s Protein**), blocking premature reads and flagging expired windows. (Bench override `w` over Serial allows dry-card testing.)
- **Complete 13-feature extraction + `emlearn` inference hook:** Computes the exact 13 features used in `ml/train_emlearn.py` and invokes `skali_glucose_model_predict()` when compiled with `-DSKALI_ENABLE_EMLEARN_MODEL` after real bench data trains `firmware/include/skali_glucose_model.h`.
- **Zero-PII clinical context toggles:** Serial toggles (`m` = 1–2 hr post-meal, `p` = pregnant, `d` = diabetes meds) logged to CSV and used to surface confirmatory blood-test reminders on OLED.

## Intended Bench Workflow (Phase 1 Kampala Build)

1. Wire the ESP32-C6-DevKitC-1, TCS34725 (`0x29`), and 0.96" SSD1306 OLED (`0x3C`) per [`../hardware/wiring.md`](../hardware/wiring.md) (**3.3 V logic only**).
2. Install [PlatformIO](https://platformio.org/) and flash:
   ```bash
   cd firmware
   pio run -t upload
   pio device monitor -b 115200
   ```
3. Align **Tray Position `0` (White Ref)** and press **CAL (`SW2`)** (or send `c`).
4. Dip a Dirui H10 strip, press **CAPTURE (`SW1`)** to start the timer (or send `t`), and capture each pad as its window opens (**30 s → 40 s → 45 s → 60 s**).
5. Train and export your first offline model with `../ml/train_emlearn.py`, place `skali_glucose_model.h` in `firmware/include/`, add `-DSKALI_ENABLE_EMLEARN_MODEL` to `platformio.ini`, and re-flash.
