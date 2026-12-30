# Relayfall magnetic express

The original train has a swept glass cab, wraparound belt, twin cylindrical lamps, raised exchanger deck, side stator vents and low induction shoes. The observation car carries skylights, two banks of passenger windows and paired platform doors. A wing emblem repeats on the kiosk, where a raised fare reader sits below the timetable. The overhead beacon is visible from upper platforms.

[Line studies](Transit.png) · [Approach, dwell and departure](TransitRoute.png) · [Editable animated scene](Transit.blend)

## Integration

Use Content/Models/relay_engine.tri, relay_wagon.tri and relay_stop.tri. The optional distant versions append _lo before .tri. Each row is sRGB then three vertices, in the existing Unreal triangle order. The ordinary outward normal is (C−A) × (B−A) for the serialized rows. No negative scales, separate rotors, transparent glass or dynamic lights. The district renderer owns lifetime, line coloring, animation, flight height, collision and interaction. This art kit adds no C++ dependency.

|Kit|Half X × half Y × full Z, cm|Close triangles / sections|Distance triangles / sections|
|---|---:|---:|---:|
|Engine|725 × 205 × 425|6,040 / 9|1,648 / 8|
|Wagon|450 × 196 × 380|3,112 / 9|904 / 7|
|Stop|90 × 65 × 285|1,392 / 9|352 / 8|

Origin at bottom center, +X forward, +Y right, +Z up in centimeters. The fixed interaction face of the stop looks along +X.

- Engine door center (−82, ±190, 221). Wagon door center (0, ±185, 215). Typical sill height 105 cm. Allow for hover height separately.
- Ticket reader (89, 0, 142), route graphic (55, 0, 203), stop-request lamp (−20, 0, 277).
- Magnetic shoe centers at y=±130. Sample each car independently along the route, at lead distance minus 0, 1370 and 2460 cm. Orient +X along the local tangent. Leave about 725 cm or more of straight approach before and after a tight platform. The demo uses 745 cm extensions. Keep kiosks and hard details outside the swept footprint around bends.
- Per line, cache the section meshes once and update their rigid transforms. A lead plus two wagons costs 12,264 triangles in 27 color sections before platform details, or 3,456 triangles in 22 sections at distance. The optional low models suit long views. Preserve the original close bounds for culling.

Interpret exact red-channel values on integer bytes **before** linearization. 254 selects the main body, 253 the trim and 255 the lamp. Other colors are literal sRGB. Use the district's signal multiplier, nominally 2.45, on lamp sections only.

|Line|Body|Trim|Signal|
|---|---|---|---|
|40 Switchyard|9E2741|FFE4A5|FF9536|
|41 Arcglass|0960A4|DBFBF4|45EAFF|
|42 Levity Quay|E96B29|172746|D7FC67|
|43 Summit Cable|FFE6CB|17616E|FFC561|

## Source and reproduction

Transit.blend contains four animated line collections. Select each line's boarding or full consist camera. Frame 1 approaches, frame 31 starts braking, frames 76–106 align the lead door with world X=0, then the assembly departs by frame 181. The demo uses continuous velocity and acceleration on a 33.6 m radius curve and a 920 cm/s cruise speed. Each linked model has part-named vertex groups and per-object color slots. Make a mesh single-user before changing only one instance. The hidden distance collection provides alternative meshes. Guideways, platforms and cameras are demonstration fixtures, excluded from the .tri exports. The runtime Levity hull and district architecture are separate work.

The scripted source is authoritative for .tri and .blend regeneration. Save any hand-edited variations separately before rerunning. From this Art folder, with Python and Blender 5.3 on PATH, run the following.

```
python -B Transit.py
python -B TransitQA.py
python -B TransitAudit.py
python -B TransitDistance.py
python -B TransitStudy.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P TransitStage.py
blender -b Transit.blend -t 1 --python-exit-code 1 -P TransitQA.py
```

TransitDistance.py requires Pillow. TransitStudy.py uses Pillow, single-threaded NumPy and the Windows Bahnschrift font with a default fallback. The images use an offline rasterizer with directional and rim lights, screen-space shading and glow. They are model studies. Runtime lighting, projection and the actual district paths must be verified in Unreal by the integrator.

## Validation record

- All six exports passed finite coordinates, nonzero triangle area, no duplicate faces, paired directed edges, positive signed aggregate volume, bounds, material masks, rail support and budgets. Primitive connectivity and axis-aligned overlap audits found one connected assembly per mesh and zero candidate overlapping different-color parallel faces. The separating-axis connectivity check treats segmented lofts conservatively. These are geometric checks, not a proof of zero intersection.
- Reopened the Blender 5.3.1 scene using one thread. Compared all six meshes to the triangle files, including winding, material IDs and vertices within 0.001 cm. Verified 1,448 vehicle transforms across 181 frames and four palette sets.
- Tested 721 subframe positions. Minimum projected bounding separation was 128.68 cm between adjacent cars and 35 cm beside the fixture platform. A separate 25° tangent mismatch test sampled 101 angular splits per coupling and found at least 117.86 cm clear at the specified pitches. Other route geometries and shorter spacing need their own checks.
- Compared opaque silhouette intersection-over-union in 32 camera directions for each model pair. Mean / minimum were 97.35% / 96.56% for the engine, 97.68% / 96.63% for the wagon and 95.93% / 94.17% for the stop. The final kiosk retains its chamfered battery and signal spine after an earlier box proxy fell to 92.33% at an oblique angle.
- No editor, Unreal game, runtime build or player save was used for these checks.
