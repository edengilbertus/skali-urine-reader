# Skali Testing & Clinical Validation Plan

> **Status:** Design stage — **no bench measurements, synthetic trials, or clinical tests have been conducted yet.** This document specifies the staged verification protocol to be executed once hardware is built.

---

## Clinical Safety & Scope Boundary

- Skali is designed as an **open-source, point-of-care screening research tool** to help resource-constrained community clinics standardize colorimetric urine-strip interpretation and flag individuals for follow-up laboratory workup.
- **Urine dipstick testing does NOT diagnose diabetes mellitus or chronic kidney disease** and cannot replace venous blood HbA1c, fasting plasma glucose, serum creatinine/eGFR, or quantitative urine albumin-to-creatinine ratio (uACR).
- No device built from these design files should be used for clinical decision-making until formal analytical verification, institutional ethics review, paired hospital reference validation, and applicable Uganda National Drug Authority (NDA) regulatory clearances are completed.

---

## Phase 1 — Bench Verification & Synthetic Standards (Kampala Local Build)

*Target Hardware: ESP32-C6-DevKitC-1 + TCS34725 (`0x29`) + 3 mm laser-cut matte-black acrylic dark box (`enclosure/laser_cut/`) + Dirui H10 strips.*

### 1.1 Electrical & Mechanical Bring-Up
- [ ] Verify 3.3 V rail voltage (`3.25–3.35 V`) and confirm TCS34725 `VIN` is wired strictly to `3V3` (never `5V`).
- [ ] Run I²C bus scan on `GPIO6` (SDA) / `GPIO7` (SCL) and verify `0x29` (TCS34725) and `0x3C` (SSD1306 OLED) acknowledge cleanly at 100 kHz and 400 kHz.
- [ ] Verify tactile switches `SW1`/`SW2`, status LED `D1`, piezo timer buzzer `BZ1`, and illumination LED gating (`GPIO5`).
- [ ] Mechanical gauge check: confirm **10.0 ± 0.3 mm** working distance from TCS34725 sensor face to strip pad top surface, **3.5 × 3.5 mm** aperture centering, and smooth sliding of Dirui H10 strip inside the **5.3 mm** channel.

### 1.2 Optical Dark-Box Characterization
- [ ] **Ambient Light Rejection Test:** Compare `dark_c` readings inside the closed acrylic box under dim indoor lighting (~50 lux) vs. bright daylight near a window (~5,000+ lux) with the strip tray inserted. Target: `< 2%` dark-offset drift relative to white-reference `net_c`.
- [ ] **White-Reference Repeatability:** Capture 50 consecutive reads of Tray Position `0` (matte white reference) across 5 re-insertions of the tray. Target: coefficient of variation (CV) `< 1.5%` across `R`, `G`, `B`, `C`.
- [ ] **Thermal / LED Stabilization Drift:** Log white-reference readings every 10 seconds for 10 minutes to verify 80 ms LED pulse gating avoids thermal LED luminance drift.

### 1.3 Synthetic Reagent Standard Bench Dataset (Non-Human)
- [ ] Prepare calibrated aqueous glucose standards spanning the Dirui H10 dynamic range: **0, 50, 100, 250, 500, and 1,000 mg/dL** (using pharmaceutical dextrose + distilled water, prepared fresh per session).
- [ ] Dip Dirui H10 strips using standardized immersion (2 s dip, blot edge on clean tissue to prevent pad-to-pad reagent runoff), insert into tray, and capture at exact timed windows (**30 s Glucose**, **40 s Ketones**, **45 s SG**, **60 s Protein**).
- [ ] Collect **>= 100–150 labeled bench readings** across at least 2–3 distinct days and >= 2 strip tubes/lots (`strip_lot` recorded in CSV).
- [ ] Repeat with synthetic pH/protein/SG buffer standards (or commercial urinalysis quality-control dipstick control solutions if available locally).
- [ ] Train baseline `scikit-learn` -> `emlearn` model (`ml/train_emlearn.py`), verify lot-grouped CV confusion matrix, flash `skali_model.h` onto ESP32-C6, and verify real-time offline inference matches Python predictions bit-for-bit.

