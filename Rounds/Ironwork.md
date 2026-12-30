# Ironwork • rounds 981–1020

[Control guide](../Ironwork.md) · [Matched Unreal captures](../Previews/Ironwork.md) · [Rebuilt service weapons](../Art/Ironwork.md) · [Press model](../Art/Crucible.png)

## Work in this release

| Rounds | Changes |
| --- | --- |
| 981–984 | Six persistent slots, optional wheel, automatic fill and safe recovery from old or incomplete profiles. |
| 985–988 | Assignment, exchange, focus, recall, stick centering, D-pad, digits, mouse and release handling. |
| 989–992 | Reed shotgun with sliding grip, brass furniture, scarlet sight and extraction. |
| 993–996 | Ox machine gun with a moving feed, box socket, belt and heat shield. |
| 997–1000 | Kite PDW with a folding grip, revised support-hand path and matching magazine. |
| 1001–1004 | Raised reload alignment, four sliding attachments, matched bench captures and fallback receivers. |
| 1005–1008 | Optional Guard and Stoke encounter from the map, press and collar models, marked charge and vent behavior. |
| 1009–1012 | Siphon tactics, interruption, cover checks and ground sockets for banking or raising the stakes. |
| 1013–1016 | Independent settlement stamp, final gear roll, risk tuning, retreat and interruption rules. |
| 1017–1020 | Offline weapon comparisons, updated workshop, UE tests and package checks. |

The round ranges group related work that shares build and verification runs.

## Checks

- The portable wheel harness covered 200,000 editing and fill operations, 2,000 previous-weapon swaps, and 2,180 layout estimates. The editor trial uses the real Forge path and checks the return to Crew with the wheel on and off.
- The trajectory checks exposed a support-hand conflict with the folding grip. The adjusted paths passed a 429-pose pass. Blender checks covered 4,368 moving-part transforms. The attachment solver accepted 44 seats including five earlier receiver models. The studio pairs in the gallery use the same finish and orientation.
- The armory and workshop now use the correct active body for each service gun. Their generated data matched 419,812 source triangles. The selection test checked 54 combinations of complete kits, incomplete kits and classic mode across the 272-weapon and future expanded catalogs.
- The Foundry harness covered 1,728 runs, 1,176,988 frames and 4,762 link challenges. Half of the runs earned payouts and half exercised exclusions. The navigation study covered all 64 districts. In the isolated editor trial the player walked 62.72 m by simulated stick, faced seven links and stopped six. The trial includes controlled spawning and setup for repeatability.
- Reproduce with `python -B Art/IronQA.py`, `python -B Art/PrismSeat.py`, `python -B Rounds/VerifyFoundry.py`, `python -B Rounds/VerifyFoundryMaps.py`, `node Art/arsenal_test.cjs` and `node Art/workshop_test.cjs`. Use `Capture.ps1 -IronworkOnly` for the gameplay and studio sets.

## Design notes

Separate open and confirm inputs and a stable return to the Forge follow [Xbox input guidance](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/107) and [navigation guidance](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/112). The choice to bank a reward or risk a harder phase draws on [Blizzard’s overview of optional wave challenges](https://news.blizzard.com/en-us/article/24119591/slay-endless-demons-in-season-of-the-infernal-hordes). In Fluxfall, the player makes the decision by moving onto a physical socket while the fight continues.


## Release validation

The first run passed 69 of 70 editor scenarios. One test assumed the shotgun had no moving action. The revised test checks Reed’s pump and swaps to a fixed receiver to verify cleanup. Only development test logic changed. All six related scenarios passed on the rebuilt editor. Across both runs all 70 scenarios passed, including a suite with 73 Unreal automation cases and 69 other gameplay scenarios. The endurance run reached wave 17 with 321 kills and four boss victories. A 480-sector survey covered all 64 layouts. Geometry checks covered 661 models and 1,771,870 triangles. Windows checks passed for the launcher, executable, prerequisites, pak hashes and 904 resources. Both save files matched their original hashes. Testing used simulated controls in the editor. No physical gamepad or standalone was used.

