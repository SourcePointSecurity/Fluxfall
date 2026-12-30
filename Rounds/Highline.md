# Fluxfall | Highline

[Campaign guide](../README.md) · [Crew planner](../Previews/Crew.html) · [Gallery](../Previews/Highline.md) · [Example builds](../Skills.md)

Take the higher route across a procedural district. Close the gap with Tern or support a fixed objective with Briar. These work numbers group design, implementation and tests that share builds.

| Work | Result |
| --- | --- |
| 301–304 | Four districts introduce turbines, tilted stellar rings, cable trusses and illuminated conservatories. The generator reserves entrances and keeps relay starts on level ground. |
| 305–308 | Paired 12 m ramps, 3.6 m decks, alternating low protection, surface traces and pursuit across changing heights. Camera checks include the floor and entrance from each side. |
| 309–312 | Navigation, enemy shots, melee, summons and area effects account for player elevation. Older campaigns retain the active sector plan on retries. |
| 313–316 | Tern and Briar add tactical movement and deployable support. Rejected placements conserve the cooldown. An active power carries its original choices through later menu edits. |
| 317–320 | Six two-rank talents per operator and three advanced choices per operator. Existing eight operators gain their own power variants. Resets stay local to the selected operator or row. |
| 321–324 | Two new portraits, ten badge pins and a Field Kite with animated rotors. New audio covers takeoff, landing, deployment and pulses. The HUD shows airtime or the kite link. |
| 325–328 | Hand poses for 26 weapon rigs, independent trigger movement, left hand transitions for abilities and a support arm that follows the magazine on reload. |
| 329–332 | [Planner](../Previews/Crew.html) for keyboard or touch. Preview the cast, select talents and check the current budget without affecting the game. |
| 333–336 | Developer fixtures for old saves, ceilings and flight, blocked and linked drones, terrain following, grip inspection and each raised district. |
| 337–340 | Capture review moved the magazine toward the center during reload, disabled sight aiming during the reload, thinned the kite beam, removed stale failed-cast hints and corrected the expected legacy district in the inspection trial. |

## How to test

Work from a copy of the project. Build FluxEditor for Win64 Development. Run `Verify.ps1` for the full suite or use `-Only AutomationCheck,HighlineCheck,HandCheck,RampCheck` in PowerShell. Use `Capture.ps1 -HighlineOnly` on a DirectX 12 device. The gallery uses in-engine trials with temporary profiles. It does not measure physical controller latency or test a packaged boot.

The four high roads appear in the seed 757 survey at sectors 8, 23, 30 and 35. See the [gallery](../Previews/Highline.md) for specific names. Run `python -B Rounds/VerifyFrontiers.py 480 757` for the deterministic layout probe. Compare with the `breakline` and `legacy` options to check earlier plans.

## Evidence

- 28 offscreen Unreal frames. The Highline, Hand and Vista trials completed. Vista covered 693 floor traces and 792 character sweeps.
- 269 mesh files with 691,212 triangles. The pose audit sampled 2,626 transforms. The closest audited reload depth was 26.27 cm. Tern and Briar had clear aim across 26 receivers.
- 480 distinct layout grids, 7,729 interiors, 1,357 halls, 50,400 routes, 2,400 objective sites and 2,400 returns in the standalone generator test. The 480 layouts counted here use the one specified seed.
- Ten portraits, 220 preset budgets, 21,870 cast snapshots and 2,970 utility boundaries in the offline planner test.

## Design references

The advanced rows let the player change a power's behavior and undo the change. Blizzard discusses choices that change how an ability is played in [its perk design notes](https://overwatch.blizzard.com/en-us/news/24226732/weekly-recall-2-perks-2-furious/). The Field Kite trade between shielding and crowd control draws on the idea of flexible summon roles in [Diablo IV's class design discussion](https://news.blizzard.com/en-us/article/23816542/diablo-iv-quarterly-updatejune-2022). The characters, rules, models and districts here are original to Fluxfall.

## Release validation

The editor and Windows Shipping targets compiled. All 15 checks passed, including 24 Unreal automation cases. The Unreal survey built 480 maps across all 36 plans, with 3,840 caches, 120 warden sectors, 2,400 mission sites and 297 atriums. The endurance trial reached sector 17 with 318 eliminations, four bosses and 64 guns. The ramp trial traversed 216.5 m. The Windows package check verified its launcher, x64 program, prerequisites, pak integrity and 328 required resources. Both local save hashes matched the reference copies. The standalone was left closed.
