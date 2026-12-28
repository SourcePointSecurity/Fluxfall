# Ironwork · families 2–4

Three original service weapons use the existing Highline hands and crew insignia. Reed has a lacquered comb, scarlet arch sight, brass inlay and external sliding forearm. Ox has a heavy orange heat shield, square blue gate sight, fluted feed sprocket and exposed ammunition. Kite has an open skeletal stock, turquoise split posts and folding secondary handle. The two-digit markings on the rear casting identify patterns. Gameplay ammunition remains on the HUD.

## Asset binding

Keep the existing family IDs. Select the new prefix for the complete set only when the required pieces exist. The older shotgun, lmg and smg meshes remain intact for fallback. Attach moving pieces in frame space. Axes in centimeters, +X forward, +Y right, +Z up. `_preview` is an assembled still for inventories. The triangle counts exclude hands, pins and optional accessories.

| ID | Prefix | Animated set beyond frame, mag and action | Muzzle | Frame signal | Active tris | Sections |
|---|---|---|---|---|---:|---:|
| 2 | reed | pump, shell | 69,0,2.5 | #FF3D22 | 21,044 | 30 |
| 3 | ox | belt, roller | 77,0,2.5 | #4ABFFF | 28,476 | 30 |
| 4 | kite | grip | 43,0,2.5 | #31F9E6 | 17,236 | 25 |

All 17 files are lowercase, e.g. reed_frame.tri. The previews include all stowed moving parts. The segmented lamps are on the frame. Flash the lamp toward white at discharge and decay over the action return, keeping its resting hue distinct. The surround, numerals, screws and register marks remain physical colors. The bronze swatch #C38140 matches SurfaceFinish. Cool neutral steel and silver trigger the existing rail and exposed-metal cases. Deep shadow cuts #0B111A and #171F2A stay dark below the enamel threshold. The principal body colors accept finish swaps. Register the three prefixes by ID if the runtime keeps the old catalog names. Include pump and grip in the frame mask, roller, belt and shell as accessory parts.

## Grip and mounting points

The right wrist stays at (−6,4,−9), neutral. Trigger relative translation (7,−.55,3.2), yaw −10° × finger. Badge offset (0,−3.15,0). Standard cast and reload poses retain the firing hand. Support sockets are frame-local. Load sockets follow the magazine's own transform. Use the detachable hand transfer on all three, including Reed. All unspecified angles are zero.

| Family | Support | Load |
|---|---|---|
| Reed | Cradle (32,−8.51,−5.495) plus pump travel | Load (8.42,−5.15,−8.43) |
| Ox | Cradle (32,−8.415,−4.86) | Box (12,−14.38,−17.05) |
| Kite | Vertical (16.58,−5.99,−7.07), pitch −2°, follows grip on shots | Load (8.42,−5.18,−11.98) |

Prismforge optics 1–4 fit (11,0,11), scale 1, with a rail pad at Z7.28 and contact foot at 8.10. The side mechanisms 5–8 fit (5,−4.7,2.55), scale 1, flank plane −4.01. Use narrow bridges, e.g. 2.7×2.06 and 3.64×1.87, nesting .25 cm into their respective mounting pads. Keep each optic center at Y0 Z11. The 0.22 cm clear radius there terminates at the front post tip. Badge geometry remains separately colored.

## Motion

Use k from zero to full rearward travel and back. All rotations are Unreal degrees about the specified frame-local pivot. For a rotation R at pivot Q, translation is Q − R(Q). Apply reload motion to the entire assembly once.