---

## Phase 2 — Hybrid Spectral + Blood-Glucose Potentiostat & Paired Hospital Validation (Mozilla Fellowship Year)

*Planned execution during the proposed 12-month fellowship (June 2027 – May 2028), contingent on ethics approval and formal institutional partnership in Uganda.*

### 2.1 Hybrid Hardware & Pilot Fleet QA
- [ ] Assemble 15–20 pilot units using the Phase 2 KiCad carrier PCB combining the **AS7341 11-channel spectral sensor** (`J4`, I²C `0x39`), the **2-op-amp capillary blood-glucose potentiostat** (`GPIO0`/`GPIO1`, see [`../hardware/phase2_potentiostat.md`](../hardware/phase2_potentiostat.md)), ambient temperature sensor (`SHT40`/`TMP102`), and laser-cut matte-black acrylic enclosures.
- [ ] **Electrochemical Bench Characterization:** Verify potentiostat bias stability (`±2 mV`), TIA gain linearity across precision calibration resistors (`1 µA – 25 µA`), and multi-level commercial blood-glucose control solutions (Low / Normal / High) across Kampala clinic ambient temperatures (`18–34 °C`).
- [ ] Characterize inter-device optical & electrochemical transfer variation across >= 10 assembled units to ensure a single open calibration protocol transfers reliably across units built by different local technicians.

### 2.2 Institutional Ethics & Regulatory Scoping
- [ ] Partner with a Ugandan teaching hospital or public health laboratory in Kampala (partner confirmation in progress).
- [ ] Submit study protocol, informed consent forms (English and Luganda), sharps/lancet safety SOP (for Phase 2 capillary blood comparison), and biohazard disinfection SOP (70% isopropyl alcohol / 0.5% sodium hypochlorite acrylic wipe protocol) for Institutional Review Board (REC) and Uganda National Council for Science and Technology (UNCST) approval.
- [ ] Scope formal **Uganda NDA in-vitro diagnostic (IVD)** requirements for the Phase 2 hybrid device.
- [ ] Ensure **zero personally identifiable health data** is stored on the ESP32-C6; assign anonymized study IDs only for paired laboratory comparison.

### 2.3 Paired Laboratory Reference Study
- [ ] **Optical Urine Concordance:** Compare Skali offline optical predictions (with SG normalization + post-prandial/pregnancy/meds context flags) against a certified **hospital automated urinalysis analyzer** (e.g., Dirui / Siemens Clinitek / Roche Cobas u411) on paired de-identified routine clinic urine specimens (target `N >= 300–500` specimens spanning antenatal proteinuria, UTI, ketones, and glycosuria).
- [ ] **Capillary Blood-Glucose Analytical Accuracy (ISO 15197:2013 Benchmark):** On consented paired participants, compare the Phase 2 potentiostat capillary reading against **hospital laboratory venous plasma glucose** (hexokinase / glucose oxidase reference) and **blood HbA1c**, evaluating **ISO 15197:2013** targets (≥95% within ±15 mg/dL below 100 mg/dL and ±15% at/above 100 mg/dL) and Clarke/Parkes Consensus Error Grid zones (Zones A + B).
- [ ] **Two-Step Triage Evaluation:** Quantify sensitivity and specificity of (a) post-prandial urine screening alone vs. (b) two-step optical urine + capillary blood glucose confirmation relative to laboratory HbA1c and fasting plasma glucose — explicitly publishing false-negative rates below the ~180 mg/dL renal threshold.
- [ ] **Open Publication:** Release the de-identified spectral & chronoamperometric datasets, open per-brand strip calibration curves, validation statistics (including negative findings and limitations), and updated open hardware files under open licenses.
