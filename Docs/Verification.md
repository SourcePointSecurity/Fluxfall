# Fluxfall 1.3.0 · Far Shore verification

Windows x64 · January 01, 2027 UTC

[Get the game](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/Install-Fluxfall.bat) · [Read the changelog](Handbook/Fluxfall-1.3.0-Release-Notes.md) · [Review the test results](Checks.json)

## What was tested

- **479 checks passed** in the final Unreal Editor run. The audit matched 482 fresh logs and 407 named automation tests. The automation tests are included in the run.
- Archived 1.2.1 code wrote two synthetic checkpoints in each of the 30 original slots. The 1.3.0 reader tested each pair together and each side on its own, then rejected a slot mismatch and recovered from an interrupted write. The 30 newer checkpoints correctly signaled recovery when the older copy was missing. Class training, spell XP, pet bonds, armor, blades and all three complete firearm collections were checked. No player files were used.
- The live boss prompts passed 162 phase checks across 54 Wardens. These include 10 different counters and 9 late-dodge encounters.
- Checked 108 screenshots of live Warden calls. The lowest contrast between solid prompt text and sampled panel margins was 7.67 to 1. The check detected all 216 simulated missing callouts and truncated backgrounds.
- Verified 96 native images from the Armor Shop, Gunsmith and gear viewers at 1280×720, 1600×1200 and 1680×720. The tests located the operator, two rings, cape, chest piece, gun, melee weapon and throw lever in the rendered image. They detected all 156 simulated missing or clipped details.
- During a 300.0-second passive check, Unreal routed an XInput device to the local player in 8,998 of 8,998 observations. The sampler saw 0 losses and 0 recoveries. The largest sampling interval was 87.11 ms. This check ignores button input. It cannot establish stick feel or catch every brief interruption.
- The in-game viewer checked 5,160 actions and their effect markers. These include 989 recorded demonstrations and 4,171 live previews. A simulated controller disconnected during input. The game ignored held buttons on reconnect and restored focus.
- Across 1,360 sectors, the editor loaded all 450 districts in the player Atlas and all three Summit arenas. Two Summit battles occupied earlier visits to Prayer of Glass. The survey reached that district at sector 1,347.
- Platform sweeps found 3,697 routes with 11,537 treads across 1,248 surface layouts. Controller and keyboard runs completed 29 jumps including 1 deck landings. All nine rewards survived a memory save and reload.
- The minimap tracked a climb 54 m away across three views in both rotating and north-up modes. Seven contacts included one boss and two edge indicators. Both modes showed a blast and an advancing shockwave. Larger markers preserved each bearing, distance and alert position. Geometry checks covered 360 headings and 24 alert combinations. A private file reload preserved the orientation and the inverted aim setting.
- The range challenge completed three steps in 3.97 s, with a repeat hit and an out-of-order shot tested separately. The training profile remained unchanged.
- Combat checks covered 24,000 companion combinations, the Silver request through delivery, all four burst families, 320 armor close-ups and 756 enemy mechanism poses.
- The save test used 50 synthetic slots, 100 checkpoints and 14,350 property comparisons. A separate test wrote, loaded and repaired a checkpoint in three processes.
- The level 1,200 progression test reached 1400 guns after 61,957 ordinary kills. It used a fixed seed.
- All 17 offline guides and tools matched the Windows layout. The Armorer links to the gallery in Start Here. The First Sector guide uses the same 360 opening runs as this report.
- The operator handbook matches 480 level-one starts, with examples from all five modes for each of the 60 operators.
- Four map settings kept a 45 m med kit visible at 29% HP while preserving the climb objective. The test checked the kit after healing, removal, leaving range and turning off optional markers.
- Both melee rendering modes put a physical barrier behind the target. The delayed Auger strike hit once and stopped at the barrier.
- Blender 5.3.1 reopened **214 portable scene files** in isolation. The source ZIP matched all 740 audited files, including 526 image files. The audit checked 28,223,156 mapped corners across 6,695 UV layers and 13,338,829 animation keys with their handles. It sampled 79,625 curves at the start, midpoint and end for 238,875 evaluations.
- The visual audit checked **95 distinct 1920 × 1080 captures** against the native editor frames. Pixel checks covered 60 minimap views across five window sizes and 16 damage and recovery views across four sizes. The full set of captures is in the source archive. The Windows guide contains a selection.
- The release notes contain 8 new 1080p examples covering all five modes. Checked 1,698 decoded frames against the original Unreal captures at 96 × 54 grayscale. The highest frame mean absolute difference was 0.326 on a scale of 0 to 255. Playback uses a fixed 30 Hz clock. It does not measure live performance.
- The hit indicator test covered projectile travel, a quarter turn, a blocked shot, shield absorption, both Last Stand outcomes and a real defeat followed by automatic redeployment.
- The operator framing test found 120 model landmarks across 10 deployment views, including 4:3 and ultrawide. The test used Vega in both new modes.
- Outlands and Lifeline deployment briefings passed 60 text-row checks in 10 native views. The lowest sampled contrast was 9.192:1. A separate test compared the orders with 240 Lifeline plans and every district and three-task mask in Outlands.
- The Warden Gauntlet checked all 60 field and 12 Summit encounters. The test started each fight, opened its film, retried the same form and compared the protected profile after practice.
- The equipment studio cycled through **1,400 guns across 168 families** and **360 melee weapons**. The receiver charm trial checked all 168 families and included sight and firing views. Separate trials checked reloads, melee contact and wall collisions for the new families.
- The district sweep checked both 50-district maps, 390 planned waves and 3,090 entry positions. It inspected 50 Blender landmarks and all 18 Dockcraft ranks.
- The cover test moved between rails in both directions, checked the roll pose and handled an obstruction that appeared mid-roll. A separate crossing test checked wave warnings, cooling valves, canceled travel and both maps after a profile recovery.
- The Outlands route test completed five stops, four crossings, one ferry and a save recovery. The patrol trial tested a blocked call, a defeated leader and arriving reinforcements.
- Lifeline tested all 120 stages, 12 fronts, 18 regular enemy types and 20 guest types. The order tests exercised three allies, two support calls and a three-hit lance attack.
- The offscreen pad test simulated a disconnect with a paid radio order highlighted. It spent no charges, accepted a neutral controller, then opened and canceled another order. Losing a trigger during a shoulder tap or hold left cover, shoulder and perspective unchanged.
- Three shores tested shoreline contact and recovery on all 30 coastal layouts. Each test left four progressively lighter boot prints as the character walked out of the water.
- Boss checks covered quake timing, alternating Eclipse openings, cover, close-range attacks and the Regent’s advancing ranks.