* Reed moves the action X −6.4k. Pull the pump and its supporting wrist X −8.8p. The animated scene holds the breech open long enough to clear the spent shell. For a slower pump, rise from .08 to .22 seconds and return by .38. Shell center Q=(11,0,2.5), translation Q − R(Q) plus (0,25e,11a−8a²) with a=max(0,(e−.24)/.76). Pitch 35a and yaw 115a². Keep the first 6 cm straight, then tumble. Hide at e=1 or when empty. Avoid displaying a second casing.
* Ox moves its action X −5.2k. Move belt Y −1.55 per cycle. Reset under the shroud after one evenly spaced link. Rotate the roller around (12,5,2.5) by 60° roll per shot, accumulating across sustained bursts. Its sixfold symmetry permits equivalent neutral pose after each shot.
* Kite moves its bolt X −3.2k. Pitch the foregrip around (20,0,−1.5) by +6k°. Carry the support pose with the same rotation. Once the support hand is away, fold through 55° with smoothstep(T,.20,.35), hold through .48 and unfold by .63. The magazine grip and returning hand stay independent of that fold.

The first-person reference scenes use horizontal FOV 94° at hip and 76° aimed, hip (38,16,−16) yaw −4°, aim (38,0,−11). They demonstrate sufficient headroom at rest. The proposed reload pose adds 11 Drop + 7 Dip to X and keeps Y unchanged. The tested angular and vertical offsets below all multiply Dip. Standard Rack adds −2 Rack X and +5 Rack roll. Entry and exit retain zero recoil.

| Family | Pitch | Yaw | Roll | Z | Minimum projected vertex radius at 50 cm |
|---|---:|---:|---:|---:|---:|
| Reed | −4° | −13° | +56° | 3.0 | 4.88 cm |
| Ox | −5° | −14° | +65° | 3.2 | 4.71 cm |
| Kite | −5° | −14° | +65° | 3.2 | 5.71 cm |

## Reproduction

Run from the directory containing Art and Content. The scripts expect the Fluxfall source tree with HighlineCheck, HighlineReview and HighlinePose under Art, glove, badge and Prism meshes under Content/Models. In staging they can also find the Starfall and Prismforge source sets. NumPy and Pillow support the projection and comparison tools. Blender 5.3.1 includes its own mathutils. Generate in a scratch copy before making manual edits to the Blender scene.

```powershell
python -B Art/Ironwork.py
python -B Art/IronQA.py
python -B Art/IronFit.py --render
python -B Art/IronCompare.py
python -B Art/IronSafe.py
python -B Art/IronReticle.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/IronCheck.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/IronStudio.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/IronStudio.py -- --verify --render --proof
```

IronParts and IronMarks provide the shared construction library and localized receiver engraving. Ironwork.blend contains six editable scenes, one tabletop view and one gloved reference for each family. Each covers 156 frames at 30 fps, including hip fire, aim, a second burst and reload. The root reverses Y solely to present Unreal's camera-space handedness in Blender. Exported models retain positive unit scales. The named Bench and Aim PNGs are studio Cycles renders. IronProfile, IronMotion and IronExchange show projected geometry. IronCompare and IronArc preserve earlier pose alternatives.

## Validation results

* Read back the material bytes, face order and vertices of each exported part. Reopened all six scenes and checked 4,368 moving part transforms. Source islands are connected by intersecting surfaces. The cross-swatch coplanar check passed.
* Verified the three previews equal assembled parts. Closed directed edges, positive volume, nonzero areas and no duplicate triangles within a part passed. Tested 360 exit rays per muzzle. The tests cover the muzzle opening, not the hidden receiver internals.
* All twelve pins made contact. A Blender BVH pass checked pins, modules, sleeves, hand and accessory clearance at 31 intervals per family. A first Ox bolt caught the side unit. Its operating tab is now shorter and farther forward. Rerunning the checks passed. The glove contact tests allow small overlaps for soft pads and nested grips. Support penetration exceeded .1 cm on less than 1% of the sampled support glove vertices, measured along the grip axis. Load sockets tracked throughout the .16–.70 magazine transfer interval.
* Projection tests sampled 101 normalized times per reload. All sampled triangles cleared a 4 cm reticle disk at 50 cm across the weapon, two hands, sleeves, 12 insignia and 8 modules. Independent camera shake, strafing, player damage, runtime bridges and engine visibility are outside the offline study. Unreal integration and in-game capture are separate.

