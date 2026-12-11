# Skali — Open-Source Offline ESP32-C6 Urine-Strip Optical Reader

> **CURRENT STAGE: Design stage — hardware and clinical performance not yet tested.**
>
> *This repository currently contains the complete pre-build hardware design (KiCad 10 schematic, 2-layer PCB, Gerbers, STEP, wiring guide), 3D mechanical CAD (Blender 5.3), 1:1 mm laser-cut acrylic fabrication files (DXF/SVG), starter firmware, TinyML pipeline scaffold, local Kampala BOM, and staged bench-to-hospital validation protocol. Physical measurements, calibrated strip datasets, and trained models will be added as hardware is built and tested.*

---

## Clinical Scope & Safety Guardrail

Skali is an **open-source, public-interest health screening research project** designed to make colorimetric urinalysis dipstick reading objective, repeatable, and 100% offline in resource-constrained community clinics.

- **Screening aid only — NOT a diagnostic device:** Urine dipstick chemistry detects glycosuria, ketonuria, proteinuria, and specific gravity changes, **it cannot diagnose diabetes mellitus or replace laboratory blood HbA1c, fasting plasma glucose, or hospital clinical chemistry**.
- **Privacy by architecture:** All optical signal normalization and TinyML inference run **100% offline on an ESP32-C6 microcontroller** (`emlearn` C99 decision trees). Zero patient health data leaves the device, and no smartphone, cloud API, or vendor subscription is required.

---

## Project Overview

Visual interpretation of multi-pad urine test strips (such as **Dirui H10**) in primary health centers suffers from ambient lighting variability, observer subjectivity, and inconsistent pad reaction timing. Commercial automated strip analyzers are costly, proprietary, and hard to repair locally.

**Skali** addresses this as sovereign, locally replicable public-interest infrastructure:
- **100% locally sourceable Phase 1 build in Kampala (~UGX 374,550 – 407,550):** Built around an ESP32-C6-DevKitC-1, a locally stocked TCS34725 RGB optical sensor (`I2C 0x29`), a 0.96" SSD1306 OLED (`I2C 0x3C`), and a smooth, wipe-clean **3.0 mm laser-cut matte-black acrylic dark box** fabricated same-day on Nasser Road / Nkrumah Road (or a standard matte-black ABS project box).
- **Drop-in Phase 2 spectral upgrade (`AS7341`, `I2C 0x39`):** The carrier PCB and sensor mounting bridge support upgrading from 4-channel RGBC (TCS34725) to 11-channel narrowband visible/NIR spectral sensing (AS7341) with zero enclosure redesign.
- **Auditable offline TinyML:** Dark-offset subtraction + white-reference normalization + Beer–Lambert optical density features fed into compact, human-auditable `scikit-learn` → `emlearn` tree ensembles running directly on the ESP32-C6.

---

## Visual Design Previews (Design Stage)

### 3D Enclosure & Optical Chamber (Blender 5.3 CAD)

| Assembled Matte-Black Acrylic Reader | Optical Cross-Section (10.0 mm Working Distance) |
| :---: | :---: |
| ![Skali Hero Assembled](enclosure/renders/hero_assembled.png) | ![Skali Optical Cross-Section](enclosure/renders/optical_cross_section.png) |

| Exploded Layer Assembly (3 mm Acrylic + PCB + Optics) |
| :---: |
| ![Skali Exploded Assembly](enclosure/renders/exploded_assembly.png) |

### Carrier PCB & Electrical Design (KiCad 10 — 0 ERC / 0 DRC Violations)

| Carrier PCB Top 3D View | Carrier PCB Isometric 3D View |
| :---: | :---: |
| ![Skali PCB Top](hardware/exports/skali_pcb_3d_top.png) | ![Skali PCB Isometric](hardware/exports/skali_pcb_3d_iso.png) |

---

## Repository Contents

