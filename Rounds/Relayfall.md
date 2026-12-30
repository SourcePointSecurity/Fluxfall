# Fluxfall | Relayfall

[Gallery](../Previews/Relayfall.md) · [Controls](../README.md) · [Previous release](Proofroom.md)

The station clock can buy you a reload. Slip into the signal ring just before a train arrives, stand inside while the shield is lit and fire through it. Rushers and ground attacks still get through. The elite request system gives the fight a second purpose when you are looking for a particular firearm.

The work identifiers below group related implementation and validation tasks in the same builds.

| Work | Changes |
| --- | --- |
| 501–504 | Four new street plans, two accessible stops per route and original landmarks for each district. A versioned selector keeps occupied saves on their current map until the next new sector. |
| 505–508 | Freight depots, covered concourses, raised piers and switch houses with indoor caches. |
| 509–512 | Paired rail curves, power cables, two-car and three-car consists, a rising cable route and a free-flying gondola. [Vehicle study](../Art/Transit.md) |
| 513–516 | A count-in, a short bolt shelter, a closing signal and automatic cooldown between passes. Four spatial cues indicate approach, passage, interception and departure. |
| 517–520 | An animated map marker, station symbols, arrows and an explanation when the player gets close. |
| 521–524 | A three-card requisition board, side-by-side weapon stats, signature condition and a comparison with your current gun. |
| 525–528 | A saved target, one directed delivery per sector and a read-only receipt. An intervening discovery turns a pending order into an upgrade. |
| 529–532 | Preserve the chance to discover a missing weapon family and the guarantee for a focused duplicate. Full armories show upgrade options. |
| 533–536 | Map survey, transition checks for four legacy selectors, shield and obstruction trials, portable progression tests and controller simulation. |
| 537–540 | Visual review, repaired track submission, detailed airship, lightweight vehicle comparisons and release checks. |

## Corrections that came from testing

The original transit trial passed even though the vehicles floated. It checked the route and car geometry but the scene never submitted the guideway for rendering. The corrected build draws it before the arena batches are finalized. A second test inspects each visible segment in the Unreal scene. Each of three guided routes must contain 272 distinct rail spans with the correct centers and directions. Levity Quay must have zero. That free-flying airship now has a denser envelope, seven long ribs, contrasting end bands and nine individual windows on each side.

The first portable reward simulation found a pending upgrade could wait behind a focused duplicate for more than twelve elite rolls. The updated order lets the guaranteed duplicate settle first. A run using 1,800 synthetic profiles at 15 levels across 120 seeds then fulfilled all 5,400 selected orders. All 21,600 comparisons without an order preserved the prior drop behavior. These simulations exercise reward routing with a stand-in random stream.

The native world-generation check for seed 757 covered 480 distinct grids, 51,456 paths, 2,400 objective sites and 2,400 returns. District digest 227989073218371764. Separate tests sampled 14,400 vehicle poses over four circuits in both directions. Asset validation covered 352 meshes totaling 946,516 triangles.

## Repeat the tests

Run **Verify.ps1** for the full Unreal suite. **Capture.ps1 -RelayfallOnly** records the transit and armory views for both vehicle detail settings. Each trial uses a synthetic profile. To repeat only the lighter vehicle shots, use **Capture.ps1 -RelayfallOnly -OnlyShot TransitLiteShots**. To reproduce the trajectory and nav checks, run **python Rounds/CheckTransit.py** and **python Rounds/VerifyFrontiers.py 480 757** from the project root.

## Design background

[Bungie’s discussion of attunement](https://www.bungie.net/7/en/news/article/twid-07-25-2024) informed the free, changeable target. The guaranteed result, order limits and deferrals here follow Fluxfall’s permanent inventory rules. [Riot's Fracture retrospective](https://playvalorant.com/en-gb/news/dev/controlled-ruptures-making-valorant-s-fracture/) informed the approach to one shared tactical idea with different landmarks. [Epic's movable light guidance](https://dev.epicgames.com/documentation/en-us/unreal-engine/movable-light-mobility-in-unreal-engine) informed the limited radius of the light under each cab.

## Release validation

The Unreal editor and Windows Shipping targets compiled. The main suite passed 35 automation cases and 27 other scenarios. The two transit checks then passed with stricter geometry checks on both vehicle sets. The Switchyard train dropped from 12,264 triangles to 3,456 in the lightweight version. Both variants checked 816 distinct rail segments over three lines, 16 interceptions and four bypass contacts. The 480-sector Unreal survey found all 44 plans, 7,312 rooms and 2,400 objective sites. The endurance run reached sector 17 with 321 kills and four wardens defeated. There were 45 fresh Unreal captures and 29 are in the gallery. The Windows launchers, prerequisite installer, compressed pak and 448 required resources passed verification. Both player save hashes remained unchanged. Controller checks used simulated input. The standalone executable was left closed.
