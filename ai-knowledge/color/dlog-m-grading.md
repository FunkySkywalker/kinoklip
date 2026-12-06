# Grading DJI D-Log M footage in Kinoklip (measured on my own clips)

Measurements from one clip and one LUT, made 2026-12-06. They describe **my material**, not the app
in general; treat them as a starting point, not as a property of Kinoklip.

- Clip: `/mnt/ssd4/VideoEdit/Scratch/DjiMini5/20261205 Hochgrubenkopf/DJI_20261205094506_0107_D.MP4`
  (10-bit HEVC, container tagged bt709, content D-Log M).
- LUT: `/mnt/ssd4/VideoEdit/LUTs/DJI Mini 5 Pro D-Log M to Rec.709 LUT.cube` (33-point 3D,
  re-exported, neutral axis clean).

## The DJI LUT is a conversion plus a look — that is why it looks oversaturated

Not a Kinoklip bug. Measured on the clip: it crushes shadows (log 0.15 -> 0.072, log 0.20 -> 0.105),
squeezes the top (log 0.90-1.00 -> 0.926-1.000) and raises mean saturation 0.216 -> 0.352
(skin-range pixels 0.275 -> 0.448). Only about +0.06 of that comes from its tone curve; the rest is
a chroma stretch.

## Taming it

| Recipe | Mean saturation | Skin range | Side effects |
| --- | --- | --- | --- |
| Color Compressor (Color Space Rec.709 / Gamma 2.4, Saturation Threshold 50, Saturation Limit 130) **after** the LUT | 0.289 | 0.399 | median luma untouched — preferred |
| Apply LUT with Strength 80 | 0.326 | — | coarser, also flattens contrast |
| LUT alone | 0.352 | 0.448 | — |

Controls as named in the Inspector (`src/core/BuiltinVideoEffects9.cpp`, `BuiltinVideoEffects2.cpp`):
Color Compressor has Color Space (default Rec.709), Gamma (default Gamma 2.4), Highlight Threshold
(80) / Highlight Limit (200), Saturation Threshold (80) / Saturation Limit (120) and Amount; Apply
LUT has Strength. The Saturation Limit slider cannot go below 101, and the Highlight controls can
only pull values down, which is why they suit the "pull highlights before the LUT" case below.

## Where to put things in the chain

- Chroma order barely matters: saturation x1.2 before vs after the LUT gives 0.401 vs 0.397.
- Brightening **before** the LUT is dangerous: gain x1.45 pushes 26.6% of pixels outside the LUT's
  fixed 0-1 domain and `CubeLut` clamps them.
- Pulling highlights **down** before the LUT is safe and is the better place, because the LUT
  compresses the top 10% into 7% of the range.
- "Conversion last": do **not** use Media Pool > 3D LUT — it is prepended to the grade, so every
  Color page node lands after it. Use the Apply LUT effect (Inspector stack order is evaluation
  order) or a LUT node at the end of the node chain.

## Color Space Transform cannot decode D-Log M

The gamma list has no D-Log / D-Log M: see `kGamutEntries` / `kTransferEntries` in
`src/core/ColorSpaces.cpp` and the matching enums in `src/core/ColorSpaces.h` (adding a camera
transfer function means a new `Transfer` enumerator plus its case in the decode switch in
`ColorSpaces.cpp`, and the open spec row `docs/behavior-spec.md` 205.8 says exactly this is missing).

Measured approximations on this clip:

- DaVinci Wide Gamut / Gamma 2.4 -> Rec.709 / Gamma 2.2: mean saturation 0.241 (the LUT: 0.352),
  no contrast added (neutral axis 0.173/0.469/0.784 vs the LUT's 0.119/0.480/0.822), hues rotated by
  about 13 degrees.
- DaVinci Wide Gamut paired with DaVinci Intermediate on this footage: washed-out grey image. Do not
  use that pairing for D-Log M.

## Related app state

Which Kinoklip build has which colour tools, and what is still missing upstream:
[../branch/luttabfix.md](../branch/luttabfix.md).
