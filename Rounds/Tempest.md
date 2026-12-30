# Fluxfall | Tempest

[Player guide](../README.md) · [Workshop](../Previews/Workshop.html) · [Frame gallery](../Previews/Tempest.md) · [Blender art](TempestArt.md)

Tempest gives an operator who clears fights quickly a way to choose tougher enemies and earn a specific upgrade. The ordinary campaign starts at Standard. A returning character keeps the current sector, boss, guns and original traits.

## What was built

The numbers track related design, implementation and verification tasks. Multiple tasks share a build and test run.

| Work | Implementation |
| --- | --- |
| 261–265 | Compare endgame kill times, choose target health multipliers, separate regular and warden health, cap damage increases, keep Standard as the entry point. |
| 266–270 | Save the scheduled and current tiers, allow a confirmed reduction, keep current health fractions, pay once on a full clear and retain a forfeiture on retry. |
| 271–275 | Add Sparks, unchanged duplicate credits, a six-per-sector limit on those credits, capped balances and a signed cost preview. |
| 276–280 | Add a second-trait research record to each gun, protect the natural pair, block duplicate expenses, recompute inventory stats and preserve the fraction of an active reload. |
| 281–285 | Build the workshop for a D-pad, test repeated presses, handle simultaneous inputs, produce a portable preview and verify its weapon drawings and transactions. |
| 286–290 | Pick three stops and two branch options, separate approach from countdown, show a shape at each location, test route abandonment and preserve the reward stamp. |
| 291–295 | Author Carapace and Nimbus, animate opening plates and orbits, design six attack patterns, record distinct sound cues and extend the encounter shuffle. |
| 296–300 | Exercise real movement with synthetic input, compare profile round trips, validate mesh coverage, review combat captures and verify the release files. |

## Balance decisions

[The preceding benchmark](BalanceReview.md) identified a large gap between ordinary and deeply upgraded weapons. The higher tiers let a player opt into a longer encounter and earn targeted upgrades. The five choices are available once their level requirement is met. Players can switch back freely. The selection screen lists incoming damage separately.

| Tier | Level | District boss HP | Warden HP | Escort HP | Incoming damage | Full clear |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Standard | 1 | 1.00× | 1.00× | 1.00× | 1.00× | 0 |
| I | 30 | 2.00× | 1.18× | 1.05× | 1.06× | 3 |
| II | 60 | 3.50× | 1.50× | 1.12× | 1.12× | 5 |
| III | 100 | 5.25× | 2.00× | 1.21× | 1.19× | 7 |
| IV | 180 | 7.25× | 2.65× | 1.33× | 1.27× | 9 |
| V | 300 | 10.00× | 3.50× | 1.48× | 1.35× | 11 |

The design draws on [Xbox difficulty guidance](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/108) and [Blizzard's discussion of difficulty and rewards](https://news.blizzard.com/en-gb/article/24130178/the-2-0-ptr-what-you-need-to-know). The thresholds and payouts are local design choices. A single 12-Spark purchase is enough to add one permanent alternative to a weapon. The first option always remains available. A lower-tier operator can earn the same research through relay runs.

## Readable encounters

Distinct shapes mark the relay start, two gates and finish. Entering the map pauses combat. The approach has no timer. Stand in the hexagon and explicitly accept the run before either branch begins. Each gate requires a short hold. A finish in a cleared sector still pays. Abandoning the route after the last enemy leaves ends the sector. This approach uses [Xbox guidance for conveying information through more than one channel](https://learn.microsoft.com/en-gb/gaming/accessibility/xbox-accessibility-guidelines/103).

Carapace commits its wheels and shoulders to an attack lane. A projectile tests the armor against the incoming vector at contact. Running around the boss after firing cannot redirect a shot already in flight. Nimbus has a distinct windup and two-stage disruption. A single shotgun blast can only count once. Bright skies prompted a larger, backed instruction under the boss health bar.

## Integration notes

- A two-button input could open Workshop while changing specialization before the health fraction, reload and cooldown updates ran. A portable reproduction reached 744 health on a 135-health operator after eight cycles. Opening another menu now takes precedence. The engine regression sends Y and RT on the same frame.
- A test assumed a 22% damage trait multiplied the complete weapon value. It adds 22 percentage points to the quality multiplier. The revised assertion derives the expected total from base power and the separate quality contribution. Capacity, damage, sustained DPS and the active gun now have independent checks.
- At the Spark cap an offer can credit less than the nominal bounty. The route and Workshop show the amount the wallet can accept. Spending immediately after a route leaves the original award visible.
- The geometry checker now enumerates every runtime mesh and checks for unexpected entries. The wheel pivots at the axle, 54 cm above its contact patch. Its separate 48-angle test checks rolling contact.

## Reproduction

Use Unreal Engine 5.9 with the project in the archive. Build FluxEditor Win64 Development and Flux Win64 Shipping. From the project folder run `Verify.ps1`, `Capture.ps1 -TempestOnly`, `python Art/validate.py`, `python Art/StormGuardQA.py`, `node Art/workshop_test.cjs` and `python Rounds/VerifyFrontiers.py 480 757`. The engine tests use synthetic inputs and transient profiles. None of these steps needs a player save or the standalone launcher.


## Verified release

Both the Development Editor and Win64 Shipping targets compiled with Unreal Engine 5.9. All 12 engine checks passed, including 22 automation cases. The endurance run reached sector 17 with 318 kills, four boss defeats, 64 guns and level 26. The relay test covered 431.8 m in the game world and exercised both gates, expiry, retry and a clear. Unattended controller tests use simulated input. A physical controller and the packaged executable were not exercised. The Windows package passed the launcher, prerequisites, executable, pak and 271 resource checks. The two existing save files retained their original SHA-256 digests.

The Unreal survey covered 480 maps. A separate geometry run inspected 46,080 routes and 2,400 objective sites. The model check covered 218 meshes and 526,244 triangles. See [17 in-engine captures](../Previews/Tempest.md) and the [offline workshop](../Previews/Workshop.html).

The first engine survey failed 25 route selections. Several 80 m pads rotated onto grid coordinates a fraction outside the exact mathematical edge. The route eligibility test now tolerates 0.01 cm of rounding. It still rejects a pad 0.1 cm beyond the edge. The repeated survey and controller route both passed on the rebuilt editor. The final survey found 7,679 interiors, 3,840 caches, 337 atria and 120 major wardens on 32 street plans.
