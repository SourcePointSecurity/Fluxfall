# High Seas class checks

[Player guide](../HighSeas.md) · [Screens](../Previews/HighSeas.md)

## Class assets and planner

Run these checks at the project root.

```powershell
Rounds\ClassPlanner.cmd --check
python -B Rounds/HighSeasCheck.py
python -B Art/ClassesCinemaTest.py
python -B Art/classes_test.py --media
python -B Rounds/ClassGear.py --check
```

The [native probe](ClassArtProbe.cpp) checks the on-screen prompts against legal presses at one-millisecond intervals. An early reply can charge the finisher, a late reply must show **2 only**, and the final moment of an open window must display at least 0.1 seconds. The rehearsal changes from opener to reply on frame 39, then to finisher on frame 59, counting from zero.

The catalog check compares the manuals and source with the installed 24 crests, 72 glyphs, 24 class pins and 240 sound cues. It also checks that all twelve types of reply and finisher exist in both game and preview code. Inspect the planner through [Classes](../Previews/Classes.html). Select High Seas, then compare a signature and all three paths. Replies and finishers share one cooldown with the opening action.

The [Blender exporter](../Art/HighSeasStudio.py) writes the pins through the wardrobe format. The glyphs use [RailArt](../Source/Flux/RailArt.cpp), which accepts up to three fractional digits per coordinate. A floating-point geometry check alone misses invalid files. Verify channel values, reserved lamp colors and triangle area after rounding. Re-export to an isolated location before comparing all 96 files.

## Rendered replays

Run `Flux.Classes.HighSeas` in Unreal automation. In an isolated development game use `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60` plus one of the options below. Add `-FluxShots` for screenshots.

| Test | Expected coverage |
| --- | --- |
| `-FluxClasses96` | The retained [expansion test](../Source/Flux/VocationExpansionTrial.cpp) exercises 97 signatures and all 72 High Seas chains. It checks restoration of the original profile. |
| `-FluxClasses96 -FluxSequenceViews -FluxSiege` | Inspect a fresh Helmsman preview with eight views. Verify equipment matches, all three input labels, the untrained alternate and the second-press mastery panel. The save must match byte for byte. Expect `SequenceViews complete PASS views=8 beats=3 writes=0`. |
| `-FluxPathCasts` | [All 360 paths](../Source/Flux/VocationCastTrial.cpp) must close naturally. Expect 72 new chains and a byte-for-byte save comparison. |
| `-FluxPathCasts -FluxFirst=288 -FluxTake=72` | Isolate every High Seas path. Inspect the opening, reply and final press, especially when the movement or aim direction changes. |
| `-FluxPathCasts -FluxAllPins` | Exercise all 2,160 trained skills and check each follow-up action. |
| `-FluxPathCasts -FluxForms` | Exercise both alternate forms for each path. |
| `-FluxPathCasts -FluxEchoes` | Exercise five echoes per path. |

Use `python -B Rounds/HighSeasCheck.py --log Expansion.log --automation Automation.log` with the first replay and automation logs. Add `--casts PathCasts.log --shots PathScreens` for the standard 360-action pass at 1280 by 720 in SDR. The checker compares the 72 badge crops and measures bright areas at a single reference frame for each path. Inspect effects in motion separately.

For the other passes, check each separate `PathCasts complete PASS` line, including the cast count and number of chains. Each run uses a borrowed practice profile. The tests do not estimate field combat difficulty.
