# Skali Offline TinyML & Optical Calibration Approach

> **Status:** Design stage — algorithm design and software scaffold only. No real optical readings have been collected, no model has been trained, and no accuracy metrics exist yet.

---

## 1. Design Principles (Public-Interest & Sovereign AI)

1. **100% On-Device Offline Execution:** All optical normalization and inference run directly on the ESP32-C6 microcontroller using C99 code exported via [`emlearn`](https://github.com/emlearn/emlearn). Zero patient data ever leaves the device, and no internet connection, smartphone, or cloud subscription is required.
2. **Auditability Over Black Boxes:** We deliberately favor compact, inspectable **Decision Trees / Random Forests** (10–20 trees, max depth 5–6) over opaque neural networks so clinicians, ministries of health, and independent researchers can inspect every decision boundary.
3. **Screening Guardrail:** Urine dipstick chemistry measures glycosuria, ketonuria, proteinuria, and specific gravity — **it cannot diagnose diabetes or replace laboratory blood HbA1c or fasting plasma glucose**. The intended device output is strictly a semi-quantitative screening flag to prioritize follow-up confirmatory laboratory testing.

---

## 2. Optical Signal Pipeline & Calibration Protocol

Colorimetric urine strips fail in open ambient light due to room lighting variation, LED aging, stray reflections, and inconsistent reaction timing. Skali addresses each source physically and algorithmically:

### Step A — Dark-Current & Stray-Light Subtraction
For every measurement, the ESP32-C6 gates the sensor illumination LED (`GPIO5`) **OFF** to record a dark baseline `(R_dark, G_dark, B_dark, C_dark)`, then **ON** (80 ms stabilization, 8 averaged frames) to record `(R_lit, G_lit, B_lit, C_lit)`:

$$X_{\text{net}} = \max(1.0,\; X_{\text{lit}} - X_{\text{dark}}) \quad \text{for } X \in \{R, G, B, C\}$$

If `C_dark` exceeds a light-leak threshold (e.g., enclosure lid open or misaligned tray), the firmware flags a `LIGHT_LEAK` error and rejects the reading rather than outputting a corrupted classification.

### Step B — White-Reference Normalization (Tray Position `0`)
Before each strip batch, the operator aligns Tray Position `0` (matte white PTFE / reference tile) beneath the 3.5 × 3.5 mm aperture and captures `(R_ref, G_ref, B_ref, C_ref)`:

$$R_{\text{norm}} = \frac{R_{\text{net}}}{R_{\text{ref}}},\quad G_{\text{norm}} = \frac{G_{\text{net}}}{G_{\text{ref}}},\quad B_{\text{norm}} = \frac{B_{\text{net}}}{B_{\text{ref}}},\quad C_{\text{norm}} = \frac{C_{\text{net}}}{C_{\text{ref}}}$$

### Step C — Illumination-Invariant Chromaticity & Optical Density Features
From the normalized reflectance vector, we derive 13 physically meaningful features (`ml/train_emlearn.py`):

| Feature Group | Formula | Physical Role |
| :--- | :--- | :--- |
| Normalized Reflectance (4) | `r_norm`, `g_norm`, `b_norm`, `c_norm` | Captures overall pad darkening and color shift |
| Normalized Chromaticity (3) | `r_chr = r_norm / (r_norm + g_norm + b_norm)` (and `g_chr`, `b_chr`) | Invariant to uniform LED brightness drift or small working-distance tolerances |
| Channel Ratios (3) | `r_norm / g_norm`, `g_norm / b_norm`, `r_norm / b_norm` | Directly tracks hue transitions (e.g., Dirui H10 Glucose cyan → green → brown) |
| Pseudo-Optical Density (3) | `-log10(r_norm)`, `-log10(g_norm)`, `-log10(b_norm)` | Beer–Lambert approximation that linearizes chromogen dye concentration |

*(In Phase 2, upgrading from the 4-channel TCS34725 to the 11-channel AS7341 expands the input vector to narrowband 415 nm – 680 nm + NIR reflectance ratios for sharper separation of trace protein and ketone hues.)*

### Step D — Strict Reaction-Window Timing
Dirui H10 enzymatic reagent pads drift continuously after wetting. The firmware timer (`BZ1` piezo alert + OLED countdown) enforces standardized read windows:
- **Glucose (Pad 1):** 30 s
- **Ketones (Pad 2):** 40 s
- **Specific Gravity (Pad 4):** 45 s
- **Protein (Pad 3):** 60 s

---

## 3. Target Outputs & Model Architecture

- **Initial Targets (Dirui H10 Pads 1–4):**
  - **Glucose:** Semi-quantitative ordinal bins (`Negative / 0`, `Trace / 100`, `1+ / 250`, `2+ / 500`, `3+ / >=1000 mg/dL`)
  - **Ketones, Protein, Specific Gravity:** Corresponding manufacturer ordinal bins
- **Model Family:** Compact `scikit-learn` `RandomForestClassifier` (per analyte pad, e.g., `n_estimators=15`, `max_depth=6`, `min_samples_leaf=3`) exported as standalone C99 headers via `emlearn`.
- **Expected MCU Footprint:** ~5–15 KB Flash per model, <1 KB SRAM, <1 ms inference latency on ESP32-C6 (160 MHz RISC-V).

---

## 4. Planned Evaluation & Drift Safeguards

To avoid optimistic overfitting common in bench colorimetry prototypes, evaluation will strictly follow:

1. **Lot-Grouped Cross-Validation (`StratifiedGroupKFold` by `strip_lot`):** Ensures the model generalizes to unseen reagent strip tubes/lots rather than memorizing one bottle's dye batch.
2. **Exact & Adjacent-Bin Agreement:** Report exact ordinal match rate, within-±1-bin agreement (standard clinical urinalysis concordance metric), Cohen's weighted kappa ($\kappa_w$), and per-class confusion matrices.
3. **False-Negative Audit for Screening Thresholds:** Prioritize sensitivity at clinically actionable screening thresholds (e.g., `>= Trace / 1+` glucose or protein) while transparently documenting false-positive trade-offs.
4. **Phase 2 Hardware Ablation:** Benchmark TCS34725 (4-ch RGBC) directly against AS7341 (11-ch spectral) on identical paired hospital samples to quantify whether spectral channels materially reduce misclassifications in trace protein and ketone zones.
