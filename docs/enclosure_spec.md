# Skali Enclosure & Optical Chamber Specification

> **Status:** Design stage — mechanical CAD and 2D laser-cut layouts generated to match the KiCad carrier PCB (`82.0 × 52.0 mm`) and off-the-shelf Kampala modules; not yet cut or assembled.

---

## 1. Optical Geometry Requirements

Reliable dipstick colorimetry depends far more on **repeatable dark-box geometry** than on expensive microcontrollers. Both enclosure options enforce three non-negotiable mechanical dimensions:

| Parameter | Dimension | Purpose |
| :--- | :---: | :--- |
| **Optical Working Distance** | **10.0 mm** | Distance from upside-down TCS34725 (or Phase 2 AS7341) IC lens face (`Z = 14.5 mm`) to top surface of the Dirui H10 reagent pad (`Z = 4.5 mm`). Prevents specular glare while keeping the illumination spot bright and uniform. |
| **Optical Aperture** | **3.5 × 3.5 mm** | Matte-black acrylic mask centered directly above the target pad. Restricts sensor field-of-view inside a single `5.0 × 5.0 mm` reagent pad, eliminating neighbor-pad color bleed and oblique stray light. |
| **Strip Guide Channel** | **5.3 mm wide** | Smooth channel guiding a rigid sliding tray (`5.15 mm` wide) carrying a standard `5.0 mm` wide Dirui H10 strip. Prevents lateral shift during insertion. |

---

## 2. Option A (Recommended): 3.0 mm Laser-Cut Matte-Black Acrylic

### Why Laser-Cut Acrylic Beats FDM 3D Printing for Urinalysis
- **Hygiene & Disinfection:** FDM 3D prints have microscopic inter-layer ridges that trap liquid and bacteria. Smooth cast black acrylic wipes completely clean with **70% isopropyl alcohol or dilute bleach** between specimens.
- **Same-Day Local Kampala Fabrication:** Signage and laser-cutting shops along **Nasser Road and Nkrumah Road** cut 2 mm / 3 mm cast black acrylic on the same day for ~UGX 45,000 (~USD 12) — saving ~UGX 75,000 compared to 3D printing.
- **No Complex 3D Supports:** All walls, optical baffles, and apertures are flat 2D plates assembled with acrylic solvent cement and 4 × M3 brass standoffs (allowing the top lid to unscrew cleanly for sensor cleaning or Phase 2 AS7341 upgrade).

### Fabrication Files (1:1 Millimeter Scale, Single A4 Sheet `297 × 210 mm`)
- **Shop-ready DXF (RDWorks / LightBurn / CorelDRAW / AutoCAD):** [`../enclosure/laser_cut/skali_acrylic_3mm_layers.dxf`](../enclosure/laser_cut/skali_acrylic_3mm_layers.dxf)
- **Vector SVG reference:** [`../enclosure/laser_cut/skali_acrylic_3mm_layers.svg`](../enclosure/laser_cut/skali_acrylic_3mm_layers.svg)
- **Blender 5.3 Full 3D CAD Assembly:** [`../enclosure/blender/skali_enclosure.blend`](../enclosure/blender/skali_enclosure.blend)
- **3D Meshes:** [`../enclosure/exports/skali_enclosure_assembled.stl`](../enclosure/exports/skali_enclosure_assembled.stl), [`../enclosure/exports/skali_enclosure_assembled.glb`](../enclosure/exports/skali_enclosure_assembled.glb)

### Outer Dimensions & Vertical Z-Stack (`106.0 × 68.0 × 42.0 mm`)

```text
Z = 39.0 .. 42.0 mm  │ Part B: Top Lid (3 mm acrylic) — 0.96" OLED window, SW1/SW2 caps, LED hole
Z = 23.6 .. 35.5 mm  │ ESP32-C6-DevKitC-1 plugged into Carrier PCB sockets (USB-C -> Left Wall cutout)
Z = 22.0 .. 23.6 mm  │ Skali KiCad Carrier PCB (82 x 52 mm) on 4 x M3 brass standoffs
Z = 16.5 .. 19.5 mm  │ Part J: Sensor Mounting Bridge (3 mm acrylic, M2.5 holes for TCS34725 / AS7341)
Z = 14.5 .. 16.1 mm  │ Upside-down TCS34725 Breakout (IC lens face at Z = 14.5 mm)  <──┐
Z =  9.0 .. 14.5 mm  │ Parts I1+I2: Matte-black optical baffle chimney (14x14 mm)     │ EXACT 10.0 mm
Z =  6.0 ..  9.0 mm  │ Part H: Optical Aperture Plate (3.5 x 3.5 mm centered cutout)  │ WORKING DIST.
Z =  3.0 ..  6.0 mm  │ Parts G1+G2: 5.3 mm Strip Guide Rails + Dirui H10 Tray (pad at Z = 4.5 mm) <──┘
Z =  0.0 ..  3.0 mm  │ Part A: Bottom Base Plate (3 mm acrylic, 106 x 68 mm)
```

### Strip Carrier Tray Alignment Marks (`Part K`)
Laser-engrave crisp white alignment ticks at **7.5 mm center-to-center spacing** along the protruding handle of the sliding tray (`128 × 5.15 mm`, 1.5–2 mm matte PVC or acrylic):
- **`0 REF`** — Matte white PTFE/ceramic calibration reference tile centered under the aperture
- **`1 GLU`** — Dirui H10 Glucose pad (30 s window)
- **`2 KET`** — Dirui H10 Ketones pad (40 s window)
- **`3 PRO`** — Dirui H10 Protein pad (60 s window)
- **`4 SG`**  — Dirui H10 Specific Gravity pad (45 s window)

---

## 3. Option B (Fastest Bench Alternative): Standard Matte-Black ABS Project Box

If you want to begin bench logging in Kampala before visiting a laser-cutting shop (~UGX 15,000, saving UGX 30,000):

1. Source a standard **~100 × 60 × 40 mm** matte-black ABS electronics enclosure locally.
2. Line glossy interior walls around the optical bay with **matte-black electrical tape or black craft paper** to eliminate stray internal bounce.
3. Glue two straight strips of cut-up PVC card (`1.5–2 mm` thick) onto the inside floor exactly **5.3 mm apart** to form the strip guide channel.
4. Cut a narrow **5.8 × 3.5 mm** slot in the right side wall aligned with the channel floor, and a **14 × 8.5 mm** USB-C cutout in the left side wall.
5. Mount the TCS34725 breakout **upside-down** on brass standoffs fixed to the underside of the lid (or an internal bracket) so the sensor face sits **10.0 mm** directly above the strip pad, separated by a thin matte-black card mask with a clean **3.5 × 3.5 mm** square aperture.
6. Mark crisp white paint/tape index ticks (`0 = White Ref`, `1 = Glucose`, `2 = Ketones`, `3 = Protein`, `4 = SG`) on the sliding strip handle so every pad stops at the exact same optical center.
