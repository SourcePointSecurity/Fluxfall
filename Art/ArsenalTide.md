# Ropewalk and Icehouse

The [armory preview](../Previews/Arsenal.html), [workshop](../Previews/Workshop.html) and [gunsmith](../Previews/Gunsmith.html) cover all 1,400 firearms. The two new houses add 34 models at the end of the collection. The old 1,120 inventory IDs and models 0–133 retain their save and accessory identities.

| Workshop | Model IDs | Weapon IDs | First drill |
| --- | --- | --- | --- |
| Ropewalk | 134–150 | 1120–1263 | Equip Gantline, move forward, then release the left stick. Shoot during the brake window. |
| Icehouse | 151–167 | 1264–1399 | Equip Albedo and sweep left, right, left. Take the shot after the second reversal. |

Each family has its own receiver, grip, moving parts, sights, trinket seat and handling profile. Its variants share a family action and retain independent level, XP, mastery, appearance, attachment, drawing, priority, and preset records. The first eight new families have nine variants each. All other new families have eight. Every gun uses the existing progression and level gates.

In all 34 new families, the final fifth of an unsuppressed magazine has a distinct hollow report. A full magazine keeps the usual report. This cue leaves ammo, recoil and damage unchanged.

See [Xbox weapon feedback](../WeaponFeedback.md) for the recoil, last round and impact cues shared by the entire collection.

## Timing an enhanced shot

Use the left stick or movement keys, LT or right mouse to aim, and RT or the primary mouse button to shoot. Watch the meter on the fitted gun. The charge duration changes between models.

| Action | How to earn it |
| --- | --- |
| Hitch | Build tension moving forward, then stop on the ground. |
| Tack | Move diagonally on the ground, maintaining both components until the meter fills. |
| Haul | Back up until the cue changes, then push forward before the charge fades. |
| Reef | Hold aim and strafe continuously. |
| Glide | Strafe in midair and shoot before landing. |
| Thaw | Hold aim until charged, lower the sights and fire from the hip. |
| Scull | Reverse the strafe twice within the charge window. |
| Crack | Stand still on the ground to brace, then break into motion. |

Weft weaves around the sight line through fourteen sample points. Facet connects nine points in alternating angular sections. The collision sweep follows each segment. Aim through openings wide enough for the entire arc. Existing shot patterns, hit effects and firearm skill choices also work on the new models.

## Production checks

Run the following commands from the project root with the project's existing tools. The Python checks below leave catalog and model files unchanged.

~~~powershell
python -B Art\ArsenalTideFit.py
python -B Art\ArsenalVoices.py --tide
Art\ArsenalProbe.cmd
Rounds\AtelierPlayback.cmd
node Art\arsenal_test.cjs
node Art\workshop_test.cjs
python -B Art\gunsmith.py --check-assets
~~~

The [Blender book](ArsenalTide.blend) contains 34 scenes with 824,168 source triangles. Reopen it in Blender 5.3 with the following command to compare its animated transforms with the game.

~~~powershell
blender --background --threads 1 Art\ArsenalTide.blend --python-exit-code 1 --python Art\ArsenalStudio.py -- --check --tide
~~~

The non-shipping Unreal trial accepts `-FluxTest -FluxTrial -FluxAtelier -AtelierStart=134 -AtelierTake=34 -RenderOffscreen -NoGamepad`. The firing pass checks a charged action and a reload per model. `-FluxShots -AtelierAllViews` captures additional views. The [melee companion](ArmatureTide.md) records the separate edge reel numbers.

## Equip and first shot

A stable highlight in the armory, turntable, gunsmith or quick slot starts a single speculative mesh read. In ordinary combat the next favorite or next owned receiver gets priority. A CPU worker reads the receiver, moving parts and fittings. The preview adds only the chosen prism rail and coupler and a single mount when either is fitted. The game thread separately requests the matching finish texture through Unreal's asynchronous asset manager. Switching profile or losing controller focus cancels the request. The house texture follows the current prediction. Shared iron sights use the same enamel across houses, so one extra async handle stays available while browsing compatible models. Swapping before the worker finishes takes any matching completed pieces and loads the remainder through the usual path. A preview cannot equip a receiver or write a save.

For a matched timing pair, launch the firing pass twice with `-FluxGearBudget -DisablePlugins=XInputDevice -UseFixedTimeStep -FPS=60 -FluxPace=60`. Use fresh isolated settings and logs for each take. Add `-ClassicGunDraw` only to the first take. Keep the same resolution, renderer, shader settings and adapter in both runs. The scripted highlight lasts 240 simulation milliseconds in both cases. To isolate geometry in a separate run, add `-ClassicGunDie -ClassicGunPrimer` to both halves. The stage record reports `dieReady` on the actual equip tick. For a faster presentation rate, repeat both takes at `-FluxPace=120`.

~~~powershell
python -B Rounds/ArsenalFeel.py --compare-guns Classic.log Prepared.log
~~~

* `GearStage` splits the refresh into receiver, moving rig and finishing steps. Read and mesh creation times overlap those steps. Adding all five timings together counts work twice.
* The primer-only comparison uses identical mesh and house previews, disabling enamel only in the control. Compare the first bind, the following tick, both readiness counts and the whole frame distribution. The slowest mesh section over 4 ms appears as GearHitch. A prefetch does not change the shot schedule.

~~~powershell
./Rounds/VerifyGearBudget.ps1 -PrimerOnly
./Rounds/VerifyGearBudget.ps1 -PrimerOnly -ReverseGuns
python -B Rounds/ArsenalFeel.py --compare-primer NoPrimer.log Shooting.log
~~~

The two local editor passes below each measured 34 first equips and 5,844 frame intervals per setting. The arrow runs from enamel off to enamel on regardless of launch order. Both settings prepared 315 mesh parts, with all 34 house textures ready and zero synchronous mesh reads.

| Launch order | First iron sight bind, ms | Bind p95, ms | Response p95, ms | Response median, ms |
| --- | ---: | ---: | ---: | ---: |
| Off first | 17.38 → 6.22 | 9.28 → 6.43 | 18.62 → 17.90 | 16.54 → 16.73 |
| On first | 17.86 → 5.79 | 11.96 → 6.33 | 21.06 → 17.78 | 16.66 → 16.50 |

The consistent gain is the first iron sight and the slower end of the bind distribution. The median response moved less than 0.2 ms each way. Neither pass recorded a frame over 33.3 ms. These are editor measurements on one machine with scripted input. They do not measure wireless controller or TV latency.

* `GearEquip` measures the full bind and then the additional time until the next gameplay tick. The latter includes fitting work and any frame limiter delay.
* `GearTrigger` separates the normal 380 ms draw, the test's stance setup, the first RT request through ammo consumption and the next-shot interval. The test clears the draw clock before exercising actions. Fire wall time is a simulation measurement and excludes hardware polling and display scanout.

Run `Flux.Arsenal.Atelier.Draw` in Unreal automation to compare worker geometry with synchronous geometry, verify every legal prism pair plus bare and invalid slots, check cancellation and test the next-weapon prediction over favorite sets and wraparound.

Existing gun film files keep their indices 000–133, followed by 134–167. Legacy melee files edge00–23 keep their names. In a combined recording run only, the earlier melee selections shift to 168–191 and the new ones occupy 192–197.
