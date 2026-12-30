# Longreach • work 861–900

[Forty-six Unreal views](../Previews/Longreach.md) · [Interactive field atlas](../Previews/Atlas.html) · [Field Orders](../Orders.md) · [Blender studies](../Art/Longreach.md) · [Previous release](Nightglass.md)

## Take the upper route

Read the painted chevrons, step onto a launch pad and face along the lane. Tap A or Space to fly. You can steer about two meters across the lane. Release the button and tap again to brake. For a quicker transfer, aim at the paired Windlass ring during the middle of the flight and tap jump. The transfer can replenish eight mana. You can also use the cross streets on foot.

Watch the officer diamond when a squad forms. A Crossfire creates two angles, a Screen Push protects the leader and a Cover Relay staggers shots. You can stop an order by killing the officer or the rest of that squad. The [field guide](../Orders.md) explains two more ways to respond.

## Building a district

| Work | Result |
| --- | --- |
| 861–864 | Four Canopy Aqueduct districts with an animated water screw, pouring inlets and unroofed approach lanes. |
| 865–868 | Four Mountain Driver districts with industrial skyhooks and ballast towers. |
| 869–872 | Four Summit Monastery districts with working observatories, copper telescopes and hanging bells. |
| 873–876 | Six-door machine halls, cross streets, sheltered approaches and overlooks. District signage and map labels now share one name table. |
| 877–880 | Wind street launch, steering, manual brake and transfer to an airborne ring. |
| 881–884 | Direction checks, blocked launch behavior, lane-specific cooldowns and cancellation on interruptions. |
| 885–888 | Crossfire, Screen Push, Cover Relay and formation breaks. |
| 889–892 | Formation warnings, officer markers, directional feedback and three room loops. |
| 893–896 | Native district sampling, map layers, on-page search and side-by-side comparison. |
| 897–900 | Local lighting, matched camera comparisons, climate checks and save-compatibility tests. |

Each new plan has 81 parcels with seeded changes in orientation, buildings and cover. There are 64 authored floor plans in the full pool. Repeated sectors use procedural variation. A district can recur. The atlas follows one reference campaign with seed 757. Search by sector or name and choose two pins to compare routes. The atlas works offline without a profile.

The map pass drew on the environmental artists' discussion of [readable geometry and recognizable landmarks](https://playvalorant.com/en-us/news/dev/the-art-of-valorant-map-environments/) and the designers' [account of testing optional fast routes](https://playvalorant.com/en-us/news/dev/controlled-ruptures-making-valorant-s-fracture/). Longreach keeps ground approaches open while adding travel above them.

## Measurements

* Layout tests covered 256 campaigns of 480 sectors. Every current plan appeared in the combined sample, and 189 campaigns saw all 64. The current 480-map survey visited 6,486 interiors and 2,400 objective sites. Seven layout generations were replayed for 3,360 checks.
* Native movement tests covered 5,184 original flights and 3,168 new rides, including 792 transfers. Peak sampled landing error on a new ride was 67.62 cm. The shortest measured ring window lasted half a second. The Unreal trial separately checks real scene collision, 72 hall doors, blocked takeoff, 15 flights, six links and three brakes.
* An opponent simulation used actor and terrain substitutes. All 288 novice or disabled runs matched the old behavior. Of 480 eligible setups, 407 formed a squad. Against a stationary target, those 407 cases produced 7,686 attacks during the test interval, down from 10,483. The average peak over a 300 ms window fell from 2.86 to 2.49 attacks. Full campaign difficulty still depends on movement, distance, aim and gear.
* Fixed cameras covered the two drive locations in all twelve districts. The center region in each 1280 × 720 indoor frame spans x = 205–1074 and y = 125–625. Using display-space RGB weighted by 0.2126, 0.7152 and 0.0722, the mean of the frame medians increased from 23.9 to 38.5 on a 0–255 scale. The mean fraction below 12 fell from 36.3% to 22.0%. Compare the images in the gallery or pass `-NoWorksLight` to turn off the three machine-hall lights.
* The first regression exposed a map change at reference sector three. The old weather capture now requests the original 44-plan selector. Windway checks the actual weather of the 12 new environments separately. The rebuilt Shipping executable was byte-identical to the packaged file after these editor-only changes.
* The atlas browser test exercises pin removal, compare mode, layer visibility, search by number and name, sorting, escape and reset. It caught an early return in the compare handler. The corrected version passed at 320, 375, 988 and 1,500 pixels wide.

## Reproduction

Run `python -B Rounds/VerifyFrontiers.py 480 757 all`, `python -B Rounds/VerifySlipstream.py` and `python -B Rounds/Atlas.py` in the source root with the Windows C++ build tools available. The optional `python -B Rounds/AtlasTest.py` uses Playwright in a temporary offline Chromium context. Run `Capture.ps1 -LongreachOnly` to capture the gameplay and current lighting in an offscreen editor with temporary profiles.


## Release validation

Passed 63 Unreal automation cases and 59 additional editor checks, including simulated controller play. A 480-sector survey visited all 64 layouts and 6,486 rooms. The endurance run reached wave 17 with 319 kills and four boss defeats. Both original save files matched their baseline hashes. Mesh checks covered 622 meshes and 1,599,122 triangles. The new gallery contains 46 offscreen editor frames. Package checks covered the launcher, x64 executable, prerequisites, pak hashes and 819 resources. No standalone or physical controller play was used for validation.

