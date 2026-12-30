# Wildcoast crossing checks

[Player guide](../CoastRun.md) · [Screens](../Previews/CoastRun.md)

## Coverage

Run `Flux.Arena.CoastRun` from [CoastRunTests.cpp](../Source/Flux/CoastRunTests.cpp) alongside `Flux.Arena.Wildcoast`. Compare both map orientations against the [route rules](../Source/Flux/CoastRunRules.h). Test a clean pass in each direction, a start between the stripes, an airborne pass and an exit through the side. Only a clean pass should pay. A longer Haste effect must survive the refresh.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/WildcoastTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=48 -FluxWildcoast` to the game launch. Add `-FluxShots` for captures.

Check both completion lines. CoastRun covers 24 maps including 12 PvE visits, 96 routes and 192 rewards. Wildcoast checks the 72 wells independently. On reload, old stripe components should be unregistered and the new course clock should start at zero. The [asset check](../Art/CoastRunCheck.py) covers mesh, map contrast and regional audio.
