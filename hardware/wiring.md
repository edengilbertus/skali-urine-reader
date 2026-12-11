# Skali Hardware Design & Wiring Guide (v0.1 — Design Stage)

> **Status:** Design stage — hardware and clinical performance not yet tested.
>
> This document defines the electrical connections for both **Phase 1 Bench Assembly** (off-the-shelf Kampala jumper-wire/breadboard build) and the **Optional Custom Carrier PCB** (`hardware/kicad/skali_reader.kicad_pro`).

---

## 1. System Block Diagram

```text
                      USB-C 5V Power & Serial CSV Logger
                                      │
                                      ▼
                     ┌────────────────────────────────┐
                     │       ESP32-C6-DevKitC-1       │
                     │  (RISC-V MCU + Offline emlearn)│
                     └─┬────────┬───────────┬───────┬─┘
                       │        │           │       │
      Shared 3.3V I²C  │ GPIO19 / GPIO18  GPIO10/11 │ GPIO2 / GPIO3
    (GPIO6 SDA, GPIO7) │  (INT, LED)     (Buttons)  │ (Status / Timer)
          ┌────────────┴───┐    │           │       │
          ▼                ▼    ▼           ▼       ▼
   ┌─────────────┐  ┌────────────────┐  ┌────────┐ ┌──────────────┐
   │ 0.96" OLED  │  │ TCS34725 RGB   │  │ SW1/2  │ │ Green LED D1 │
   │ SSD1306     │  │ Sensor (0x29)  │  │ Capture│ │ & 3.3V Piezo │
   │ (I²C 0x3C)  │  │ [Phase 1]      │  │ & Cal  │ │ Timer Buzzer │
   └─────────────┘  │   OR drop-in:  │  └────────┘ └──────────────┘
                    │ AS7341 11-Ch   │
                    │ Spectral (0x39)│
                    │ [Phase 2]      │
                    └───────┬────────┘
                            │  10.0 mm optical working distance
                            │  through 3.5 × 3.5 mm dark aperture
                            ▼
                    ┌────────────────┐
                    │  Dirui H10     │
                    │  Urine Strip   │  (5.3 mm sliding carrier tray)
                    └────────────────┘
```

---

## 2. Critical Electrical Safety Note (3.3 V Logic Only)

**Do NOT connect the TCS34725 `VIN` pin to `+5V` when wiring directly to an ESP32-C6.**
Standard TCS34725 breakouts pull their `SDA`/`SCL` lines up to `VIN` through their onboard level-shifter MOSFETs. Connecting `VIN` to `5V` biases `SDA`/`SCL` toward `5V`, which exceeds the ESP32-C6's `3.6V` maximum GPIO rating.

- **Always power `TCS34725 VIN`, `AS7341 VIN`, and `OLED VCC` from the ESP32-C6 `3V3` rail.**
- Leave the TCS34725 `3V3` *output* pin unconnected (`NC`) so two regulators are never shorted together.

---

## 3. Master Pinout Table (ESP32-C6-DevKitC-1)

Per the official [Espressif ESP32-C6-DevKitC-1 User Guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c6/esp32-c6-devkitc-1/user_guide.html), the five ESP32-C6 strapping pins are **`GPIO4`, `GPIO5`, `GPIO8`, `GPIO9`, and `GPIO15`**. All active connections below **strictly avoid all five strapping pins**, as well as native USB (`GPIO12`/`GPIO13`) and UART0 (`GPIO16`/`GPIO17`), preventing any external sensor pull-up or switch state from affecting chip boot or reset behavior.

