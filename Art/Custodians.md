# Passages | Custodians

Ridgehook guards Bellweather Rise. A skeletal flying winch carries layered wing vanes on two taut cables. The spool on each wing is also its interrupt target. A low cable crosses the locked ground mark in about 0.41 seconds after release. Jump at release or step outside its path. The high dive needs lateral clearance. The two lanes touch at their seam, so dodge to either side beyond 334 cm or disable a spool to remove its lane. A heroic dive returns with low cables.

The Gnomon guards Ochre Falls. Its upper hands wield clock needles. The lower pair hold the interrupt targets. The hourglass flips on phase changes. A dial appears on the ground 445 cm from the locked mark towards the guardian. Stand inside the small cyan hub or jump the low hand. The tall eclipse sweep covers 228 degrees. Heroic reverses the hands after the eclipse. Each port removes the corresponding hand.

Raincut guards Neon Night Market. Two bright V slots sit at the wrists. The machine draws a single angled blade or cuts twice across the ground. Leave the single stripe or both crossed stripes. The second blade starts 0.64 seconds after the first (0.54 in Heroic). The heroic major attack casts a separate low echo across the original mark. Jump after the echo warning or move along the original aiming axis. Breaking one wrist leaves one blade and the heroic echo.

## What carries over

All three use the existing SummitDuel clock, three critical slots and stock body sample counts. Two thresholds at 68% and 33% interrupt current attacks. Direct fire on a gold port cuts its attack branch once. Break every lit port to expose the core for 2.85 seconds (2.45 Heroic). An uninterrupted major attack exposes it for 1.64 seconds (1.35 Heroic). Exposure multiplies all damage by 1.46. A direct critical hit on the bright core also gets the ordinary precision bonus. Phase shifts add no resistance. A strong build can finish a phase before its first attack.

The mark stops tracking the player after 24% of a warning. Movement remains unrestricted. Attacks share their sweep math with the world indicators and can deal at most one accepted hit per sequence. Existing dodge, cover, cooldown, and late-sector damage rules apply. No delayed collision actors survive a death or change of phase. The art creates no collision or navigation.

The location and zone are supplied by Passage travel. Position the guardian before calling SummitCombat::Start. Only a matching type (33, 34, 35) during F.Passage.Active() uses the custom path. In this activity F.HasBoss is true, F.Trek.Room is zero and scaled HP is already present at Start. The new curve replaces the growth component once. Independent challenge multipliers survive. Heroic multiplies health by 1.21. If a visual piece cannot be loaded, the old Summit render path remains available and the Passage combat clock stays active.

## Authoring

All geometry is original. Build in a scratch copy of the project with Python 3 and NumPy, Blender 5.3, MSVC 2022 x64 build tools and optional Pillow for contact sheets. Start at the project root. The generator rewrites the named 60 models and optionally the matching C++ table. The probe builds test programs in QA and produces the sampled animation used by Blender.

```powershell
python -B Art/CustodianForge.py --generate-header
.\Art\CustodianProbe.cmd
python -B Art/CustodianPlanes.py
python -B Art/CustodianCheck.py --stress
python -B Art/CustodianRead.py --distance
python -B Art/CustodianGallery.py --warnings
$bl = "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe"
& $bl -b -t 1 --factory-startup --python-exit-code 1 -P Art/CustodianContact.py -- --strict
& $bl -b -t 1 --factory-startup --python-exit-code 1 -P Art/CustodianSight.py -- --strict
& $bl -b -t 1 --factory-startup --python-exit-code 1 -P Art/CustodianStudio.py
& $bl -b -t 1 --factory-startup Art/Custodians.blend --python-exit-code 1 -P Art/CustodianReopen.py
& $bl -b -t 1 --factory-startup Art/Custodians.blend --python-exit-code 1 -P Art/CustodianCinema.py -- 0.290 1.290 2.290 0.331 1.331 2.331
python -B Art/CustodianGallery.py
```

The Blender scene contains separate editable mesh datablocks for the 60 pieces, vertex groups for individual ornaments and shared left/right instances where appropriate. All offsets are centimetres with +X forward and +Z up. Work through the matching piece functions in CustodianForge.py for reproducible geometry changes. The runtime reads the triangle exports directly. A manual edit to the saved scene only changes the study. The 360-frame Blender study samples the same native motion solver across three staged phrases, compressing transitions to fit 12 seconds. The actual combat timers remain in CustodianDuel.h. The emissive mask #FF355C marks a moving signal, #FFF0FF marks trim. Studio materials, lens effects and lighting are illustrative. Runtime rendering uses RailArt.

## Checks

- The 32 independently posed parts use 38 sections per guardian with the vertex material and six changing lamp instances. Face totals for Ridgehook, The Gnomon and Raincut are 21,930, 25,036 and 20,180 respectively. The fallback using simple color sections is more expensive. No geometry is rebuilt per animation tick.
- CustodianContact checks each sampled pose for disconnected solids in Blender. CustodianSight traces through the exported meshes from 4.85 to 64.99 m, at 166 cm eye height and horizontal angles through Â±27 degrees. The check compares closed hatch center coverage and open target signal samples. It does not simulate terrain, smoke or other enemies.
- CustodianProbe checks the authored transform chain and the 96-strip warning pool. CustodianRoute uses 345 cm/s aimed speed, a 0.19 second acceleration ramp, 0.18â€“0.36 second reaction delay and the ordinary 480 cm/s jump. Its 124,416 scripted paths and the independent 50,000 angular sweep cases assume level ground. CustodianAdapters compiles the actual gameplay and guide includes against small test doubles. It checks movement, cover, dodge, cut, stage transitions, sound range and failure branches over 360 simulated rooms.
- CustodianPace compares the old scaled HP and the new Passage curve. See CustodianPace.csv for medians, P10, P90, warning counts, interrupts and exposed time. The native test writes the CSV in QA. Each case uses 32 fixed shot sequences per guardian and 60 Hz shots, reloads and combat events. Tuning is checked through sector 1,000,000 for both difficulties. The optional automation test Flux.Passages.Custodians checks the integrated content paths and repeatable logic in a developer build.

## Pacing assumptions

Only sectors at an Expedition junction offer travel. Tests also include synthetic non-junction sectors to check the curve across boundaries. The progression model assumes one clean pass through the stock four-room cycle, 20 XP per kill and base room sizes. Mastery is proportional to kills eligible since the weapon unlocked. Profiles use a gunner, a current item level, no spells and no active buffs.

| Profile | Rifle | Share of eligible kills | Shot accuracy | Firing uptime |
|---|---|---:|---:|---:|
| Starter | Kestrel | 70% | 44% | 72% |
| Equipped | AK-47 | 43% | 48% | 76% |
| Advanced | Hailstorm, then Stratos, then Firestorm | 30% | 63% | 85% |

Starter assumes no modifiers. Equipped uses rarity 2 and 6% bonus. Advanced uses rarity 4 with 10% bonus and 12% power. Equipped and Advanced aim some direct hits at ports after reaction delays. Results measure uninterrupted target access and do not model death or retreats. Actual controllers, player choice, drops, hazard avoidance, headshot rate and equipment can move timings considerably.
