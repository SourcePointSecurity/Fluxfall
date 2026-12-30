# Armorer checks

[Player guide](../Armorer.md) · [Screens](../Previews/Armorer.md)

## Runtime

[Fit and commit](../Source/Flux/ArmorShop.cpp) keeps preview dye, selected cut, ring destination and ranks in a draft. A preview operates on a copy, including displacing an already worn ring. Confirmed commits recompute maximum HP and reload time while preserving the health fraction and remaining reload fraction. A range loan stays local. Inspect the [combat hooks](../Source/Flux/AttireCombat.cpp) and [rules](../Source/Flux/AttireRules.h) for the eight bonus channels and set triggers.

## Verification

- [Attachment bank and joint tests](FieldSuit.md) explain how the Blender data was checked.
- [Equipment automation](../Source/Flux/AttireTest.cpp) covers training, tier upgrades, duplicate ownership and save round trips.
- Run ArmorShopCheck through Verify.ps1. The [Unreal trial](../Source/Flux/ArmorShopTrial.cpp) opens Crew, switches to Armor, tries equipment, turns the rig, tests a purchase, edits training and moves a ring between fingers. It cycles 128 pieces and all 22 operators, then verifies returning to the game.
- The [offline planner](../Previews/Armorer.html) shows the same slot shapes and stat caps. Planning codes do not write to a save.
