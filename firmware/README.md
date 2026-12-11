# Skali Firmware (Design Stage Starter)

> **Status:** Design stage — written to match the KiCad 10 hardware pinout (`hardware/kicad/skali_reader.kicad_sch`), **not yet compiled on hardware or bench-tested**.

## Intended Workflow (Phase 1 Kampala Bench Build)

1. Wire the ESP32-C6-DevKitC-1, TCS34725 (`0x29`), and 0.96" SSD1306 OLED (`0x3C`) per [`../hardware/wiring.md`](../hardware/wiring.md) (**3.3 V logic only**).
2. Install [PlatformIO](https://platformio.org/) and run:
   ```bash
   cd firmware
   pio run -t upload
   pio device monitor -b 115200
   ```
3. Slide the strip carrier tray to **Position `0` (White Ref)** and press **CAL (`SW2`)** (or send `c` over USB Serial).
4. Insert a reacted Dirui H10 strip, align **Positions `1`–`4`**, and press **CAPTURE (`SW1`)** (or send `r`) to stream dark-subtracted, white-normalized reflectance CSV rows over USB Serial.
5. Once real bench CSV data is collected (`data/bench_captures.csv`), train and export the offline C99 model using `../ml/train_emlearn.py`, place the generated `skali_model.h` into `firmware/include/`, and enable on-device inference.