**Test limits.** Gameplay checks ran in isolated Unreal Editor sessions. Controls were simulated. The Windows client remained closed. Package checks covered its files and hashes. Physical button response, rumble and a human playthrough of the Shipping build remain unverified. The unsigned Windows build replaces two local build paths with neutral paths and updates the PE checksum. Its executable code section is unchanged.

## Three baseline runs

| Mode | Clear time | Kills | End level | Boss combat |
|---|---:|---:|---:|---:|
| Campaign | 6:08 | 211 | 10 | 43.4 s |
| PvE Expedition | 6:17 | 211 | 10 | 52.6 s |
| Endless Swarm | 5:32 | 271 | 12 | 35.7 s |

## Outlands and Lifeline

Each operator started at level one in both new modes. The 120 starts used 120 different classes. Each Lifeline run completed the first rescue and evacuated. Each Outlands run lit the three lamps, defeated the guardian and crossed into the next district. Each test used a fresh private profile.

| Opening | Operators | Median elapsed | Kills | Defeats |
|---|---:|---:|---:|---:|
| Lifeline | 60 | 1:25 | 3,118 | 0 |
| Outlands | 60 | 1:20 | 1,238 | 0 |

Thirty Lifeline teams took the depot detour. Thirty went straight to the rescue. Together they brought home 330 cargo. The AI squadmates fired 5,249 times and recorded 0 revives.

