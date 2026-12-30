# Railhead | Rolling stock and route markers

The primary review sheet is **RailheadContact.png**, assembled from eight transparent Blender Cycles studies. RailheadStock.png shows upper and lower vehicle views. RailheadArchitecture.png shows landmarks, station windows, entries and call buttons. RailheadStories.png follows districts 80 through 103 across the rows. Each relief illuminates one of six lamps to indicate its stop within the line.

| Route | Stock and cargo | Landmark | Near body + rotor | Distant car | Landmark near / far |
|---|---|---|---:|---:|---:|
| 80–85 leaf | Pearl horticultural car, sage beds and a rotating flower | Aqueduct wheel with radial scoops | 8788 + 1044 | 1204 | 6928 / 1176 |
| 86–91 oxide | Salvage hauler, cable drums and a three-weight dynamo | Hydraulic derrick and hanging jaws | 8944 + 1152 | 1252 | 5812 / 1152 |
| 92–97 codex | Mobile archive, scroll canisters and a revolving bookshelf | Cylindrical tower of vellum and lamps | 8896 + 1418 | 1524 | 6380 / 1308 |
| 98–103 dusk | Optical survey train and four radial telescopes | Forked interferometer with independent optics | 8432 + 1404 | 1396 | 6164 / 1176 |

## Integration

Merge Source/Flux/RailArt.h and RailArt.cpp. Copy the 56 Content/Models/rail_*.tri assets as loose model files in the same deployment as the other .tri files. Railhead.cpp owns actors and runtime timing. Before registration, call RailArt::Load with a mesh, a name without extension, a linear display color including intensity, cull distance in cm and the moving flag. A non-null returned material instance uses Color for the dynamic lamp. Static-only parts normally return null. No code changes are needed for the existing M_Galleria and M_Signal materials.

- Names use rail_ followed by leaf, oxide, codex or dusk, then _car, _rotor, _car_lo, _beacon, _beacon_lo, _portal, _facade, _landing or _story0 through _story5. The game-thread cache accepts exactly these 56 names and retains CPU triangle data only. Missing or invalid files leave the destination unmodified.
- +X forward, +Y right, +Z up. Distances in cm. Train fits ±655 X, ±210 Y, Z0–455 before rotor. The rotor attaches at (0,0,310) and yaws about Z, within radius 208 and local Z0–180. Present the rotor and near car together. The distant car includes a low-detail fixed rotor. The same root never needs a mesh rebuild during travel.
- Beacons fit within radius 330 and height 895. Their opaque plinth encloses radius 127 through Z295. Wall reliefs face +X. Portal clearance |Y|≤241 up to Z305. Landing button pivot is floor center, radius 74 maximum, height 182. Aim at (0,0,136). Keep collision in the separate level implementation.
- M_Galleria uses linear RGB and a 150 cm UV0 repeat. Stable local-space variation simulates streaks, exposed top surfaces and lower-body dust. FFF0FF is a static lamp, FF355C a dynamic cue. Dynamic cues use a separate M_Signal section. Force -BasicRailArt to exercise the basic-color fallback. A missing M_Signal falls back to BasicShapeMaterial, where the lamp hue remains controllable but loses emission.
- The vehicle near pair needs four sections total, the distant vehicle two, and a landing button two. Each beacon or wall kit needs one. All 56 prototypes together contain 122,578 triangles, 72 normal material sections, 440 sections via fallback. Actual draw cost depends on placement, visibility and shadow passes. Car and rotor cast close shadows, as does the high-detail landmark.

## Rebuild

From the Art directory run python -B Railhead.py to write meshes. The script is also the constructor for the editable Blender source. RailheadStudio.py builds the working .blend including named primitive vertex groups, sRGB export attributes, UVs and synchronized travel/rotation curves. The four detailed and four distant collections share a 240-frame loop. Enable the desired tier only. Timeline marks departure, pass, reversal and return. The keys illustrate an example shuttle. In play the rail controller supplies position and rotation.

```text
python -B RailheadQA.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P RailheadCheck.py -- --strict
blender -b --factory-startup -t 1 --python-exit-code 1 -P RailheadStudio.py
blender -b Railhead.blend -t 1 --python-exit-code 1 -P RailheadQA.py
blender -b Railhead.blend -t 1 --python-exit-code 1 -P RailheadMotion.py
python -B RailheadLOD.py
python -B RailheadStudy.py
blender -b Railhead.blend -t 1 --python-exit-code 1 -P RailheadCinema.py -- car0 car1 car2 car3 beacon0 beacon1 beacon2 beacon3
python -B RailheadContact.py
```

RailheadStudy uses the project's existing Art/HighlineReview.py rasterizer. RailheadLOD requires NumPy and Pillow. Contact sheet checks use Pillow. Blender 5.3.1 was used for the scene and all eight renders. The study lighting and shader are art references. The game uses its own lighting, line signal colors, travel curves and finish materials.

## Validation

All 56 files passed winding, volume, duplicate, section count, cost, bounding, portal and radial tests. Above the bearing every stationary surface remains outside a cylinder of radius 208, with the closest one at 221.18. The BVH component pass found one connected piece per exported file with no overlapping planar paint between different finishes. Reopening Blender matched all triangle positions to within 0.001 cm as well as all material export colors. The maximum matrix error over 2,892 movement samples was 0.000137 cm. Across 372 direct landing views out to ±75° and 96, 166 and 225 cm eye elevations, the minimum visible signal area on a centered 56 cm sample square was 23%.

The distance check compares binary silhouette masks at 1920-wide horizontal FOV 94° using 166 cm eye elevation, 1310 cm track height and 126 cm beacon stand height. All 384 matched views include both actual transitions and additional distances, headings and rotor phases. Mean near/far overlap per line was 92.9–94.7% for stock and 95.5–96.0% for landmarks. The lowest single overlap was 87.9% on a moving optical head. RailheadLOD_*.png show the differences in orange and mint. These offline tests do not measure engine frame rate. No Unreal process was started for art validation.

