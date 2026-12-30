# Stormwall • Lighthouse Titan

A breakwater tug converted into a walking harbor defense unit. Salt enamel on the prow, bronze anti-fouling bands, a stamped hull number 5, warning stripes, winches and the pressure gallery reference the original machine. The central pilot is a single vertical slit under a sheltered eyebrow. Paired Fresnel optics have rotating interrupted annuli and opposing pointers. A pilot hit and a lantern hit can light up independently.

## Geometry

All local dimensions in cm, +X forward, +Y right, +Z up. Multiply the complete figure by the encounter scale once (2 campaign, 1.6 district). Use positive scales on both sides. R255 is reserved exclusively for #FF355C in the two signal meshes, hull and lens. Drive it with one material per target. All other colors are the authored physical palette. Use existing Titan movement and collision. Mesh components never need collision, and rotation or extension needs only relative component transforms.

| Basename | Pivot in neutral stance | Triangles | Colors |
|---|---|---:|---:|
| beacon_hull | body (0,0,85) | 4,960 | 8 |
| beacon_leg | floor (0,±22,85) | 1,172 | 7 |
| beacon_arm | floor (0,±69,129) | 1,616 | 7 |
| beacon_fist | arm (36,0,−47−extension) | 952 | 6 |
| beacon_lamp | floor (5,±68,183) | 1,580 | 7 |
| beacon_lens | lamp (38,0,0) | 1,480 | 8 |

Single hull plus two of every other mesh gives 11 components, 18,560 triangles and 78 material sections. No negative scales. The main hull is bounded by Y±48 before the side trunnions and lamp gantries. Gantries extend to ±75.2. Hull X bounds are −43.38 through +40.77. Pilot target at floor (25,0,168), nominal radius 19, signal glass to X34. Lantern housing radius 28.74. Each spinning plate radius 25.32 with glass ending at local X13.8. Lantern targets should follow the forward face around lens X10.

## Motion

Beacon.blend has 240 frames plus the repeated start at 30 fps. The action begins with a pitching walk and holds during paired warning. From cyan idle #78E9FF to amber lock #FFAB34 to hot ivory #FFFDBD the shoulders react independently. Port ram winds and strikes around frames 105 and 124, starboard at 145 and 162. Return to search mode at 193. These are demonstration beats. Use the gameplay clock for actual attacks. The reference scene stores raw mask color in the material's rgb property and animates its visible appearance separately.

Keep the leg feet near floor by calculating minimum rotated sole height. The included sample uses the exported sole vertices. Add no more than ±3 cm body bounce. Limbs accommodate ±4° local yaw during gait, legs ±17° pitch and rams −20° through +49° pitch. Keep ram extension 0–16 within the −10° through +10° strike window. Lanterns support ±26° yaw and ±9° pitch. Spin around the lens local X with opposite signs. The reference speed is 180°/s.

## Verification

Run the following in Art. Scripts use Blender 5.3.1, standard Python and HighlineReview.py for the small study sheets. Generate in a scratch copy to protect hand edits.

~~~text
python -B Beacon.py
python -B BeaconPose.py
python -B BeaconQA.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P BeaconCheck.py -- --strict
blender -b --factory-startup -t 1 --python-exit-code 1 -P BeaconRig.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P BeaconStudio.py -- --render
~~~

The exported triangles matched the authored vertex order, winding and swatches. Each rigid mesh passed connected-solid and cross-material coplanarity checks. Blender readback covered 2,651 mesh transforms with maximum error under 0.00004 cm. BVH checks covered 420 shoulder poses against 30 lantern directions and multiple rotor angles, 672 extended or retracted plungers and 210 leg configurations. No unwanted collisions in these pair tests. The 15,435 target rays use 7 different gait or attack poses, 5 bearings from −35° to +35°, distances 440, 800 and 1700 cm in campaign, camera Z166. Minimum target-disk hits on actual lit surfaces were 55% pilot and 32% lamp. This measures occlusion from the mesh itself. It does not simulate fog, scenery or weapon recoil. At the closest 35° oblique view with 94° horizontal field of view, centering the chest can crop the nearest lamp crest. For full-figure captures at 2× prefer 520 cm or more. BeaconRead.png and BeaconRange.png are offline studies. BeaconHero.png and BeaconWarn.png use CPU Cycles.

