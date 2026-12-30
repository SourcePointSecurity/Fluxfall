# Fluxfall 1.2.1 · Highwater verification

Windows x64 · December 30, 2026 UTC

[Get the game](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.2.1/Install-Fluxfall.bat) · [Read the changelog](Handbook/Fluxfall-1.2.1-Release-Notes.md) · [Review the test results](Checks.json)

## What was tested

- **438 checks passed** in the final Unreal Editor run. The audit matched 441 fresh logs and 378 named automation tests. The automation tests are included in the run.
- The in-game viewer checked 4,128 actions and their effect markers. These include 989 recorded demonstrations and 3,139 live previews. The controller test disconnected during input, ignored held buttons on reconnect and restored focus.
- Platform sweeps found 3,504 routes with 10,966 treads across 1,176 surface layouts. Controller and keyboard runs completed 31 jumps including 2 deck landings. All nine rewards survived a memory save and reload.
- The minimap tracked a climb 39 m away across three views in both rotating and north-up modes. Seven contacts included one boss and two edge indicators. Both modes showed a blast and an advancing shockwave. Larger markers preserved each bearing, distance and alert position. Geometry checks covered 360 headings and 24 alert combinations. A private file reload preserved the orientation and the inverted aim setting.
- The range challenge completed three steps in 3.97 s, with a repeat hit and an out-of-order shot tested separately. The training profile remained unchanged.
- Combat checks covered 9,600 companion combinations, the Silver request through delivery, all four burst families, 256 armor close-ups and 756 enemy mechanism poses.
- The save test used 30 synthetic slots, 60 checkpoints and 7,950 property comparisons. A separate test wrote, loaded and repaired a checkpoint in three processes.
- The level 1,200 progression test reached 1120 guns after 61,951 ordinary kills. It used a fixed seed.
- The three new handbook tools match the copies in the source project. The First Sector guide uses the same 288 opening runs as this report.
- Four map settings kept a 45 m med kit visible at 29% HP while preserving the climb objective. The test checked the kit after healing, removal, leaving range and turning off optional markers.
- Both melee rendering modes put a physical barrier behind the target. The delayed Auger strike hit once and stopped at the barrier.
- The visual audit checked **132 distinct 1920 × 1080 captures** against the native editor frames. Pixel checks covered 60 minimap views across five window sizes and 16 damage and recovery views across four sizes. The full set of captures is in the source archive. The Windows guide contains a selection.
- The hit indicator test covered projectile travel, a quarter turn, a blocked shot, shield absorption, both Last Stand outcomes and a real defeat followed by automatic redeployment.
- The Warden Gauntlet checked all 45 field and 9 Summit encounters. The test started each fight, opened its film, retried the same form and compared the protected profile after practice.
- The equipment studio cycled through 1,120 guns across 134 families and 288 melee weapons. Separate trials checked firing, reloads, melee contact and wall collisions for the new families.
- Boss checks covered quake timing, alternating Eclipse openings, cover, close-range attacks and the Regent’s advancing ranks.

**Test limits.** Gameplay checks ran in isolated Unreal Editor sessions. Controls were simulated. The Windows client remained closed. Package checks covered its files and hashes. A physical controller session and a human playthrough of the Shipping build remain unverified. The unsigned Windows build replaces two local build paths with neutral paths and updates the PE checksum. Its executable code section is unchanged.

## Three baseline runs

| Mode | Clear time | Kills | End level | Boss combat |
|---|---:|---:|---:|---:|
| Campaign | 6:02 | 421 | 16 | 36.7 s |
| PvE Expedition | 6:10 | 211 | 10 | 45.9 s |
| Endless Swarm | 6:42 | 217 | 10 | 37.3 s |

## Class playthroughs

### The Crescent rematch

The first sweep cleared 287 of 288 combinations. The Swarmwright pilot lost all three attempts against Forgeheart in PvE Expedition. The class table counts the same-seed replay. It does not include those three defeats. The release build and test settings stayed the same.

| Run on seed 44618 | Outcome | Earlier defeats in that run |
|---|---:|---:|
| Original | No clear | 3 |
| Replay used in the guide | 373.53 s | 0 |
| Independent repeat 1 | 381.19 s | 0 |
| Independent repeat 2 | 356.31 s | 2 |
| Independent repeat 3 | 369.36 s | 0 |
| Independent repeat 4 | 372.33 s | 0 |
| Independent repeat 5 | 367.64 s | 1 |
| Independent repeat 6 | 369.69 s | 0 |
| Independent repeat 7 | 357.41 s | 2 |
| Independent repeat 8 | 373.39 s | 0 |