In Outlands, 53 operators took cover and 40 fired from it. The logs show 65 rounds fired from cover and 58 kills while sheltered.

These are opening missions with scripted movement and aim. The times use the simulation clock. The table covers completed runs. The JSON includes 0 earlier launches separately.

## Longer coastal routes

**Outlands.** All 60 operators made the Aurora Post delivery. Across their successful runs, they collected 300 stamps, crossed 240 borders and took 60 ferries. The median time after title selection was 197.0 seconds. After the guardian they traveled 45.1 km in total. The pilot used scripted Xbox controls with assisted camera turns. 52 operators spent time in cover. There were 0 defeats during the completed runs, 0 earlier losses and 0 interrupted launches.

**Lifeline.** A test pilot and three AI allies attempted each stage independently on seed 757. The simulation estimated prior XP, weapon training and skills for each opening profile. These results describe two passes through the 120-stage circuit. They cannot predict a human win rate or the length of a continuous campaign.

| Circuit | Evacuations | Wipes | Timeouts | Falls | Wardens defeated | Median time | Banked freight | Lost load |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| First crossing | 120 / 120 | 0 | 0 | 0 | 120 | 314.1 s | 1166 | 0 |
| Veteran crossing | 119 / 120 | 1 | 0 | 0 | 120 | 344.4 s | 1223 | 7 |

The squad recorded 3210 revives, 19412 squadmate kills and 1371 rescues. The simulation recorded 0 profile writes. 0 earlier launches lacked a valid mission outcome.

Unsuccessful stages included in the totals — 192.

The comparison pilot started with fewer training points, lower mastery and less career XP. It used the same route, jobs and boss at five veteran stages. These extra runs are separate from the table above. When evacuation failed, the test checked for lost freight, unchanged stage, retained weapons, level, experience and starter weapon rank.

| Stage | District | Standard | Lower progression | Freight earned on lower progression |
|---:|---|---|---|---:|
| 121 | Brine Mill | lift in 356.4 s | wipe in 492.9 s | 0 |
| 125 | Arcglass | lift in 352.0 s | wipe in 445.5 s | 0 |
| 180 | Nectar Exchange | lift in 319.2 s | lift in 468.0 s | 13 |
| 239 | Parallax Exchange | lift in 300.4 s | lift in 422.4 s | 10 |
| 240 | Falling Hours | lift in 354.8 s | lift in 367.9 s | 13 |


### Outlands round trip

All 60 operators started in empty slots, lit the three lamps in Compass Dock and defended the district. Each pilot used the map to change from Slipstream to Breakwater or Arc Lamp, sailed to Cinder Sound, shot three reactors in Marrow Kilns and fought through the second dock defense. Returning to Lantern Coast preserved both districts and each chosen path’s XP. This test kept the profile in memory. The separate checkpoint tests reopen files.

The pilots met all 10 assault groups across 300 distinct wave slots and 120 guardian fights. Median time to return was 1:58. They recorded 0 defeats. Each run used ordinary combat damage and automated inputs at a fixed 30 frames per second.

## Render timing

These measurements come from Unreal Editor on one NVIDIA GeForce RTX 5090 Laptop GPU. The replay uses a fixed 30 Hz simulation, with rendering offscreen, no VSync and no sound. It measures real time between ticks. The Windows game may perform differently.

All runs use Detail lighting and TSR. Auto is a requested rendering budget. The scale column shows the lowest and highest internal resolution estimates. Each percentage applies to width and height. With Auto off, Unreal uses the default scale and the replay records no dynamic samples.

The middle and 95th percentile times exclude menus and the first 30 ticks after each state or sector change. For example, a 95th percentile of 12 ms means 95% of the sampled intervals took 12 ms or less. The last column includes transitions and menus.

