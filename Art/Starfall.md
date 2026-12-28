# Starfall crew

Lyra (10) carries a working meridian behind her crown. Beryl (11) wears an exposed escapement on her left shoulder. The characters use sealed helmets. All model dimensions in cm, forward X, right Y, up Z, clockwise UE triangle rows with swatches in sRGB.

| Asset | triangles / swatches | X | Y | Z |
| --- | --- | --- | --- | --- |
| deck_lyra | 11388 / 17 | -29.43…31.36 | ±49.20 | -59.5…53 |
| lyra_orrery | 868 / 4 | -1.51…2.77 | ±33.37 | ±33.37 |
| deck_beryl | 14080 / 16 | -29.43…31.95 | ±49.90 | -59.5…47.57 |
| beryl_foundry | 664 / 7 | -2.31…3.36 | ±11.39 | ±11.39 |
| lyra, beryl | 184 / 6 each | -8.54…-5.87 | -7.15…-.86 | .7…5.6 |

Attach optional extra to DisplayGun as sibling of the armor overlay, inheriting unit relative scale. Roll in UE degrees around local X. Lyra at (-28,0,21) runs +27°/s. Beryl at (10,-36,15) runs −48°/s. On hide or swap clear this child. Base works alone. Use lyra and beryl as first-person pin meshes with ordinary Highline and Kiln offsets. Use Content/Portraits/Lyra.png and Beryl.png for UI.

## Rebuild

Run from Art in a staging clone with Blender 5.3.1 and Python with NumPy and Pillow installed.

```
python -B Starfall.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P StarfallStudio.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P StarfallStudio.py -- --studies
blender -b --factory-startup -t 2 --python-exit-code 1 -P StarfallStudio.py -- --portraits
blender -b --factory-startup -t 1 --python-exit-code 1 -P StarfallRig.py
python -B StarfallQA.py
```

The Blender re-open test verifies animation curves, serialized colors and geometry, plus 864 sampled rotating part and armor fits. Only the axle contacts the body. Plate pivot (5.5,0,-26). The portable QA reads existing HighlineCheck, Kiln/Integrated weapon frames and Undertow/Runtime armor from this project if the models are staged separately. All 74 pin placements intersected receiver geometry. The deck projection test sampled 36 yaw steps, two settle values and 3 aspect ratios with rolling envelopes and all armor overlays. Projected combined extents in a centered 1280×720 reference frame were x 741…1103, y 96…521. Both 1008×1152 Cycles portraits have clear margins. These are offline geometry tests. Game shading and the final layout should be checked in-engine.
