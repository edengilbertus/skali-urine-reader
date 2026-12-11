# Skali Bill of Materials & Budget Estimates

> **Status:** Design stage — local Kampala component quotes compiled for pre-build planning; hardware has not yet been purchased or assembled.

---

## 1. Phase 1 Bench Prototype Budget (100% Local Kampala Sourcing)

By substituting the locally stocked **TCS34725 RGB color sensor** (UGX 20,000) for the imported AS7341 spectral sensor (UGX 175,000 + 2–3 week import lead time) and replacing FDM 3D printing (UGX 120,000) with either **laser-cut 3 mm black acrylic** or a **matte-black ABS project box**, every Phase 1 component can be sourced in Kampala within **1–2 days with zero imports**.

- **Option A (Recommended — Laser-Cut Matte-Black Acrylic):** **~UGX 407,550** (~USD 110) including 10% contingency
- **Option B (Fastest DIY — Standard Black ABS Project Box):** **~UGX 374,550** (~USD 101) including 10% contingency
- **Savings vs. original imported AS7341 + 3D-printed quote (UGX 655,050):** UGX 247,500 – 280,500 saved immediately.

### Itemized Kampala Quotation

| # | Item | Qty | Est. Cost (UGX) | Local Kampala Source | Notes |
| :-: | :--- | :-: | --: | :--- | :--- |
| 1 | ESP32-C6-DevKitC-1 (USB-C, RISC-V) | 1 | 65,000 | Neriko Electronics (Wandegeya) | Runs off USB-C for Phase 1 bench testing (battery deferred) |
| 2 | TCS34725 RGB + Clear Optical Sensor Breakout | 1 | 20,000 | Neriko Electronics (Wandegeya) / Bbiri Centre (Mengo Hill Rd, MoMo Pay) | Drop-in Phase 1 substitute for AS7341; I²C `0x29`, 3.3 V logic |
| 3 | 0.96" SSD1306 I²C OLED Display (128×64) | 1 | 22,000 | Neriko Electronics / Bbiri Centre | I²C `0x3C`, shared bus |
| 4 | Dirui H10 Urinalysis Reagent Strips (100-strip tube) | 1 | 48,000 | Local Kampala medical supply / pharmacy | 10-parameter dipsticks (Glucose, Ketones, Protein, SG, etc.) |
| 5 | Breadboard, Jumper Wires, Pin Headers & Perfboard | 1 set | 25,000 | Neriko Electronics / Bbiri Centre | Module-based bench build before optional carrier PCB fab |
| 6 | Tactile Switches (×2), 3.3 V Buzzer, 3 mm LED, Resistors & Caps | 1 kit | 15,500 | Neriko Electronics / Bbiri Centre | Matches KiCad schematic (`SW1`, `SW2`, `BZ1`, `D1`, `R1`–`R4`, `C1`–`C4`) |
| 7 | M3 & M2.5 Brass Standoffs, Machine Screws & Nuts | 1 set | 18,000 | Kampala electronics / hardware shops | Locks exact **10.0 mm** optical working distance |
| 8 | Shielded USB-C Data & Power Cable (1 m) | 1 | 12,000 | Local Kampala electronics shop | Power + 115200 baud CSV data logging |
| 9 | Bench Standards & Hygiene Supplies | 1 kit | 65,000 | Local pharmacy / lab supply | Dextrose/glucose standards, distilled water, syringes, gloves, alcohol wipes, white reference tile |
| 10 | Local Sourcing Transport, Solder & Flux | 1 lot | 35,000 | Kampala local | Assembly consumables |
| | **Common Electronics & Bench Subtotal** | | **325,500** | | |
| 11A | **Option A:** 3 mm Matte-Black Cast Acrylic + Same-Day Laser Cutting + Solvent Cement | 1 A4 sheet | 45,000 | Nasser Road / Nkrumah Road signage & fabrication shops | Uses `enclosure/laser_cut/skali_acrylic_3mm_layers.dxf`; smooth, wipe-clean with alcohol/bleach |
| 11B | **Option B:** Standard Matte-Black ABS Project Box (~100×60×40 mm) + Matte Tape + PVC Strip Rails | 1 box | 15,000 | Local electronics shop | Fastest bench alternative; matte lining suppresses internal reflection |

#### Totals Summary

| Configuration | Subtotal (UGX) | 10% Contingency (UGX) | **Estimated Total (UGX)** |
| :--- | --: | --: | --: |
| **Option A — Laser-Cut Matte-Black Acrylic (Recommended)** | 370,500 | 37,050 | **407,550** |
| **Option B — Standard Black ABS Project Box** | 340,500 | 34,050 | **374,550** |

*Note: All UGX figures are local Kampala planning estimates and may vary with shop stock and exchange rates. See [`bom_kampala.csv`](bom_kampala.csv) for machine-readable CSV format, and [`../hardware/exports/skali_bom.csv`](../hardware/exports/skali_bom.csv) for the KiCad carrier PCB component BOM.*

---

## 2. Phase 2 Fellowship Project Budget Allocation ($25,000 USD — Proposed 12-Month Plan)

Under Mozilla Foundation Fellowship Track II (Independent), the proposed **$25,000 USD project budget** (June 2027 – May 2028) addresses the technical and clinical validation bottlenecks that cannot be solved at bench scale alone:

| Budget Category | Proposed Allocation (USD) | Scope & Public-Good Deliverable |
| :--- | --: | :--- |
| **Hybrid Spectral + Potentiostat Hardware & Pilot Manufacturing** | $6,500 | Import AS7341 11-channel spectral sensors (`0x39`), add the ~$4.20/unit 2-op-amp capillary blood-glucose potentiostat front-end (`MCP6002`, 0.1% precision resistors, strip edge connectors, `SHT40` temp sensors; see [`../hardware/phase2_potentiostat.md`](../hardware/phase2_potentiostat.md)), fabricate 15–20 Phase 2 carrier PCBs + laser-cut wipeable enclosures, optical reference tiles, and multi-lot urine + capillary blood glucose test strips & control solutions. |
| **Hospital Lab Reference Validation & Reagents** | $8,500 | Paired clinical reference assays (automated hospital urinalysis analyzer + laboratory venous plasma glucose + blood HbA1c comparisons under ISO 15197:2013 & error-grid evaluation) with a confirmed Ugandan clinical/laboratory research partner. |
| **Institutional Ethics (IRB) & Regulatory Pathway** | $3,500 | Institutional ethics review fees (e.g., Ugandan REC / UNCST research clearance), informed consent translation (English / Luganda), data governance audit, and regulatory scoping (Uganda NDA). |
| **Open Calibration Dataset, Documentation & Community Workshops** | $3,500 | Open-access de-identified optical calibration dataset publication, bilingual repair & calibration manuals, and hands-on build/calibration workshops with Kampala makerspaces and community health workers. |
| **Test Instrumentation & Bench Calibration Equipment** | $1,800 | Precision digital scale, pH/conductivity reference meters, controlled-temperature strip incubator/timer jig, and multimeter/logic analyzer for reproducible open-hardware QA. |
| **Contingency (Hardware Shipping, Customs & Logistics)** | $1,200 | Import customs duties, calibration re-runs, and replacement consumables. |
| **Total Proposed Phase 2 Project Budget** | **$25,000** | |
