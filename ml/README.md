# Skali Offline TinyML Pipeline (`scikit-learn` -> `emlearn`)

> **Status:** Design stage — pre-data scaffold. No bench measurements, clinical datasets, or accuracy claims exist yet.

## Why Tree Ensembles + `emlearn`?

- **100% offline microcontroller execution:** Compiled to pure C99 integer/float decision trees running directly on the ESP32-C6 — zero cloud dependency, zero patient data leaving the clinic.
- **Auditable & transparent:** Unlike black-box neural networks or proprietary cloud APIs, every split threshold on white-normalized reflectance and optical density can be inspected by clinical researchers and ministries of health.
- **Tiny footprint:** A 15-tree, depth-6 `RandomForestClassifier` compiles via `emlearn` into a few kilobytes of Flash and sub-millisecond inference on ESP32-C6.

## Usage (Once Phase 1 Bench Data Is Captured)

```bash
pip install -r ml/requirements.txt
python ml/train_emlearn.py \
  --csv data/bench_glucose_standards.csv \
  --pad GLUCOSE \
  --out-header firmware/include/skali_glucose_model.h
```

See [`../docs/ml_approach.md`](../docs/ml_approach.md) for the full feature engineering, white-reference calibration, lot-shift mitigation, and clinical evaluation plan.