| Output | Scale setting | Mode | Observed scale | Play ticks | Ticks with enemies | Median | 95th | Over 50 ms in play | Over 50 ms overall |
|---|---|---|---|---:|---:|---:|---:|---:|---:|
| 1280 × 720 | Auto 60 | Campaign | 100% | 11,209 | 6,939 | 4.74 ms | 8.06 ms | 3 | 9 |
| 1280 × 720 | Auto 60 | Expedition | 100% | 11,213 | 6,086 | 5.13 ms | 9.61 ms | 3 | 9 |
| 1280 × 720 | Auto 60 | Swarm | 100% | 9,973 | 4,002 | 5.38 ms | 9.25 ms | 2 | 10 |
| 1280 × 720 | Auto 60 | Outlands | 100% | 5,572 | 646 | 7.61 ms | 11.35 ms | 2 | 15 |
| 1280 × 720 | Auto 60 | Lifeline | 100% | 2,495 | 2,457 | 6.66 ms | 9.31 ms | 3 | 7 |
| 1600 × 900 | Auto 60 | Campaign | 100% | 11,259 | 6,379 | 6.23 ms | 9.84 ms | 6 | 13 |
| 1600 × 900 | Auto 60 | Expedition | 100% | 11,161 | 6,283 | 6.20 ms | 9.76 ms | 6 | 13 |
| 1600 × 900 | Auto 60 | Swarm | 100% | 19,603 | 7,576 | 6.19 ms | 9.65 ms | 7 | 15 |
| 1600 × 900 | Auto 60 | Outlands | 100% | 5,406 | 566 | 8.29 ms | 11.33 ms | 2 | 17 |
| 1600 × 900 | Auto 60 | Lifeline | 100% | 2,536 | 2,464 | 7.03 ms | 9.39 ms | 2 | 5 |
| 1920 × 1080 | Auto 60 | Campaign | 100% | 11,011 | 6,164 | 4.79 ms | 8.40 ms | 17 | 28 |
| 1920 × 1080 | Auto 60 | Expedition | 100% | 11,231 | 6,459 | 5.26 ms | 9.19 ms | 4 | 13 |
| 1920 × 1080 | Auto 60 | Swarm | 100% | 10,028 | 3,878 | 5.37 ms | 9.14 ms | 5 | 11 |
| 1920 × 1080 | Auto 60 | Outlands | 100% | 5,562 | 606 | 6.63 ms | 8.97 ms | 2 | 38 |
| 1920 × 1080 | Auto 60 | Lifeline | 100% | 2,674 | 2,579 | 4.83 ms | 7.23 ms | 1 | 5 |
| 2560 × 1440 | Auto 120 | Campaign | 72–100% | 11,631 | 6,890 | 6.82 ms | 10.47 ms | 4 | 10 |
| 2560 × 1440 | Auto 120 | Expedition | 80–100% | 11,155 | 5,798 | 6.88 ms | 10.41 ms | 4 | 11 |
| 2560 × 1440 | Auto 120 | Swarm | 73–100% | 9,941 | 3,814 | 7.39 ms | 11.71 ms | 5 | 12 |
| 2560 × 1440 | Auto 120 | Outlands | 70–100% | 5,574 | 643 | 8.67 ms | 12.07 ms | 3 | 23 |
| 2560 × 1440 | Auto 120 | Lifeline | 75–100% | 2,512 | 2,471 | 7.26 ms | 10.60 ms | 1 | 5 |
| 2560 × 1440 | Auto 60 | Campaign | 100% | 11,044 | 6,041 | 6.52 ms | 9.57 ms | 3 | 10 |
| 2560 × 1440 | Auto 60 | Expedition | 100% | 11,324 | 7,233 | 6.65 ms | 9.90 ms | 3 | 8 |
| 2560 × 1440 | Auto 60 | Swarm | 100% | 10,035 | 4,816 | 6.46 ms | 9.31 ms | 1 | 5 |
| 2560 × 1440 | Auto 60 | Outlands | 100% | 5,403 | 557 | 7.51 ms | 9.98 ms | 0 | 12 |
| 2560 × 1440 | Auto 60 | Lifeline | 100% | 2,525 | 2,484 | 6.78 ms | 9.87 ms | 0 | 3 |
| 2560 × 1440 | Auto 90 | Campaign | 92–100% | 11,026 | 6,111 | 6.91 ms | 10.49 ms | 2 | 9 |
| 2560 × 1440 | Auto 90 | Expedition | 100% | 11,259 | 6,444 | 7.03 ms | 10.78 ms | 4 | 11 |
| 2560 × 1440 | Auto 90 | Swarm | 100% | 9,915 | 4,038 | 7.14 ms | 10.77 ms | 5 | 12 |
| 2560 × 1440 | Auto 90 | Outlands | 85–100% | 5,568 | 616 | 8.88 ms | 12.21 ms | 2 | 14 |
| 2560 × 1440 | Auto 90 | Lifeline | 100% | 2,678 | 2,637 | 7.40 ms | 10.18 ms | 1 | 4 |
| 2560 × 1440 | Auto off | Campaign | No dynamic samples | 11,232 | 7,585 | 5.14 ms | 8.46 ms | 3 | 8 |
| 2560 × 1440 | Auto off | Expedition | No dynamic samples | 11,395 | 7,472 | 6.48 ms | 11.15 ms | 9 | 16 |
| 2560 × 1440 | Auto off | Swarm | No dynamic samples | 10,059 | 4,189 | 6.21 ms | 11.12 ms | 5 | 12 |
| 2560 × 1440 | Auto off | Outlands | No dynamic samples | 5,567 | 620 | 9.03 ms | 13.23 ms | 2 | 28 |
| 2560 × 1440 | Auto off | Lifeline | No dynamic samples | 2,473 | 2,421 | 6.95 ms | 11.69 ms | 0 | 5 |
| 3840 × 2160 | Auto 120 | Campaign | 60–74% | 11,235 | 6,721 | 8.03 ms | 11.52 ms | 3 | 9 |
| 3840 × 2160 | Auto 120 | Expedition | 60–73% | 11,236 | 5,800 | 8.05 ms | 11.50 ms | 6 | 11 |
| 3840 × 2160 | Auto 120 | Swarm | 60–70% | 9,907 | 4,167 | 8.05 ms | 11.49 ms | 1 | 5 |
| 3840 × 2160 | Auto 120 | Outlands | 60–77% | 5,571 | 649 | 8.58 ms | 11.30 ms | 1 | 14 |
| 3840 × 2160 | Auto 120 | Lifeline | 60–73% | 2,634 | 2,593 | 8.25 ms | 11.41 ms | 1 | 3 |
| 3840 × 2160 | Auto 60 | Campaign | 67–100% | 11,120 | 5,828 | 13.82 ms | 17.43 ms | 7 | 13 |
| 3840 × 2160 | Auto 60 | Expedition | 73–100% | 11,348 | 8,294 | 14.25 ms | 17.56 ms | 7 | 14 |
| 3840 × 2160 | Auto 60 | Swarm | 67–100% | 10,139 | 4,651 | 13.74 ms | 16.86 ms | 6 | 12 |
| 3840 × 2160 | Auto 60 | Outlands | 67–100% | 5,478 | 570 | 12.85 ms | 16.18 ms | 1 | 17 |
| 3840 × 2160 | Auto 60 | Lifeline | 67–100% | 2,539 | 2,498 | 13.50 ms | 17.27 ms | 2 | 6 |