Each repeat started with a new disposable profile. The map stayed the same. Combat outcomes varied. These runs test a scripted pilot, so the results cannot predict a player’s success rate.

Three passes covered **288 different class and path combinations** on 288 seeds across 18 starting districts. Each class cleared Campaign, PvE Expedition and Endless Swarm with three different operators. The 288 runs encountered 15 boss types.

Median successful attempt **6:22**. Median time in active boss combat **48.5 seconds**. 271 of the reported clears used no retries in that run. All runs earned class XP. Together they recorded 5,241 signature casts and 7,090 trained path casts.

The first pass used number keys for the signature and trained path. The other 192 runs used simulated controller chords. All runs used menu inputs to train and deploy. A script aimed the camera. Times use the simulation clock.

| Mode | Runs | Median clear | Fastest clear | Longest clear | Median boss combat |
|---|---:|---:|---:|---:|---:|
| Campaign | 96 | 6:19 | 6:01 | 6:48 | 53.5 s |
| PvE Expedition | 96 | 6:16 | 5:59 | 6:42 | 48.6 s |
| Endless Swarm | 96 | 6:50 | 6:31 | 7:08 | 44.3 s |

### Clear times by action button

Hold Y and tap the listed button with aim released. The number keys trigger the same powers. Each cell shows the successful attempt and mode. C is Campaign, E is Expedition and S is Swarm.

