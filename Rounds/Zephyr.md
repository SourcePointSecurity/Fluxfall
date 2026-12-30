# Zephyr

[Player guide](../Zephyr.md) · [In-game gallery](../Previews/Zephyr.md) · [Field research](ExpeditionDesign.md)

The district selector places twelve upper streets among the earlier 150 layouts. Each group of 162 draws includes every layout once and preserves the relative order of the older cards. Four new rooftops belong to each of three regions. The selector check covers eight draws per seed.

The first offscreen trial checks geometry, landing clearance, upper ramps and thirteen controlled flights. The second places a character at marked takeoff points, jumps using simulated controller and keyboard inputs, then checks XP, alloy, the mana refill, partial recovery and duplicate prevention. It repeats the receipt check on all twelve roofs. See the editable Art/Zephyr.blend.

Capture.ps1 -ZephyrOnly collects 28 frames across 2 offscreen sessions. Verify.ps1 includes ZephyrCheck, GyresCheck and Flux.Arena.Zephyr, Flux.Zephyr.Receipts.

## Survey and map browser

Run `python -B Rounds/Atlas.py Saved/Zephyr/Native` to rebuild the offline map browser from the first visit to every district in a 1,296-sector survey with seed 757. Use `python -B Rounds/AtlasTest.py Saved/Zephyr/Browser Saved/Zephyr/Native` to compare the rendered plans to those coordinates and check keyboard and controller navigation. The engine survey counts 162 layouts and three extra named sites for a total of 165 names. The atlas groups layouts by district.

