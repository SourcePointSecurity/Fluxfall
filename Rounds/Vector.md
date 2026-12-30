# Fluxfall | Vector

[Compare guns](../Previews/Arsenal.html) · [Gameplay and interior gallery](../Previews/Vector.md) · [Build suggestions](../Skills.md) · [Player guide](../README.md)

## Pick a firing style

A shot from the Recurve can damage three distinct targets. The Rampart slug gets an aimed bonus. Dynamo can fire on a tap or charge while you line up the shot. Skipper is a way to hit an enemy behind a corner. Point it at a hard surface while aiming to see the projected bounce. The four series start at levels 3, 5, 7 and 9. Their last variants first enter the loot pool at levels 320, 345, 375 and 410.

These work numbers track related implementation and verification tasks. Each group shares the milestone's builds.

| Work | Result |
| --- | --- |
| 341–344 | Appended 32 guns with their own unlocks, base stats, signature conditions, class filters and loot rules. Tiers XI and XII become available at MK 160 and 200 on all guns. |
| 345–348 | Ballistic flight with a limit of three distinct hits, swept impacts, one surface rebound, an aimed forecast and damage attributed to the original gun on swap. |
| 349–352 | Slug choke, tap or hold timing, automatic charged release, cancellation and held trigger behavior, audio and visual feedback. |
| 353–356 | Blender models for all four families. Paired cams and recurve strings, a chamber and pump, the coil rotor and a spinning disc. [Art study](../Art/Vector.png) |
| 357–360 | Grip, reload and cast poses, sightline clearance, weapon skins and workbench framing. In combat each gun's seven-segment readout follows the actual magazine and changes color for the last two rounds. |
| 361–364 | Pin weapons without entering the Forge, move nine rows with the right stick, preserve the active filter across a return and protect against a partial trigger pull firing through the menu. |
| 365–368 | Upgraded eight district interiors with a market, pumps, a salvage craft, helix exhibit, stacks, foundry presses, suspended gardens and relay consoles. More varied signs and entrances distinguish the streets. |
| 369–372 | Reworked the local lamps beneath suspended objects, fitted the Dry Dock keel to its new silhouette, tested floor space and shutters, and moved the firing tips away from the physical gun counters. |
| 373–376 | Updated the offline armory and workshop for 184 weapons, 30 models, level gates, projected upgrades, favorites, selection and drop simulation. |
| 377–380 | In-engine controller sequence, interior survey, automation and packaging. The first interior check was missing the required offscreen flag. Both inspection paths now request it. |

## Verification

- Run `Verify.ps1` with a current Development editor build. Run `Capture.ps1 -VectorOnly` for the six controller frames and 24 district images. These use temporary profiles. The gallery is separate from normal campaign save slots.
- 300 deployed triangle meshes passed geometric checks, with 835,696 triangles in the library. The grip pass sampled 3,030 poses across 30 rigs with 26.27 cm minimum wrist depth. The four new rigs passed the separate sightline and socket checks.
- The standalone layout probe visited 480 distinct grids, 50,400 routes, 2,400 relay sites and the same number of return paths. The original 757 survey kept its layout digest of 4742298033525450502.
- The arsenal test covered 184 guns, 14 classes, four sorts, 30 rendered models and 151,248 simulated drop distributions. The workshop test covered all 184 previews, filters and challenge tiers.
- The two offscreen trials passed. The controller run checked five live magazine readouts. The camera tour inspected 25 rooms and 117 installed props. The profiles and controller inputs were simulated. Physical pad response was not measured.

## Design references

The extended signature track rewards continued use of a favorite gun. Bungie describes progression tied to weapon use in the [Weapon Crafting Guide](https://help.bungie.net/hc/en-us/articles/4415502983188-Weapon-Crafting-Guide). Blizzard describes reusable upgrades and directed customization in [Loot Reborn](https://news.blizzard.com/en-gb/article/24077223/galvanize-your-legend-in-season-4-loot-reborn). In Fluxfall, the original gun, its traits and the mastery already earned all carry forward.

## Release validation

Editor and Windows Shipping builds succeeded. All 17 verification groups passed with 27 Unreal automation cases. The 480-map engine survey covered all 36 plans, 7,729 rooms, 3,840 caches, 120 warden maps, 2,400 sites and 297 atriums. Endurance reached sector 17 with 320 eliminations, four bosses and 71 guns. The Windows launcher, program, runtime prerequisites, pak integrity and 365 resources passed verification. Both existing save hashes matched their pre-test references. The standalone was not started.