| Class | Y + LB / 4 | Y + X / 5 | Y + RB / 6 |
|---|---:|---:|---:|
| Gunner | C 6:17 | E 6:11 | S 6:49 |
| Medic | C 6:15 | E 6:16 | S 6:54 |
| Arcanist | C 6:31 | E 6:20 | S 6:48 |
| Paladin | E 6:14 | S 7:08 | C 6:17 |
| Sorcerer | E 6:20 | S 6:44 | C 6:38 |
| Fighter | E 6:02 | S 6:54 | C 6:08 |
| Rogue | S 6:52 | C 6:24 | E 6:18 |
| Berserker | S 6:53 | C 6:19 | E 6:18 |
| Warlock | S 6:42 | C 6:13 | E 6:19 |
| Necromancer | C 6:23 | E 6:18 | S 6:48 |
| Ranger | C 6:13 | E 6:19 | S 6:31 |
| Engineer | C 6:08 | E 6:13 | S 6:43 |
| Gunslinger | E 6:14 | S 6:49 | C 6:18 |
| Druid | E 6:15 | S 7:00 | C 6:20 |
| Monk | E 6:17 | S 6:52 | C 6:25 |
| Bard | S 6:53 | C 6:40 | E 6:18 |
| Chronomancer | S 6:50 | C 6:26 | E 6:16 |
| Beastmaster | S 6:48 | C 6:19 | E 6:09 |
| Duelist | C 6:15 | E 6:21 | S 6:47 |
| Stormcaller | C 6:21 | E 6:36 | S 6:51 |
| Pyromancer | C 6:09 | E 6:13 | S 6:48 |
| Cryomancer | E 6:14 | S 6:53 | C 6:14 |
| Demolitionist | E 6:11 | S 6:46 | C 6:10 |
| Corsair | E 6:34 | S 6:44 | C 6:35 |
| Hydromancer | S 6:54 | C 6:31 | E 6:16 |
| Volcanist | S 6:44 | C 6:13 | E 6:10 |
| Galvanist | S 6:52 | C 6:32 | E 6:09 |
| Saltwright | C 6:24 | E 6:32 | S 6:57 |
| Firebrand | C 6:21 | E 6:17 | S 6:48 |
| Thunderer | C 6:27 | E 6:21 | S 6:49 |
| Rainsinger | E 6:04 | S 6:55 | C 6:17 |
| Furnacer | E 6:12 | S 6:42 | C 6:23 |
| Arclighter | E 6:42 | S 6:42 | C 6:15 |
| Harpooner | S 6:59 | C 6:14 | E 6:02 |
| Kilnkeeper | S 6:53 | C 6:25 | E 6:12 |
| Skybreaker | S 6:40 | C 6:19 | E 6:04 |
| Mistwalker | C 6:19 | E 6:21 | S 6:57 |
| Glassblower | C 6:21 | E 6:16 | S 6:54 |
| Aurorist | C 6:14 | E 6:14 | S 7:01 |
| Undertaker | E 6:18 | S 6:48 | C 6:09 |
| Coalrunner | E 6:14 | S 6:45 | C 6:20 |
| Conduit | E 6:12 | S 6:51 | C 6:12 |
| Tidekeeper | S 6:54 | C 6:12 | E 6:10 |
| Ashspeaker | S 7:06 | C 6:10 | E 6:00 |
| Railweaver | S 6:51 | C 6:35 | E 6:23 |
| Rimeguard | C 6:17 | E 6:05 | S 6:51 |
| Greensinger | C 6:17 | E 6:31 | S 6:44 |
| Astronomer | C 6:23 | E 6:22 | S 6:49 |
| Sharpshooter | E 5:59 | S 6:47 | C 6:11 |
| Gunsmith | E 6:10 | S 6:43 | C 6:15 |
| Musketeer | E 6:17 | S 6:53 | C 6:39 |
| Outrider | S 6:52 | C 6:24 | E 6:19 |
| Bombardier | S 6:46 | C 6:18 | E 6:14 |
| Scattergunner | S 6:46 | C 6:23 | E 6:25 |
| Railgunner | C 6:16 | E 6:12 | S 6:53 |
| Bowyer | C 6:11 | E 6:08 | S 6:59 |
| Saboteur | C 6:22 | E 6:16 | S 6:58 |
| Dragoon | E 6:16 | S 7:07 | C 6:27 |
| Swordmaster | E 6:16 | S 7:04 | C 6:18 |
| Reaver | E 6:23 | S 6:53 | C 6:19 |
| Shieldbearer | S 7:01 | C 6:36 | E 6:17 |
| Pitfighter | S 6:47 | C 6:17 | E 6:09 |
| Executioner | S 6:41 | C 6:08 | E 6:17 |
| Whipmaster | C 6:30 | E 6:19 | S 6:44 |
| Pikewarden | C 6:29 | E 6:38 | S 6:52 |
| Hammerhand | C 6:28 | E 6:20 | S 6:34 |
| Bladesinger | E 6:10 | S 6:44 | C 6:25 |
| Nightblade | E 6:08 | S 6:48 | C 6:19 |
| Tactician | E 6:06 | S 6:56 | C 6:48 |
| Valkyrie | S 6:46 | C 6:20 | E 6:14 |
| Harrier | S 6:54 | C 6:30 | E 6:17 |
| Warden | S 6:44 | C 6:14 | E 6:25 |
| Falconer | C 6:17 | E 6:09 | S 6:45 |
| Kennelmaster | C 6:25 | E 6:08 | S 6:39 |
| Reefcaller | C 6:13 | E 6:17 | S 6:46 |
| Nestwarden | E 6:17 | S 6:52 | C 6:29 |
| Swarmwright | E 6:14 | S 6:48 | C 6:13 |
| Beastbinder | E 6:38 | S 6:53 | C 6:18 |
| Sailmaker | S 6:50 | C 6:16 | E 6:22 |
| Stormwing | S 6:53 | C 6:28 | E 6:12 |
| Firetail | S 6:47 | C 6:13 | E 6:15 |
| Veilkeeper | C 6:07 | E 6:21 | S 6:48 |
| Sunweaver | C 6:21 | E 6:13 | S 6:43 |
| Tailwind | C 6:18 | E 6:17 | S 6:52 |
| Apothecary | E 6:14 | S 7:02 | C 6:23 |
| Chaplain | E 6:17 | S 6:56 | C 6:25 |
| Alchemist | E 6:13 | S 6:33 | C 6:14 |
| Oracle | S 6:51 | C 6:14 | E 6:21 |
| Runesmith | S 6:48 | C 6:10 | E 6:11 |
| Dreamcaller | S 6:51 | C 6:19 | E 6:17 |
| Cartographer | C 6:12 | E 6:22 | S 6:46 |
| Machinist | C 6:12 | E 6:16 | S 6:47 |
| Bombsmith | C 6:39 | E 6:14 | S 6:51 |
| Automaton | E 6:30 | S 6:44 | C 6:01 |
| Clockmaker | E 6:08 | S 6:52 | C 6:36 |
| Shipwright | E 6:13 | S 6:44 | C 6:23 |

## Downloads

Extract the entire Windows ZIP to a fresh directory. Keep the Flux and Engine folders beside Flux.exe. The source ZIP contains the full Unreal project, including portable texture imports and Blender scenes. The GitHub release provides both ZIPs as numbered parts with a setup script for each.

- [Fluxfall-1.2.1-Windows-x64.zip](https://github.com/SourcePointSecurity/Fluxfall/releases/tag/v1.2.1) · 7.13 GiB · [SHA-256](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.2.1/SHA256SUMS.txt)
- [Fluxfall-1.2.1-Source.zip](https://github.com/SourcePointSecurity/Fluxfall/releases/tag/v1.2.1) · 11.68 GiB · [SHA-256](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.2.1/SHA256SUMS.txt)

The JSON report includes archive hashes and the hashes of the executable, game package, handbook and release notes.
