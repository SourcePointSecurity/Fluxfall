# Progression and animation checks for operators 23 through 48

[Player guide](../Operators48.md) · [Screens](../Previews/Operators48.md)

## Coverage

Run `Flux.Operators48.Progression` and `Flux.Operators48.Geometry` in [OperatorTest.cpp](../Source/Flux/OperatorTest.cpp). Compare all 22 original rows after expanding a profile to 48. Preserve each rank, mode, path and outfit. The 26 additions should start untrained and use 21 unique pieces each, for 546 pieces total.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/OperatorTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxOperators48` to the game launch. Add `-FluxShots` for captures.

Exercise all three modes per new operator. Look for 78 casts, 78 armed follow-ups, 78 pause checks and 26 wall cases. Check that a spent action cannot fire twice and that a style change leaves a running cast intact. The gallery uses the [portrait trial](../Source/Flux/PortraitTrial.cpp) with `-FluxPortraits` in place of `-FluxOperators48`.
