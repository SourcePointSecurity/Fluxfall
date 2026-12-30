# Battalion | Seven field machines

## Deployment

Apply Battalion.patch to a compatible Afterimage baseline. It includes BattalionMotion.h, BattalionTrial.cpp, SightlineVisual.cpp, SightlineLod.cpp and two registration lines in Trial.cpp. Preserve newer independent changes. Add all 91 batt_*.tri files from Content/Models and all 18 Battalion*.png portraits from Content/Portraits. Existing legacy assets remain necessary. No changes to save data, existing game balance, enemy targeting or encounter timing.

The opt-out -LegacyBattalion selects previous assets for these seven IDs. -LegacyRigs still selects previous assets globally. Missing or empty part files mark an LOD unavailable before binding. Initial spawn tries successively cheaper kits then the original model. Failed retiering leaves the current rig intact. Results cache until restart. The preflight does not parse malformed nonempty files, so validate on the installation copy too.

## Visual grammar

All units face +X in centimeters, hips at local origin, body pivot 85 above floor before actor scale. Find paired parts via the existing Sightline slots. Slots 0–1 thighs, 2–3 shoulders, 4 trunk, 5 head, 6–7 shins, 8–9 boots, 10–11 held equipment. Positive scales and matching local coordinates avoid mirrored normals. The distant models bake lower limbs and helmet into the five major pieces. Pose each arm with the condensed forearm bend. Each left and right pair shares mesh sections and materials. The eye and its matching lamps share one role-dependent material on the head or condensed trunk. Wind, strike, damage, dash, guard and stun drive presentation only. Timing remains owned by gameplay.

| ID | Role and attack read | Near triangles / sections | Middle | Far |
|---|---|---:|---:|---:|
|7|Sentinel, forked orange helm and upward-winding piledrivers|8096 / 46|2496 / 16|732 / 11|
|9|Harvester, violet bill, hooked shoulders, converging scatter guns|7208 / 46|1920 / 16|756 / 11|
|10|Mender, mint cross, white wing fins and paired conductors|7464 / 48|2324 / 18|820 / 11|
|15|Bastion, blue crenellated visor and closing armored doors|7496 / 46|2228 / 16|788 / 11|
|16|Scorpion, acid-green tail silhouette and snapping claws|7564 / 47|2312 / 16|804 / 11|
|18|Sapper, orange paired mortar cradles and staggered recoil|8140 / 46|2436 / 16|844 / 11|
|19|Monk, ruby cowl, brass halo and inscribing palms|8224 / 46|2496 / 16|872 / 11|

The same 4 close and 11 total detailed actors share the Sightline ranking. At 18 enemies this gives at most 118 rig components, 56,472 triangles and 395 sections for these seven roles before any extra passes. Close head and hands cast shadows alongside the torso and principal limbs. Lower tiers cast only the trunk shadow.

## Rebuild and checks

- Run python -B Battalion.py to export. Run BattalionProbe.cmd from this folder with MSVC Build Tools 2022. The probe samples the runtime header without Unreal. It produces the compressed key stream BattalionSamples.z. Keep this stream when distributing the source, omit executable, OBJ, logs and uncompressed temporary TXT.
- Run Blender 5.3 background with --factory-startup -t 1 --python-exit-code 1 -P BattalionStudio.py to rebuild the editable scene. Run Blender against the resulting Battalion.blend with -P BattalionQA.py to reimport and compare all exported faces, winding, colors and 23,100 transforms. Frames 1, 22, 58, 107, 111, 124 and 132 show rest, advance, strafe, wind, strike, flinch and stagger. Enable hidden collections to see other tiers.
- Run background Blender separately with -P BattalionCheck.py -- --strict and -P BattalionVisibility.py -- --strict. All 91 part meshes passed checks for connectivity, coincident planes, valid winding and triangle uniqueness. BVH scans across 12 poses, 3 ranges, 5 headings to ±35°, 3 detail levels and 7 families found 0 eye obstructions and 0 opposing hand collisions across 3,780 sampled views. These finite tests do not assess every limb crossing or world obstacle.
- The MSVC /W4 /WX probe exercised 129,150 poses. Worst eye error 25.007 cm inside the 28 cm sample. Maximum joint separation 0.000027 cm. Minimum simulated Bastion guard box clearance 4.071 cm. 
- Run python -B BattalionRead.py with the project's Art/HighlineReview.py installed. BattalionRead.png compares previous models, neutral and three windup levels. BattalionDistance.png crops a 1920-wide 94° perspective from 166 cm at 7.9, 14.7 and 29 m. At 42 transition samples, silhouette intersection-over-union averaged 91.3% and 92.0% with minima 85.5% and 88.1%.
- Render icons with Blender Cycles -P BattalionPortraits.py -- 0 1 2 3 4 7 8 9 10 15 16 17 18 19 20 27 28 29. Requires project Art/Wildhunt.py, SightlineSamples.z and SlipstreamSamples.z plus existing meshes. FieldGuide.py uses Pillow to verify RGBA, 576² size, alpha border and create FieldGuide.png.

## Unreal validation to run separately

Use -FluxTrial -FluxBattalion -RenderOffscreen -FluxShots in a disposable development instance. Repeat with -LegacyBattalion. Expect 18 views, 42 explicit mesh swaps on the modern path and zero on legacy. Check the log for Battalion complete PASS, and compare Saved/Screenshots/Battalion{role}.png with BattalionOld{role}.png, then Middle, Long, Wind, Strike, Hurt, Stun, WindB, StrikeB, HurtB, StunB and Crowd. Automation name Flux.Battalion.Motion. The source patch applied cleanly in a dry run. Unreal was not started as part of art validation.