| ESP32-C6 Pin | DevKit Header | Net Name | Connected To | Function |
| :--- | :--- | :--- | :--- | :--- |
| **3V3** | J1 Pin 1 | `+3V3` | TCS34725 `VIN`, OLED `VCC`, AS7341 `VIN`, `R1`/`R2` pull-ups | Regulated 3.3 V supply rail |
| **GND** | J1 Pin 15 / J3 Pins 1,12,15 | `GND` | All module grounds, `SW1`, `SW2`, `D1`, `BZ1`, `C1`–`C4` | Common ground plane |
| **GPIO19** | J3 (Carrier `J2`) Pin 9 | `SENS_INT` | TCS34725 `INT` / AS7341 `INT` | Active-low sensor ready interrupt (non-strapping) |
| **GPIO18** | J3 (Carrier `J2`) Pin 10 | `SENS_LED` | TCS34725 `LED` / AS7341 `LED` | Software illumination gate for dark-offset subtraction (non-strapping) |
| **GPIO6** | J1 Pin 5 | `I2C_SDA` | TCS34725 `SDA`, OLED `SDA`, AS7341 `SDA` | Shared I²C data (`LP_I2C_SDA`), 4.7 kΩ pull-up `R1` (non-strapping) |
| **GPIO7** | J1 Pin 6 | `I2C_SCL` | TCS34725 `SCL`, OLED `SCL`, AS7341 `SCL` | Shared I²C clock (`LP_I2C_SCL`), 4.7 kΩ pull-up `R2` (non-strapping) |
| **GPIO10** | J1 Pin 10 | `BTN_CAPTURE` | `SW1` (+ 100 nF `C3` to GND) | Start timer / capture reading (`INPUT_PULLUP`, non-strapping) |
| **GPIO11** | J1 Pin 11 | `BTN_CAL` | `SW2` (+ 100 nF `C4` to GND) | Capture white-reference calibration (`INPUT_PULLUP`, non-strapping) |
| **GPIO2** | J1 Pin 12 | `STATUS_LED` | `R3` (330 Ω) → `D1` (3 mm LED) → GND | Visual ready / sampling indicator (non-strapping) |
| **GPIO3** | J1 Pin 13 | `BUZZER_OUT` | `R4` (100 Ω) → `BZ1` (3.3 V piezo) → GND | Audible 30 s / 40 s / 45 s / 60 s pad-timing alerts (non-strapping) |
| **GPIO0 / GPIO1** | J1 Pins 7–8 | *Unconnected (`NC`)* | Unconnected on Phase 1 & 2 urine reader | Free `ADC1_CH0`/`ADC1_CH1` channels available for future R&D ([conceptual note](phase2_potentiostat.md)) |

---

## 4. Shared I²C Device Address Map

All three I²C peripherals coexist cleanly on the same `GPIO6`/`GPIO7` bus without address conflicts:

| Peripheral | Phase | 7-Bit I²C Address | Carrier Header | Notes |
| :--- | :--- | :---: | :---: | :--- |
| **TCS34725** (RGB + Clear + IR-blocking filter) | Phase 1 (Local Kampala) | `0x29` | `J3` (1×7) | Mounted upside-down 10.0 mm above strip pad |
| **AS7341** (11-Channel Visible/NIR Spectral) | Phase 2 (Fellowship Upgrade) | `0x39` | `J4` (1×6) | Drop-in spectral upgrade, same optical mount |
| **SSD1306** (0.96" 128×64 Monochrome OLED) | Phase 1 & 2 | `0x3C` | `J5` (1×4) | Standard `GND-VCC-SCL-SDA` pin order |

> **TCS34725 `LED` Pin Polarity Note:** Standard Adafruit-style breakouts turn the onboard neutral-white illumination LED **ON** when `LED` is HIGH/floating and **OFF** when pulled LOW; some generic/Waveshare clones invert this polarity. `firmware/src/main.cpp` provides a compile-time `SENSOR_LED_ACTIVE_HIGH` toggle to match whichever breakout variant is sourced locally in Kampala.

---

## 5. KiCad 10 Carrier PCB Design

For teams who move beyond breadboard/jumper wires to a clean, repeatable multi-unit pilot, a 2-layer through-hole carrier PCB (`82.0 × 52.0 mm`, 4 × M3 corner holes, hand-solderable with a standard iron) is included in [`hardware/kicad/`](kicad/):

- **Schematic:** [`skali_reader.kicad_sch`](kicad/skali_reader.kicad_sch) — Verified with KiCad 10.0.8 ERC (**0 violations**).
- **2-Layer PCB:** [`skali_reader.kicad_pcb`](kicad/skali_reader.kicad_pcb) — Verified with KiCad 10.0.8 DRC (**0 violations, 0 unconnected items**).
- **Exports:**
  - Schematic PDF & SVG: [`skali_schematic.pdf`](exports/skali_schematic.pdf), [`skali_reader.svg`](exports/skali_reader.svg)
  - Bill of Materials (PCB carrier): [`skali_bom.csv`](exports/skali_bom.csv)
  - Fabrication Gerbers + Excellon Drill: [`exports/gerbers/`](exports/gerbers/)
  - Mechanical 3D STEP model: [`skali_pcb.step`](exports/skali_pcb.step)
  - 3D Board Previews: [`skali_pcb_3d_top.png`](exports/skali_pcb_3d_top.png), [`skali_pcb_3d_iso.png`](exports/skali_pcb_3d_iso.png), [`skali_pcb_3d_bottom.png`](exports/skali_pcb_3d_bottom.png)

| Top 3D View | Isometric 3D View |
| :---: | :---: |
| ![Skali Carrier PCB Top](exports/skali_pcb_3d_top.png) | ![Skali Carrier PCB Isometric](exports/skali_pcb_3d_iso.png) |
