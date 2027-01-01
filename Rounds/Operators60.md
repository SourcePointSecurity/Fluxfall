# Signal Crew checks

[Player guide](../Operators60.md) · [Screens](../Previews/Operators60.md)

## Models and recordings

Run these checks from the project root. The Blender command expects a local Blender executable on the search path.

```powershell
python -B Rounds/Operators60Check.py
blender -b Art/Operators60.blend -t 3 --python-exit-code 1 --python Rounds/Operators60MotionCheck.py
python -B Rounds/OperatorContrast.py
node Art/crew_test.cjs
```

The last twelve pilots each have 21 rigid components. Check that every portrait, fitted head, moving piece and personal sound maps to the correct pilot. The motion pass samples 3,672 joint positions across these rigs. The contrast check samples all 1,008 frames of their in-game recordings. Inspect flagged frames at normal playback size. Screen coverage alone cannot predict comfort.

### Inspect an isolated retake

After recording the range 48 through 59 with [PilotRoll](PilotRoll.py), use the folder containing `Editor.log` and `Saved/Reels` for this check.

```powershell
python -B Rounds/Operators60Check.py --roll PATH_TO_ROLL_DIRECTORY
```

The check pairs each cast and contact report with its 84 decoded frames. It prints three candidate frames per pilot, numbered from zero at 18 frames per second. Review the windup, the moment of impact and the transition back to the rifle. A piece of scenery can share a pilot's color, so always confirm the selected frame by eye. Check that the cue moves with the attack, its shape identifies the power and the opponent remains readable at the center of aim.

For a single retake, set both PilotRoll bounds to the same pilot ID and add `--retake ID` to the check. It will reject missing, repeated or extra recordings. Run the full contrast check again after installing the retake.

## Profiles, casts and button presses

Use the Unreal automation group `Flux.Operators48`. Its historical name is shared by [profile and geometry checks](../Source/Flux/OperatorTest.cpp) and [Signal Crew checks](../Source/Flux/OperatorSignalTests.cpp). Keep the first 48 IDs and their existing training, mode, outfit and path choices intact. Each new row should start untrained. Save and reload a fully populated 60-pilot profile.

For the [operator replay](../Source/Flux/OperatorTrial.cpp), use an isolated development game with `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxOperators48 -FluxShots`. The replay covers tiles 23 through 60 in three modes apiece. Expect 38 wall cases, 114 casts, 114 armed follow-ups, 114 actions and 114 pause checks. Inspect the completion log for a failure before accepting the totals.

Replace `-FluxOperators48` with `-FluxPortraits` to inspect the [hangar](../Source/Flux/PortraitTrial.cpp). Check that tiles 49 and 60 and their upgrade text fit, their previews do not change the active save, and **LT / J** opens the selected pilot's movie. Return to a pilot from the first row and check that the previous model is gone.
