# Melee technique checks

[Player guide](../EdgeArts.md) · [Screens](../Previews/EdgeArts.md)

## Coverage

Run `Flux.Melee.EdgeArts` from [EdgeArtsTests.cpp](../Source/Flux/EdgeArtsTests.cpp) for 288 weapons and 36,864 enabled builds. Verify the equipped family and disabled state after preset recall. For the [offline trainer](../Previews/EdgeArts.html), use `python -B Art/CheckEdgeArts.py --browser` and `node Art/EdgeArtsTrainerTest.js` from the project root. Check both controller navigation and manual steps with reduced motion.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/EdgeArtsTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxEdgeArts` to the game launch. Add `-FluxShots` for captures.

Expect 48 techniques, one guard, one counter, one finisher, 49 paid attacks and 146 ordinary attacks. For the gallery sequence, replace `-FluxEdgeArts` with `-FluxArmature -FluxSiege -ArmatureAllViews`. The [second roster trial](../Source/Flux/ArmatureTrial.cpp) tests 144 weapons. A wall must preserve Drive. A clean strike spends it once, including when a delayed attack follows.