| Directory / File | Contents | Stage |
| :--- | :--- | :--- |
| [`hardware/kicad/`](hardware/kicad/) | Complete **KiCad 10** project (`skali_reader.kicad_pro`, `.kicad_sch`, `.kicad_pcb`) — verified **0 ERC** & **0 DRC** violations | Design stage (not fabbed) |
| [`hardware/exports/`](hardware/exports/) | Schematic PDF/SVG, PCB layout SVG, BOM CSV, production **Gerbers + Excellon drill**, 3D **STEP**, and 3D board renders | Exported from KiCad 10 |
| [`hardware/wiring.md`](hardware/wiring.md) | Block diagram, master ESP32-C6 GPIO table, 3.3 V safety rule, and module-based bench hookup guide | Design stage |
| [`enclosure/blender/`](enclosure/blender/) | Parametric **Blender 5.3** 3D CAD assembly (`skali_enclosure.blend`) | Design stage |
| [`enclosure/laser_cut/`](enclosure/laser_cut/) | 1:1 mm **DXF & SVG** laser-cutting sheets for 3 mm matte-black acrylic (single A4 `297 × 210 mm` sheet for Nasser/Nkrumah Rd shops) | Ready for test cut |
| [`enclosure/exports/`](enclosure/exports/) | Assembled 3D meshes (`skali_enclosure_assembled.stl`, `.glb`) | Design stage |
| [`docs/enclosure_spec.md`](docs/enclosure_spec.md) | Optical geometry spec (`10.0 mm` path, `3.5 × 3.5 mm` aperture, `5.3 mm` strip channel) + Option A (acrylic) & Option B (ABS box) | Design stage |
| [`docs/budget.md`](docs/budget.md) & [`docs/bom_kampala.csv`](docs/bom_kampala.csv) | Itemized 100% local Kampala Phase 1 BOM (`UGX 407,550` acrylic / `UGX 374,550` ABS) + Phase 2 Fellowship $25,000 allocation | Pre-purchase quotes |
| [`docs/ml_approach.md`](docs/ml_approach.md) & [`ml/`](ml/) | Optical normalization, chromaticity/optical-density features, lot-grouped CV, and `scikit-learn` → `emlearn` C99 export scaffold | Pre-data scaffold |
| [`firmware/`](firmware/) | PlatformIO / Arduino ESP32-C6 starter firmware matching KiCad pinout (white-ref calibration, dark subtraction, USB-Serial CSV logger) | Untested starter code |
| [`docs/testing_plan.md`](docs/testing_plan.md) | Staged verification protocol: Phase 1 synthetic bench standards (0–1,000 mg/dL) → Phase 2 IRB-approved paired hospital lab validation | Planned protocol |

---

## Hardware Architecture Highlights

- **MCU:** ESP32-C6-DevKitC-1 (`GPIO6` SDA, `GPIO7` SCL — shared 3.3 V I²C bus; `GPIO4` INT, `GPIO5` LED illumination gate; `GPIO10`/`GPIO11` Capture & Calibrate buttons; `GPIO2` Status LED; `GPIO3` Piezo timer buzzer).
- **Optical Chamber Geometry:**
  - **10.0 mm** fixed working distance between upside-down optical sensor face and Dirui H10 reagent pad
  - **3.5 × 3.5 mm** matte-black optical aperture mask to prevent neighbor-pad bleed and stray light
  - **5.3 mm** smooth guide channel with indexed sliding strip carrier tray (`0 = White Ref`, `1 = Glucose`, `2 = Ketones`, `3 = Protein`, `4 = SG`)
- **Hygiene:** Smooth solvent-bonded cast black acrylic wipes clean with 70% isopropyl alcohol or dilute bleach, avoiding porous FDM 3D-print layer seams.

---

## Roadmap

1. **Phase 1 — Local Kampala Bench Prototype (Near-Term):** Source parts locally (Neriko Electronics / Bbiri Centre / Nasser Rd laser cut), flash `firmware/src/main.cpp`, verify dark-box noise & white-ref repeatability, capture 100+ synthetic glucose standard readings (`0–1,000 mg/dL`), and publish the first real bench dataset & trained `emlearn` header.
2. **Phase 2 — Spectral Hardware & Clinical Reference Validation (Proposed 12-Month Mozilla Fellowship, June 2027 – May 2028):** Upgrade to AS7341 11-channel spectral hardware, manufacture 15–20 open-source pilot units, complete Ugandan ethics (REC/UNCST) review, run paired validation against hospital automated urinalysis analyzers and blood HbA1c / fasting plasma glucose, and release the open calibration dataset and repair manuals.

---

## Contributors & Governance

- **Project Lead & Author:** **John Paul Rugaba** (Sangyin), Kampala, Uganda — project concept, hardware & optical architecture, offline TinyML design, local Kampala BOM, and staged validation plan.
- **Target Fellowship Alignment:** Proposed independent public-interest project for the **Mozilla Foundation Fellowship (Track II — Independent)** spanning *Biotechnology & Physical AI*, *Sovereign AI & Public Infrastructure*, and *Public-Interest AI*.
- **Open Licenses:** Hardware & CAD under **CERN-OHL-P v2**, Firmware & ML under **MIT**, Documentation under **CC BY 4.0**. See [`LICENSE`](LICENSE) and [`CONTRIBUTING.md`](CONTRIBUTING.md).