The five-stop Outlands route includes long walks between fights. The Lifeline replay runs through the first extraction. The other three runs cover the opening sector, including the boss. Combat, travel and loading make different demands on the renderer. These samples cannot predict a sustained frame rate on your machine.

## Class playthroughs

### Opening repeats

Each row uses the same operator, class, opening skill, mode and seed as the guide. Times cover the successful attempt. A run can end after three defeats. Repeated launches are listed separately and do not change the guide’s time.

| Class and path | District | Seed | Run | Result | Defeats |
|---|---|---:|---|---:|---:|
| Keelrunner · 2 | Aureate Cut | 33604 | Guide | 378.46 s | 0 |
| Keelrunner · 2 | Aureate Cut | 33604 | Repeat 1 | 388.69 s | 0 |
| Keelrunner · 2 | Aureate Cut | 33604 | Repeat 2 | 378.53 s | 0 |

Results describe the scripted pilot. Outcomes can vary across runs.

Three passes covered **360 different class and path combinations** on 360 seeds across 18 starting districts. Each class cleared Campaign, PvE Expedition and Endless Swarm with three different operators. The 360 runs encountered 15 boss types.

Median successful attempt **6:13**. Median time in active boss combat **48.0 seconds**. 351 of the reported clears used no retries in that run. All runs earned class XP. Together they recorded 6,103 signature casts and 8,315 trained path casts.

