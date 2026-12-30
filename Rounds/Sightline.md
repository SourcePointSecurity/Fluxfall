# Sightline • work 541–580

[Unreal gallery](../Previews/Sightline.md) · [Character rig study](../Art/Sightline.md) · [Previous release](Relayfall.md)

The first choice in Fluxfall used to be a line of text. Now you can look around an operator, read the power you will take into the next fight and make the choice on the flight deck. Open the range for a low-risk place to try the controls before deploying.

| Work | Implemented and checked |
| --- | --- |
| 541–544 | Shipboard operator display with campaign progress, sector briefing and a live character turntable. |
| 545–548 | Shoulder, arrow and stick selection, light tints, signature descriptions and deployment. Previews stay separate from the saved operator. |
| 549–552 | Editable Blender layout, 12,000 projection checks, corrected scale and an Unreal visit to each operator. |
| 553–556 | Second settings page, independent stick calibration and two live raw and mapped diagrams. |
| 557–560 | Four response curves, per-stick inner and outer thresholds and a live response graph. |
| 561–564 | Adjustable aiming speed, assisted turn strength, toggle sprint, inversion, release gates and a separate settings section. |
| 565–568 | Vanguard claws, Lancer cannons and Bulwark armor, in three detail levels. |
| 569–572 | Animated articulated legs, independent weapons, warning poses and visible face lights. |
| 573–576 | Distance switching with hysteresis and a cap on expensive rigs in crowds. Existing hit volumes and gameplay remain authoritative. |
| 577–580 | Scripted input, obstructed aim and projectile-screen checks, critical hits, crowd budgets, visual comparisons and packaging. |

## Controller behavior

Classic keeps the existing stick response. Radial reads Unreal's raw key state before its per-axis dead zone. Applying both dead zones cost the player fine motion. We now rescale once, preserve direction and apply the response curve only to right-stick magnitude. The in-game test injects 20% travel, checks movement on a target and checks a complete stop after release. A wall, cloak or hostile side of a screen suppresses assistance. Opening the lab with triggers held and leaving with the sticks deflected cannot fire, cast or turn.

The test originally flagged an untouched healing ability because it expected a timer to stop at zero. Runtime timers continue below zero while ready. The test now independently checks readiness, shot count, modal state and blocked inputs. This matches the cast conditions in the game.

The ability to adjust stick response separately, see the current mapping and opt into toggle sprint follows [Xbox control guidance](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/107). The operator selector and settings include persistent navigation prompts and predictable return actions. [Xbox guidance on UI navigation](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/112)

## Art and budgets

The 39 mesh exports have a combined test of 54,000 randomized animation states, 1,350 scripted poses and 9,900 checked Blender transforms. The earlier extreme lean put the eye outside the head's critical sphere. The revised optical-axis sample stays within 26.46 cm of a 28 cm radius. The high tier uses 12 joints. At most four enemies use the closest tier and seven more use the middle tier. The 18-unit formation settles at 118 visible components. The trial switches one loaded enemy through eight tier changes and checks its critical center and limb attachment each time. Use `-LegacyRigs` for the old visual set.

The two controller math tests also ran through 138 portable assertions, covering 20 to 240 Hz. In-game tests use actual Unreal input events on an isolated profile. They do not measure physical stick drift or Bluetooth latency.


## Release validation

The UE 5.9 Editor and Windows x64 Shipping targets compiled. All 37 Unreal automation cases and 32 additional scenarios passed. The 480-map survey covered 44 plans, 7,312 rooms and 2,400 objective sites. Endurance reached sector 17 after 321 eliminations and four wardens. The crowd settled at four near, seven intermediate and seven distant rigs. The gallery contains 34 in-engine frames. The source mesh check passed all 401 files and 1,057,004 triangles. The packaged launcher, executable, dependencies, pak and 497 required resources passed inspection. Both campaign save hashes stayed unchanged. Tests ran in Unreal Editor with simulated input. The standalone remained closed and no physical controller feel test was performed.

