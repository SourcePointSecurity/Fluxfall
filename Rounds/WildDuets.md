# Wild Duet checks

[Player guide](../WildDuets.md) · [Screens](../Previews/WildDuets.md)

## Coverage

Run `Flux.Partner.WildDuets` from [WildDuetTests.cpp](../Source/Flux/WildDuetTests.cpp). Compare the [timing rules](../Source/Flux/WildDuetRules.h) with a signature and a trained branch. Another cast must leave the four-second opening unchanged. Let one opening expire, then trigger another and switch pets during the eleven-second recovery.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/WildDuetTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxWildDuets` to the game launch. Add `-FluxShots` for captures.

Check 9,600 class and pet combinations, all ten partners, eleven control steps and both range modes. Place cover between Gasket’s opening hit and the explosion. Check that the blocked blast earns no ammunition. Switch from Nori to Tock before the current returns and confirm that the pending heal and mana refund are lost.
