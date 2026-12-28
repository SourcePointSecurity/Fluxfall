# Brambleheart · Rootwake 32

A walking seed vault carries six thorned jaws. Each guard has one bright nectar sac on its outer face. Opening the ring turns the warm red shell inside out, framing a rose iris with pale, fluted fangs. Those broad value changes carry at arena distance. Up close, hooked bark, vein piping, tapered flutes and a separate stripe on each talon and sickle are actual geometry. No texture dependency. Ring ornaments, pupil reflection, side ridges and hose bundles stay in their parent meshes.

## Runtime contract

Centimeters. Face +X, right +Y, up +Z. Coordinates below relative to floor center, before adding heave or whole-body yaw. Reuse rigid meshes at unit scale with positive determinants. Each file is named rootwake_SUFFIX.tri. One row per triangle with integer sRGB followed by three XYZ points in Unreal winding. R=255 is reserved for lamp sections. Use independent dynamic material instances for the six nectar sacs, eye and two sickles. Other colors are physical.

| Suffix | Instances | Triangles each | Sections each | Pivot or attachment |
|---|---:|---:|---:|---|
| hull | 1 | 7,664 | 6 | (0,0,245) |
| ring | 1 | 2,352 | 5 | (100,0,315), roll ±7° |
| eye | 1 | 2,004 | 5 | (137,0,315), radius 55, lamp #FF6C92 |
| petal | 6 | 1,272 | 6 | (0,0,92) rotated about the carrier, lamp #FFB44A |
| arm | 2 | 608 | 5 | (18,±109,178) |
| whip | 2 | 766 | 4 | At arm local (122,0,0), tip (119,0,0), lamp #FF9273 |
| leg | 4 | 442 | 3 | (±69,±69,120) |
| foot | 4 | 432 | 3 | At leg local (84,0,−35), sole (20,0,−85) |

Total 21 pieces, 25,896 triangles, 94 material sections. The extra side ribs and articulated jaw undersides put this about 13% above the initial 23,000 triangle estimate. Load shared geometry once. Move transforms and lamp values only. The back plume reaches roughly Z495, before heave. The neutral stance puts the knees at radius 182 and sole centers at 202. Allow the toe tips out to approximately 233.

For each jaw use Plane = FRotator(0,0,Roll+30+60*i).Quaternion(). Hinge at ring origin plus Plane.RotateVector({0,0,92}). Set orientation Plane * FRotator(Pitch,0,0).Quaternion(), Pitch 0° shut to 62° fully open. Counter target and flare at jaw local (88,0,−26), radius 22. The higher carrier clears the knees when both lower petals extend, even with the gait at full lift. Track the eye ±12°, with inward recoil of at most 9 cm for exposed flinches. Its forward pupil is 57 cm from the eye origin.

Upper and lower sickle rotations are both body-relative. Mirror the yaw sign for opposite sides. Neutral upper (Pitch 2°, Yaw 66°), lower (−20°,28°). Wind up to (34°,64°) and (9°,44°), hold, lash to (−22°,49°) and (−53°,24°). The neutral left and right claws splay outward. They come forward sharply during the low stroke. Legs use yaw ±45° or ±135° and stride ±6°. Aim the upper leg with atan2(35,84) − asin((35 + heave − lift)/91) in radians. Keep the foot level and match its yaw to the leg. Use lift 0–15, heave ±8.

## Editable choreography

Rootwake.blend opens on frame 81. Scrub 1–240 at 30 fps. The hull parents the rotating structures, hips and shoulders. Hinges, shanks and sickles animate in the local frame of their actual parent. Vertex groups identify ornaments for editing. The hidden sixth collection contains the slot 15 trophy. The game drives poses procedurally, so Blender timings are a performance reference.

| Frames | Gesture |
|---|---|
| 1–28 | Erupt and spring just above rest |
| 29–68 | Alternate planted diagonal feet, close to present pods |
| 69–98 | Open, lift both sickles, pause, rake with a four-frame stagger |
| 99–144 | Recover, curl and take another step |
| 145–181 | Expose the iris, recoil twice, swing down |
| 182–240 | Ease out of the strike, wilt, sink |

RootHero.png is a Cycles studio render. RootStudy.png is a CPU pose sheet. RootRelic.png compares the transparent icon at 280, 156 and 50 pixels. These studies use studio lighting, independent of game shading.

## Rebuild and check

Run from the directory containing Art and Content with Blender 5.3.1 on PATH. The generator writes the .blend and eight .tri files. Rebuild in a scratch copy to retain manual edits. The portable previews use Python, Pillow and NumPy.

```powershell
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/RootStudio.py -- --render
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/RootStudio.py -- --verify
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/RootCheck.py -- --motion
python -B Art/RootStudy.py
python -B Art/RootRelic.py
```

- Reopened the scene. All eight exported meshes matched the Blender triangles, winding and material bytes within 0.0001 cm. Maximum matrix element error 0.000077 over 240 frames.
- Each source mesh has one connected group of intersecting solids. No cross-color coplanar overlap above 0.03 cm² in the plane check.
- Blender BVH tests sampled 94 limit and mixed poses including alternating individual jaws, plus all 240 animation frames. No gaps at joints or detected forbidden intersections. Adjacent sockets are designed to overlap and are excluded from the forbidden-pair test. Checks cover samples, not continuous collision.
- Rays from Z162, radius 750, 1400 and 2300, at 0° and ±20° heading and 0° and ±7° carrier roll reached all 189 intended closed-pod and open-iris centers. 377 of 378 flanking samples also reached the target. These are bare-geometry checks, independent of arena cover or Unreal hit detection.
- Relic15.png is 512² RGBA, full-range alpha and fully clear at all four edges.

