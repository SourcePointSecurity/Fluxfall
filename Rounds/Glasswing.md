# Glasswing encounter checks

[Player guide](../Glasswing.md) · [Screens](../Previews/Glasswing.md)

## Coverage

Run `Flux.Arena.Glasswing` in [GlasswingTrial.cpp](../Source/Flux/GlasswingTrial.cpp). Check the [reinforcement rules](../Source/Flux/GlasswingRules.h) at sectors 6 and 14. An eligible machine must replace one ordinary seat. At 15, 20, 30, 60 and 120 Hz, three warning beats must lead to a single release. A firing lane lost to cover must stay closed for that cast.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/GlasswingTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxGlasswing -FluxSiege` to the game launch. Add `-FluxShots` for captures.

Look for two occupied seats, eight interrupts, two part drops and two completed studies. In each ten-second study, stop one charge with an iris hit, let the next fire and stop the third with body hits. Verify the range awards no part and restores the original profile byte for byte.
