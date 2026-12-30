# Furnace

[Player guide](../Furnace.md) · [Editor gallery](../Previews/Furnace.md) · [Model construction](../Art/FurnaceFigures.md)

Juno and Cairn append two pilots to the existing roster. Spell indices 6 and 7 extend the prior six schools. Slots and previous crew indices remain stable. The additional layouts preserve the prior 138-plan sequence for an existing cache until that cache is cleared.

Verify.ps1 includes serialized profile tests, two power paths per operator, separate disc and salvo hit credit, spell contact and release timing, and upper and lower pressure bed trials. Capture.ps1 -FurnaceOnly records the two pilots, both new schools, all twelve districts and paired portrait settings. These exercises use editor fixtures and isolated test saves.

For content checks run python -B Art/FurnaceQA.py and python -B Art/GardenQA.py --blender. For the offline planners run node Art/crew_test.cjs, node Art/spellbook_test.cjs, python -B Art/SpellbookBrowser.py and python -B Rounds/AtlasTest.py. Blender sources and the recreation scripts are in Art.
