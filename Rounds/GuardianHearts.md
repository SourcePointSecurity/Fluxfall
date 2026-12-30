# Guardian Heart checks

[Player guide](../GuardianHearts.md) · [Screens](../Previews/GuardianHearts.md)

## Coverage

Run `Flux.Expedition.GuardianHeart` against the [mark thresholds](../Source/Flux/GuardianHeartRules.h). The 1,332 award cases check the cap and adjacent ledgers. At 1, 8, 19 and 36 marks verify the new rank for that guardian alone. Save the selected power to memory, load a second character and check that neither ledger changes when the other receives marks.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/GuardianHeartTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxHearts -FluxSiege` to the game launch. Add `-FluxShots` for captures.

Expect three Hearts, six powers, seven input checks and zero profile writes. The wrong bumper must leave the effect idle. One manual press of the matching bumper triggers it once. Check the Ash guard intercept against a regular shot and a boss shot, then confirm a multi-target Chain squall and a Wake step dash.
