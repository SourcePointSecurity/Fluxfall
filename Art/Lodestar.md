# Lodestar Foundry

The editable Lodestar.blend contains one bench and one camera-space grip study per weapon. Switch scenes to see the mechanisms in motion. Every casting uses named vertex groups and the same swatches as its exported triangles. The independent parts use frame coordinates. Do not translate them to bounding-box centers. Keep the two free projectiles in projectile coordinates.

## Bindings

All distances are centimeters. +X follows flight, +Y is right and +Z up. Numeric rotations follow Unreal's Pitch, Yaw, Roll conventions in degrees. All weapons have the same right hand at (−6,4,−9), neutral, trigger (7,−0.55,3.2) relative to that hand with yaw −10 × pull, and crew pin (0,−3.15,0) relative to frame. The scope attachment uses (11,0,11), side coupler (5,−4.7,2.55), both at scale 1. Use the existing Prismforge bridges to join the physical bosses at Z 7.28 and Y −4.01. The sight line is (X,0,11).

| ID | Prefix, X at muzzle | Left wrist | Magazine grip | Lamp | Active triangles, sections |
|---|---|---|---|---|---:|
| 39 | sundog, 57 | vertical (16.58,−5.99,−7.07), pitch −2 | load (8.42,−5.18,−11.98) | #FF356E | 18,048 / 31 |
| 40 | chasm, 64 | cradle (32−6.4p,−8.51,−5.495) | load (8.42,−5.15,−8.43) | #73E5FF | 23,080 / 43 |
| 41 | bellvine, 63 | cradle (32,−8.415,−4.86) | load (8.42,−5.18,−11.98) | #44F7E1 | 18,392 / 43 |
| 42 | krait, 75 | cradle (32,−8.415,−4.86) | box (12,−14.38,−17.05) | #61C5FF | 27,376 / 37 |

All other angles start at zero. Magazine grip follows the magazine. All muzzle positions use Y=0 and Z=2.5, with individual Chasm exits at Y=±2.25. Use a single visible first-person assembly and the rigid _preview for inventories. The preview is baked in the ready pose and never overlaid on its parts. Use the existing finish shader for enamel, silver, steel, bronze #C38140 and shadow cutouts. Frame, action and kinetic pieces can contain the same family light, use exact lamp colors in the table. The two separate rounds have a red-channel 255 mask (#FF2951), tint by school when attaching. Keep the rigid inventory preview's Bellvine seed mask in mind when selecting lamps. No projectile object is needed for the other three previews.

## Presentation curves

Every assembly includes _frame, _action and _mag. Drive _action in X by [−4.6,−4.9,−4.4,−5.6] × kick in ID order. The mag and support transfer use Ironwork's detachable magazine path in Lodestar.py and LodestarFit.py. The demonstration uses normalized shot kick k, secondary travel p, and accumulated cycle count c. All pivots Q below mean a local transform (rotation R, translation Q − R(Q)). Keep the kinetic parts attached to the frame at the same hierarchy level as the action.

* **39** — sundog_rotor rolls +90° × c about (43,0,2.5), continuous with 45° repeating prism sectors. sundog_sleeve slides −3.6k X. Let the ring accelerate on the linking shot.
* **40** — chasm_cradle slides −6.4p X, with the left wrist tracking the same travel. chasm_vent_l and chasm_vent_r rotate in yaw ±30° × p, negative left and positive right, at (43,±4.6,2.5) with the same respective signs. Peak at roughly five frames after discharge, release after frame six through twelve at 30 fps. The separate chasm_shard is centered with X ±10 and max radius 3.38, 140 triangles. A vapor tracer can start near scale 0.36.
* **41** — bellvine_petal0, bellvine_petal1 and bellvine_petal2 are pre-rolled in frame coordinates. For each A in (60°,180°,300°) take P = FRotator(0,0,A).Quaternion(), Q = (44,0,2.5) + P.RotateVector((0,0,5)), R = P × FRotator(32p,0,0).Quaternion() × P.Inverse(). Open into discharge, hold to clear the seed, ease down after three frames. bellvine_seed at (50,0,2.5) scale 0.51 when loaded. It has 376 triangles, X −7 to +7.5 and radial extent 6.92. Hide on flight handoff to avoid duplication.
* **42** — krait_rotor rolls +120° × c about (56,0,2.5). krait_fin_l and krait_fin_r each translate (−4.5v,±1.9v,0), negative Y left and positive Y right. Use v=k for left and v=p for right, with the right piston peaking two frames after the left. Nearest moving edges clear the upper support thumb.

## Verification and reproduction

The full scene timeline has 156 frames at 30 fps. Frame 1 shows hip fire stance, 12 first discharge, 50 aimed, 52 aimed discharge, 89 through 147 detachable magazine exchange. Grip studies use the Gunner gloves and Lyra pin. The camera uses 94°/76° horizontal FOV for comparison. Bench and aim PNGs use CPU Cycles with transparent backgrounds. LodestarBoard.png pairs full profiles and enlarged sight crops. LodestarMotion.png shows hip, aim and reload. LodestarCrops.png shows moving parts at travel limits with matching-frame optics and couplers.

Run from the directory above Art. The scripts need the project's Highline Python tools, Lens and Prismforge assets. The proof board also needs Pillow.

~~~text
python -B Art/Lodestar.py
python -B Art/LodestarQA.py
python -B Art/LodestarStudy.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/LodestarCheck.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/LodestarStudio.py -- --render --proof
python -B Art/LodestarStudy.py --proof
~~~

Add --highline, --medic or --arcane to LodestarQA.py for the other glove sets. Pass -- --verify to LodestarStudio.py to reopen an existing master without regenerating it. The generator rebuilds exports, so keep any manual sculpt edits separately. No game data is written by these tools.

The geometry checks read back the triangle winding, reject degeneracy and duplicates, check connected solids, compare preview assemblies, project aperture surfaces, cast muzzle clearance probes and check hand contacts during recoil and magazine exchange. Blender tests use surface intersections with 12 badges and eight couplers across 31 positions per family. Readback tests compare authored vertices, materials and 7,488 moving transforms over eight scenes. Minimum static sight aperture is 0.22 cm to the front post. Finger pads can compress into grips slightly. Physical collision, camera recoil, actual skin rendering and on-screen effects remain Unreal integration checks.

