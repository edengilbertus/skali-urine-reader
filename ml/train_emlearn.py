#!/usr/bin/env python3
"""
Skali v0.1 — Offline TinyML Training & emlearn C99 Export Pipeline (Scaffold)

STATUS: DESIGN STAGE — Pre-data training scaffold.
No synthetic or fabricated clinical results are bundled in this repository.
Supply real bench CSV logs captured by firmware/src/main.cpp (with ground-truth
reference labels added for each prepared standard concentration or lab reference).

Expected input CSV columns (firmware serial output + ground-truth columns):
  seq, ms, tray_pos, pad_name, elapsed_s, timing_ok,
  post_prandial, pregnant, on_meds,
  dark_r, dark_g, dark_b, dark_c,
  net_r, net_g, net_b, net_c,
  r_norm, g_norm, b_norm, c_norm,
  r_chr, g_chr, b_chr, pred_class, pred_label,
  strip_lot, target_class
"""

import argparse
import pathlib
import sys
import numpy as np
import pandas as pd
from sklearn.ensemble import RandomForestClassifier
from sklearn.metrics import classification_report, confusion_matrix
from sklearn.model_selection import StratifiedGroupKFold, StratifiedKFold

FEATURE_COLS = [
    "r_norm", "g_norm", "b_norm", "c_norm",
    "r_chr", "g_chr", "b_chr",
    "rg_ratio", "gb_ratio", "rb_ratio",
    "log_r", "log_g", "log_b",
]


def engineer_features(df: pd.DataFrame) -> pd.DataFrame:
    """Compute white-normalized reflectance ratios and Beer-Lambert-inspired log optical density."""
    eps = 1e-4
    out = df.copy()
    out["rg_ratio"] = out["r_norm"] / (out["g_norm"] + eps)
    out["gb_ratio"] = out["g_norm"] / (out["b_norm"] + eps)
    out["rb_ratio"] = out["r_norm"] / (out["b_norm"] + eps)
    # Approximate optical density (-log10 reflectance) linearizes dye concentration response
    out["log_r"] = -np.log10(np.clip(out["r_norm"], eps, 2.0))
    out["log_g"] = -np.log10(np.clip(out["g_norm"], eps, 2.0))
    out["log_b"] = -np.log10(np.clip(out["b_norm"], eps, 2.0))
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description="Train & export Skali offline emlearn model.")
    parser.add_argument("--csv", required=True, type=pathlib.Path, help="Path to labeled bench CSV dataset.")
    parser.add_argument("--pad", default="GLUCOSE", help="Target pad_name to model (e.g., GLUCOSE, KETONES, PROTEIN, SG).")
    parser.add_argument("--out-header", default=pathlib.Path("exported/skali_model.h"), type=pathlib.Path,
                        help="Output C99 header path for ESP32-C6.")
    parser.add_argument("--n-estimators", type=int, default=15, help="Number of trees (kept small for ESP32-C6 Flash/RAM).")
    parser.add_argument("--max-depth", type=int, default=6, help="Max tree depth (limits overfitting and code size).")
    args = parser.parse_args()

    if not args.csv.exists():
        print(f"ERROR: Dataset file not found: {args.csv}", file=sys.stderr)
        print("Capture real bench measurements with firmware/src/main.cpp first.", file=sys.stderr)
        return 1

    df = pd.read_csv(args.csv)
    if "timing_ok" in df.columns:
        before_n = len(df)
        df = df[df["timing_ok"].astype(int) == 1].copy()
        dropped_n = before_n - len(df)
        if dropped_n > 0:
            print(f"Excluded {dropped_n} expired/out-of-window rows (timing_ok == 0).")

    df = df[df["pad_name"].str.upper() == args.pad.upper()].copy()
    if len(df) < 20:
        print(f"ERROR: Found only {len(df)} rows for pad '{args.pad}'. Capture >= 100 labeled readings before training.", file=sys.stderr)
        return 1

    df = engineer_features(df)
    X = df[FEATURE_COLS].to_numpy(dtype=np.float32)
    y = df["target_class"].astype(int).to_numpy()

    clf = RandomForestClassifier(
        n_estimators=args.n_estimators,
        max_depth=args.max_depth,
        min_samples_leaf=3,
        random_state=42,
    )

    # Prefer lot-grouped cross-validation when multiple strip lots exist (prevents lot leakage)
    if "strip_lot" in df.columns and df["strip_lot"].nunique() >= 3:
        splitter = StratifiedGroupKFold(n_splits=min(5, df["strip_lot"].nunique()))
        splits = splitter.split(X, y, groups=df["strip_lot"])
        cv_mode = "StratifiedGroupKFold (by strip_lot)"
    else:
        splitter = StratifiedKFold(n_splits=5, shuffle=True, random_state=42)
        splits = splitter.split(X, y)
        cv_mode = "StratifiedKFold (5-fold)"

    oof_preds = np.zeros_like(y)
    for train_idx, val_idx in splits:
        clf.fit(X[train_idx], y[train_idx])
        oof_preds[val_idx] = clf.predict(X[val_idx])

    print(f"=== Skali Offline Validation ({args.pad} | {cv_mode} | n={len(df)}) ===")
    print(classification_report(y, oof_preds, zero_division=0))
    print("Confusion Matrix:\n", confusion_matrix(y, oof_preds))

    # Refit on full bench dataset and export auditable C99 header via emlearn
    clf.fit(X, y)
    try:
        import emlearn
    except ImportError:
        print("Install emlearn (`pip install emlearn`) to export the ESP32-C6 C99 header.", file=sys.stderr)
        return 2

    args.out_header.parent.mkdir(parents=True, exist_ok=True)
    cmodel = emlearn.convert(clf, method="inline")
    cmodel.save(file=str(args.out_header), name=f"skali_{args.pad.lower()}_model")
    print(f"Exported auditable C99 TinyML header -> {args.out_header}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
