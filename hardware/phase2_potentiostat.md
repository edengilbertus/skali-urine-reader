# Future / Post-Fellowship R&D Note: Electrochemical Blood-Glucose Potentiostat

> **Scope & Status Notice:** **Conceptual architecture note ONLY — outside the current Mozilla Fellowship optical urine-strip reader scope.** No KiCad circuit schematic, PCB layout, or firmware has been implemented for this add-on. It is documented solely to explain how the same ESP32-C6 hardware platform could be extended in a separate post-fellowship R&D phase to overcome the physiological ~180 mg/dL urine renal threshold.

---

## 1. Clinical Rationale (Why Consider a Future Capillary Blood Channel?)

Optical urine-strip screening (the sole scope of Phases 1 and 2 of the Mozilla Fellowship project) cannot diagnose diabetes mellitus on its own because healthy kidneys reabsorb blood glucose up to a renal threshold of **~180 mg/dL (10.0 mmol/L)**, whereas WHO diagnostic criteria begin at **fasting plasma glucose ≥ 126 mg/dL (7.0 mmol/L)** or **2-hour post-load ≥ 200 mg/dL (11.1 mmol/L)**.

In a separate post-fellowship hardware revision, adding a **~$4–5 USD 2-op-amp electrochemical potentiostat** to a future ESP32-C6 carrier board could create a unified, 100% offline **two-step primary-care platform**:
1. **Optical Urine Channel (`TCS34725` / `AS7341`):** Non-invasive screening for proteinuria (antenatal pre-eclampsia / kidney risk), ketonuria (DKA), UTI (nitrites/leukocytes), specific gravity, and post-prandial glycosuria.
2. **Future Electrochemical Blood Channel (`ESP32-C6 ADC1`):** Quantitative capillary finger-prick blood glucose using standard, locally stocked enzymatic test strips (glucose oxidase / GDH-FAD).

---

## 2. Conceptual Analog Front-End Architecture (2-Op-Amp Amperometric TIA)

Enzymatic blood-glucose test strips generate a tiny microampere current ($I_{\text{cell}} \approx 0.5\text{–}30\;\mu\text{A}$) proportional to capillary glucose concentration when held at a fixed excitation bias ($V_{\text{bias}} \approx 0.30\text{–}0.40\;\text{V}$, strip-chemistry dependent).

```text
  +3V3 ──┬── R_b1 (100k) ──┬──► U1A (Voltage Follower) ──► V_REF (~1.00 V) ──► ESP32 GPIO1 (ADC1_CH1)
         │                 │                                      │
         └── R_b2 (43k)  ──┘                                      ├──► Test Strip Counter/Ref Electrode (CE/RE)
                                                                  │
                                  V_bias = V_WE - V_CE            │    [Capillary Glucose Test Strip]
                                  (~0.35 V via R_b3/R_b4)         │
                                                                  ▼
                                                        Working Electrode (WE)
                                                                  │
                    ┌────────────── R_f (100 kΩ, 0.1%) ───────────┤
                    │  ┌─────────── C_f (100 nF, C0G/NP0) ────────┤
                    │  │                                          ▼
                    └──┴──◄── U1B (Transimpedance Amp, -) ◄───────┘
                                  │         (+) ◄── V_WE_BIAS (~1.35 V)
                                  ▼
                         R_aa (1 kΩ) + C_aa (100 nF)  (RC Anti-Aliasing Filter)
                                  │
                                  ▼
                       ESP32-C6 GPIO0 (ADC1_CH0)  ──► V_OUT = V_WE_BIAS + (I_cell × R_f)
```

