# Contributing to Skali

Skali is an open-source, public-interest optical urine-strip screening research project built for local replicability, repairability, and offline privacy in East Africa and beyond.

## Core Contribution Principles

1. **Radical Honesty About Validation Stage:** Never commit fabricated sensor readings, unverified clinical accuracy numbers, or undocumented model weights. All measurements must clearly declare hardware revision, strip lot, optical enclosure build, and whether data comes from synthetic bench standards or IRB-approved paired clinical samples.
2. **Local Replicability First:** Prefer off-the-shelf components, hand-solderable through-hole carrier PCBs, and flat 2D laser-cut acrylic or ABS enclosures that local clinics and makerspaces can build and repair without proprietary lock-in.
3. **100% Offline Patient Privacy:** Do not add cloud telemetry, mandatory smartphone accounts, or external API dependencies to on-device firmware.
4. **Clinical Safety Guardrails:** Keep all user-facing UI, OLED strings, and documentation clear that dipstick optical reading is a screening aid — never a replacement for blood HbA1c or laboratory clinical diagnosis.

## How to Contribute

- **Hardware (`hardware/kicad/`):** Open `skali_reader.kicad_pro` in KiCad 10+. Run both `kicad-cli sch erc` and `kicad-cli pcb drc` with zero violations before submitting PRs.
- **Enclosure (`enclosure/`):** Open `enclosure/blender/skali_enclosure.blend` in Blender 5.3+ or edit the 1:1 mm laser-cut layout (`enclosure/laser_cut/skali_acrylic_3mm_layers.dxf`). Preserve the **10.0 mm working distance**, **3.5 × 3.5 mm aperture**, and **5.3 mm strip channel**.
- **Firmware & ML (`firmware/`, `ml/`):** Keep GPIO definitions synchronized with `hardware/wiring.md`, and keep ML training scripts reproducible with lot-grouped cross-validation (`StratifiedGroupKFold`).