The first pass used number keys for the signature and trained path. The other 240 runs used simulated controller chords. All runs used menu inputs to train and deploy. A script aimed the camera. Times use the simulation clock.

| Mode | Runs | Median clear | Fastest clear | Longest clear | Median boss combat |
|---|---:|---:|---:|---:|---:|
| Campaign | 120 | 6:20 | 6:03 | 6:40 | 52.8 s |
| PvE Expedition | 120 | 6:15 | 6:03 | 6:39 | 48.6 s |
| Endless Swarm | 120 | 5:41 | 5:24 | 6:00 | 42.5 s |

### Clear times by action button

Hold Y and tap the listed button with aim released. The number keys trigger the same powers. Each cell shows the successful attempt and mode. C is Campaign, E is Expedition and S is Swarm.

| Class | Y + LB / 4 | Y + X / 5 | Y + RB / 6 |
|---|---:|---:|---:|
| Gunner | C 6:21 | E 6:11 | S 5:36 |
| Medic | C 6:13 | E 6:21 | S 5:36 |
| Arcanist | C 6:40 | E 6:26 | S 5:36 |
| Paladin | E 6:14 | S 6:00 | C 6:16 |
| Sorcerer | E 6:23 | S 5:37 | C 6:39 |
| Fighter | E 6:15 | S 5:47 | C 6:07 |
| Rogue | S 5:47 | C 6:32 | E 6:26 |
| Berserker | S 5:44 | C 6:24 | E 6:17 |
| Warlock | S 5:32 | C 6:14 | E 6:13 |
| Necromancer | C 6:28 | E 6:16 | S 5:42 |
| Ranger | C 6:03 | E 6:06 | S 5:24 |
| Engineer | C 6:09 | E 6:10 | S 5:37 |
| Gunslinger | E 6:20 | S 5:38 | C 6:15 |
| Druid | E 6:14 | S 5:47 | C 6:22 |
| Monk | E 6:22 | S 5:40 | C 6:23 |
| Bard | S 5:43 | C 6:37 | E 6:21 |
| Chronomancer | S 5:44 | C 6:21 | E 6:20 |
| Beastmaster | S 5:38 | C 6:15 | E 6:06 |
| Duelist | C 6:21 | E 6:21 | S 5:34 |
| Stormcaller | C 6:16 | E 6:31 | S 5:42 |
| Pyromancer | C 6:12 | E 6:23 | S 5:37 |
| Cryomancer | E 6:14 | S 5:47 | C 6:21 |
| Demolitionist | E 6:15 | S 5:36 | C 6:09 |
| Corsair | E 6:34 | S 5:33 | C 6:34 |
| Hydromancer | S 5:46 | C 6:32 | E 6:12 |
| Volcanist | S 5:38 | C 6:24 | E 6:12 |
| Galvanist | S 5:42 | C 6:32 | E 6:12 |
| Saltwright | C 6:33 | E 6:13 | S 5:47 |
| Firebrand | C 6:14 | E 6:18 | S 5:38 |
| Thunderer | C 6:34 | E 6:15 | S 5:43 |
| Rainsinger | E 6:04 | S 5:41 | C 6:15 |
| Furnacer | E 6:09 | S 5:34 | C 6:22 |
| Arclighter | E 6:36 | S 5:32 | C 6:09 |
| Harpooner | S 5:53 | C 6:12 | E 6:26 |
| Kilnkeeper | S 5:47 | C 6:22 | E 6:10 |
| Skybreaker | S 5:38 | C 6:21 | E 6:04 |
| Mistwalker | C 6:28 | E 6:15 | S 5:46 |
| Glassblower | C 6:23 | E 6:12 | S 5:39 |
| Aurorist | C 6:14 | E 6:13 | S 5:58 |
| Undertaker | E 6:18 | S 5:38 | C 6:15 |
| Coalrunner | E 6:15 | S 5:38 | C 6:29 |
| Conduit | E 6:15 | S 5:47 | C 6:13 |
| Tidekeeper | S 5:41 | C 6:11 | E 6:36 |
| Ashspeaker | S 5:56 | C 6:08 | E 6:11 |
| Railweaver | S 5:40 | C 6:33 | E 6:03 |
| Rimeguard | C 6:20 | E 6:15 | S 5:41 |
| Greensinger | C 6:20 | E 6:32 | S 5:41 |
| Astronomer | C 6:20 | E 6:23 | S 5:39 |
| Sharpshooter | E 6:07 | S 5:34 | C 6:08 |
| Gunsmith | E 6:13 | S 5:28 | C 6:13 |
| Musketeer | E 6:18 | S 5:25 | C 6:37 |
| Outrider | S 5:50 | C 6:20 | E 6:18 |
| Bombardier | S 5:44 | C 6:23 | E 6:21 |
| Scattergunner | S 5:25 | C 6:19 | E 6:12 |
| Railgunner | C 6:20 | E 6:20 | S 5:42 |
| Bowyer | C 6:22 | E 6:13 | S 5:42 |
| Saboteur | C 6:18 | E 6:13 | S 5:50 |
| Dragoon | E 6:16 | S 5:56 | C 6:19 |
| Swordmaster | E 6:13 | S 5:56 | C 6:15 |
| Reaver | E 6:21 | S 5:47 | C 6:14 |
| Shieldbearer | S 5:52 | C 6:39 | E 6:21 |
| Pitfighter | S 5:36 | C 6:18 | E 6:05 |
| Executioner | S 5:28 | C 6:07 | E 6:10 |
| Whipmaster | C 6:27 | E 6:10 | S 5:38 |
| Pikewarden | C 6:24 | E 6:36 | S 5:46 |
| Hammerhand | C 6:21 | E 6:19 | S 5:31 |
| Bladesinger | E 6:10 | S 5:33 | C 6:20 |
| Nightblade | E 6:06 | S 5:33 | C 6:11 |
| Tactician | E 6:12 | S 5:39 | C 6:36 |
| Valkyrie | S 5:50 | C 6:19 | E 6:15 |
| Harrier | S 5:47 | C 6:27 | E 6:21 |
| Warden | S 5:34 | C 6:15 | E 6:24 |
| Falconer | C 6:21 | E 6:08 | S 5:52 |
| Kennelmaster | C 6:21 | E 6:18 | S 5:29 |
| Reefcaller | C 6:17 | E 6:06 | S 5:45 |
| Nestwarden | E 6:20 | S 5:48 | C 6:25 |
| Swarmwright | E 6:09 | S 5:42 | C 6:09 |
| Beastbinder | E 6:39 | S 5:50 | C 6:16 |
| Sailmaker | S 5:41 | C 6:11 | E 6:23 |
| Stormwing | S 5:38 | C 6:21 | E 6:09 |
| Firetail | S 5:35 | C 6:17 | E 6:17 |
| Veilkeeper | C 6:14 | E 6:21 | S 5:31 |
| Sunweaver | C 6:29 | E 6:17 | S 5:36 |
| Tailwind | C 6:18 | E 6:21 | S 5:42 |
| Apothecary | E 6:30 | S 5:46 | C 6:19 |
| Chaplain | E 6:18 | S 5:41 | C 6:26 |
| Alchemist | E 6:13 | S 5:37 | C 6:12 |
| Oracle | S 5:37 | C 6:20 | E 6:23 |
| Runesmith | S 5:40 | C 6:15 | E 6:13 |
| Dreamcaller | S 5:42 | C 6:21 | E 6:15 |
| Cartographer | C 6:13 | E 6:13 | S 5:48 |
| Machinist | C 6:12 | E 6:13 | S 5:36 |
| Bombsmith | C 6:38 | E 6:10 | S 5:41 |
| Automaton | E 6:30 | S 5:47 | C 6:05 |
| Clockmaker | E 6:13 | S 5:54 | C 6:38 |
| Shipwright | E 6:14 | S 5:39 | C 6:16 |
| Helmsman | S 5:35 | C 6:36 | E 6:10 |
| Diver | S 5:42 | C 6:21 | E 6:15 |
| Kitewing | S 5:44 | C 6:12 | E 6:33 |
| Netter | C 6:27 | E 6:14 | S 5:35 |
| Reefsmith | C 6:20 | E 6:22 | S 5:43 |
| Ferryhand | C 6:25 | E 6:13 | S 5:43 |
| Lanternist | E 6:16 | S 5:39 | C 6:14 |
| Swashbuckler | E 6:11 | S 5:37 | C 6:21 |
| Gullkeeper | E 6:17 | S 5:32 | C 6:17 |
| Lockmaster | S 5:38 | C 6:24 | E 6:03 |
| Keelrunner | S 5:40 | C 6:18 | E 6:11 |
| Geyser | S 5:45 | C 6:12 | E 6:07 |
| Pearler | C 6:17 | E 6:13 | S 5:28 |
| Bellkeeper | C 6:16 | E 6:09 | S 5:43 |
| Cannoneer | C 6:23 | E 6:08 | S 5:36 |
| Lookout | E 6:25 | S 5:36 | C 6:09 |
| Eelcaller | E 6:15 | S 5:49 | C 6:36 |
| Darkwater | E 6:17 | S 5:42 | C 6:17 |
| Lenswright | S 5:39 | C 6:17 | E 6:13 |
| Icepilot | S 5:40 | C 6:21 | E 6:14 |
| Dockhand | S 5:40 | C 6:10 | E 6:10 |
| Surgeon | C 6:21 | E 6:21 | S 5:45 |
| Moonwatch | C 6:37 | E 6:17 | S 5:52 |
| Stormpilot | C 6:24 | E 6:10 | S 5:44 |

## Downloads

Extract the entire Windows ZIP to a fresh directory. Keep the Flux and Engine folders beside Flux.exe. The source ZIP contains the full Unreal project, including portable texture imports and Blender scenes. Keep the matching SHA-256 files for integrity checks.

- [Fluxfall-1.3.0-Windows-x64.zip](https://github.com/SourcePointSecurity/Fluxfall/releases/tag/v1.3.0) · 9.46 GiB · [SHA-256](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/SHA256SUMS.txt)
- [Fluxfall-1.3.0-Source.zip](https://github.com/SourcePointSecurity/Fluxfall/releases/tag/v1.3.0) · 14.37 GiB · [SHA-256](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/SHA256SUMS.txt)

The JSON report includes archive hashes and the hashes of the executable, game package, handbook and release notes.
