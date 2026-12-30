# Lens • rounds 1021–1060

[Controls and example builds](../Lens.md) · [Unreal comparisons](../Previews/Lens.md) · [Hand studies](../Art/Lens.md) · [Crew planner](../Previews/Crew.html)

## Combat and progression

| Rounds | Work |
| --- | --- |
| 1021–1024 | Per-specialization technique profiles, version handling, repair of invalid choices, level gates and free respecs. |
| 1025–1028 | Skills subpage with controller and keyboard focus, release previews, route summary and no automatic spending. |
| 1029–1032 | Gunner Crossfire, per-trigger targeting, reload decisions, same-target and switching bonuses. |
| 1033–1036 | Medic Sanctuary, shield ordering, capstone range, evade banking, Moss limits and ward refresh. |
| 1037–1040 | Arcanist Parallax, school changes, damage and mana timing, cooldown retention on hot swaps. |
| 1041–1044 | Three sets of modular gloves, independent pointing fingers, mirrored dual-pistol grip and left-hand freeing while casting. |
| 1045–1048 | Wrist meter, idle glance, interrupted inspection under simulated fire and safe return to the grip. |
| 1049–1052 | Distinct gold flares, green stars, violet rings and a five-metre moving compass on the ground at a Medic release. |
| 1053–1056 | Equipment near walls, normal and close-range sight pictures, depth reference scenes and matched readback. |
| 1057–1060 | Input conflicts, preset planner, visual regression, campaign regression and package verification. |

## What the tests cover

The native model checked 162 active choices including partially filled boards, 8,547 profile and level boundaries, and 1,728 layout estimates. The automated effect sweep checked 1,593 samples for triangle bounds, lifetime and placement. The Blender checks covered 51 new meshes and 2,910 transforms after reopening. The attachment tests cover all three specialist hands, moving magazines and switching between a single and a mirrored pair of pistols.

Two tuning changes matter at higher levels. A Medic who already resets evade on Heal gets the Quickstep reduction on the next evade during that ward. Moss’s healing shield gain stops at 50% maximum HP and preserves an existing stronger shield. A passive refill still cannot complete Drill. Outrider can be easier to use with builds that frequently trigger free refills.

## Near cover

The equipped hierarchy is tagged for Unreal’s first-person rendering path. A quarter-scale view transform affects depth while leaving the hit origin, forward direction, projectile path and collision geometry in world coordinates. The studio models, point lights and spell field stay in the main scene. The approach draws on [Epic’s first-person rendering guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/first-person-rendering).

Run `python Rounds/LensRead.py` with NumPy and Pillow to repeat the pixel comparison. The common sample region excludes the crosshair and HUD. Values are counts of pixels distinct from a flat reference card in the matched captures. These counts measure visibility in this specific 720p fixture.

| Pose | Original | Updated |
| --- | ---: | ---: |
| Hip | 23,587 | 40,046 |
| Aim | 42,285 | 47,679 |
| Dual pistols | 32,247 | 53,890 |
| Long receiver | 15,801 | 36,081 |

The background sample was identical in the reference pairs before the card appeared and after it was removed. With the debug flag `-ClassicDepth`, equipment uses standard scene depth. With `-ClassicGloves`, the legacy hands stay visible and the XP hint still shows the selected technique.

## Design references

The board retains familiar Heal and Nova inputs, permits changing choices between fights and gives players time to finish a sequence. Research included [Blizzard’s skill changes](https://news.blizzard.com/en-us/article/24267729/prepare-for-the-reckoning-lord-of-hatred-draws-near), [Digital Extremes’ progression design](https://www.warframe.com/en/patch-notes/pc/31-5-0) and [Xbox guidance on input flexibility](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/107).


## Release validation

The complete editor run passed 75 scenarios comprising 76 Unreal automation cases and 74 other gameplay checks. The endurance run reached wave 17 with 321 kills and four boss victories. A 480-sector survey covered all 64 layouts, 6,486 interiors and 2,400 objective sites. Geometry checks covered 712 models and 1,947,030 triangles. Windows checks passed for the launcher, executable, prerequisites, pak hashes and 961 resources. Both save files matched their original hashes. Testing used simulated controls in the editor. The physical gamepad and standalone executable were left untouched.