### Key Conceptual Design Choices
- **Dual Rail-to-Rail CMOS Op-Amp (`U1`):** `MCP6002` (ultra-low cost ~$0.40, 1 pA input bias current, single 3.3 V supply) or `OPA2340` / `TLV2372` for lower offset drift.
- **Single-Supply Virtual Ground Bias:** Centering `V_CE` at `~1.00 V` and `V_WE` at `~1.35 V` provides a clean `+0.35 V` strip excitation voltage while keeping `V_OUT` (`1.35 V .. 3.10 V`) inside the linear region of the ESP32-C6 12-bit SAR ADC (`ADC_ATTEN_DB_12`).
- **Transimpedance Gain (`R_f = 100 kΩ`, 0.1% metal film):** Converts `0–17 µA` enzymatic strip current into `0–1.70 V` swing above `V_WE_BIAS`.
- **Strip Insertion Detection:** A mechanical switch contact on a standard test-strip edge connector wakes the ESP32-C6 and starts chronoamperometry when blood wicks into the capillary channel.

---

## 3. Available Unused ESP32-C6 Pins (No Impact on Current Urine-Reader PCB)

The current optical urine-reader KiCad schematic (`hardware/kicad/skali_reader.kicad_sch`) leaves `GPIO0` and `GPIO1` unconnected (`NC`), preserving two clean non-strapping `ADC1` inputs should a future post-fellowship board integrate this analog front-end:

| ESP32-C6 Pin | DevKit Header | Proposed Future Net | Function |
| :--- | :--- | :--- | :--- |
| **GPIO0** | J1 Pin 7 | `BG_TIA_OUT` | `ADC1_CH0` — Transimpedance amplifier output (`V_OUT`) |
| **GPIO1** | J1 Pin 8 | `BG_VREF_MON` | `ADC1_CH1` — Reference bias voltage monitor (`V_WE_BIAS`) |
| **GPIO20** | J3 (`J2`) Pin 8 | `BG_STRIP_DET` | Non-strapping strip-insertion detect switch |

---

## 4. Conceptual Chronoamperometry & Calibration Approach

1. **Drop Detection:** Sample `BG_TIA_OUT` at 20 Hz; when current steps upward as capillary blood wicks onto the enzyme pad, trigger a 5.0-second timer.
2. **Cottrell Decay Sampling:** Average 50 ADC samples over `t = 4.5 .. 5.0 s`, where diffusion-limited current follows the Cottrell relation $I(t) \propto C_{\text{glucose}} / \sqrt{t}$.
3. **Strip-Brand Calibration & Temperature Compensation:** Publish open per-brand calibration curves (e.g., for strips widely stocked in Ugandan pharmacies) paired with an I²C ambient temperature sensor (`SHT40` / `TMP102`) to compensate enzymatic drift across 18–34 °C.

---

## 5. Estimated Added Component Cost (Post-Fellowship Hardware Revision)

| Component | Est. Unit Cost (USD) | Notes |
| :--- | --: | :--- |
| Dual CMOS rail-to-rail op-amp (`MCP6002` / `TLV2372`) | $0.50 | Single 3.3 V supply, pA bias current |
| 0.1% metal-film resistors (`R_f`, bias divider) + C0G/NP0 caps | $1.20 | Low temperature coefficient (<25 ppm/°C) |
| Test-strip edge card connector (matching local strip brand) | $1.00 | Standard 3–5 pin strip socket |
| I²C ambient temperature sensor (`SHT40` / `TMP102`) | $1.50 | Enzymatic temperature compensation |
| **Total Added Analog Front-End BOM** | **~$4.20** | Not included in current Fellowship budget |

---

## 6. Clinical & Regulatory Guardrail

- Any future capillary blood-glucose channel is an **in-vitro diagnostic (IVD) medical device** subject to analytical performance standards (**ISO 15197:2013**: ≥95% of readings within ±15 mg/dL for `<100 mg/dL` and within ±15% for `≥100 mg/dL` vs. laboratory venous plasma glucose) and national regulatory approval (Uganda **NDA**).
- Any future post-fellowship blood-glucose prototype would require its own separate IRB/REC/UNCST ethics approval, IVD validation study, and regulatory pathway before clinical use.
