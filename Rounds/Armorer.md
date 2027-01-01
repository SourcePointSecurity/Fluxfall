# Armorer checks

[Player guide](../Armorer.md) · [Screens](../Previews/Armorer.md)

## Runtime

[Fit and commit](../Source/Flux/ArmorShop.cpp) keeps preview dye, selected cut, ring destination and ranks in a draft. A preview operates on a copy, including displacing an already worn ring. Confirmed commits recompute maximum HP and reload time while preserving the health fraction and remaining reload fraction. A range loan stays local. Inspect the [combat hooks](../Source/Flux/AttireCombat.cpp) and [rules](../Source/Flux/AttireRules.h) for the eight bonus channels and set triggers.

## Verification

- [Attachment bank and joint tests](FieldSuit.md) explain how the Blender data was checked.
- [Equipment automation](../Source/Flux/AttireTest.cpp) covers training, tier upgrades, duplicate ownership and save round trips.
- [Breakshore equipment tests](../Source/Flux/BreakshorePlateTests.cpp) serialize 128-, 256- and 320-item inventories in memory. They verify the original wear bytes and preset words, ownership, dyes, skill trees, a mixed outfit with the 40th ring, and restoration after unequipping a ring. Every possible loot-search stride must cover all 320 entries.
- Run ArmorShopCheck through Verify.ps1. The [Unreal trial](../Source/Flux/ArmorShopTrial.cpp) opens Crew, switches to Armor, tries equipment, turns the rig, tests a purchase, edits training and moves a ring between fingers. It cycles 320 pieces and all 60 operators, then verifies returning to the game.
- [CapeFlight](../Source/Flux/CapeFlightTrial.cpp) exercises the twelve cape powers, held dash timing, primed hits and cloth presentation. Check both the shaded and flat render paths.
- The [offline planner](../Previews/Armorer.html) shows the same slot shapes and stat caps. Planning codes do not write to a save.

## Offline verification

Run these commands from the project root with the local C++20 toolchain and Chromium available. Scratch output stays under `Saved/Release14`.

```powershell
Rounds\CompileArmorer.cmd
python -B Art/BreakshorePlate.py
python -B Art/BreakshorePlateSound.py
python -B Art/FieldSuitCheck.py --compare-motion
python -B Art/FieldSuitFrame.py
python -B Art/FieldSuitLens.py
python -B Art/ArmorerPlanner.py --check
python -B Art/ArmorerPlanner_test.py --views Saved/Release14/Insignia/Views
```

The native checks enumerate 528,000 item, tier, level and skill combinations. The browser replays 384 mixed outfits from that same probe, draws all 320 pieces, and tests ring relocation, hand poses, both code formats, controller reconnects, reduced motion and the software renderer.
