# Brass Isles checks

[Player guide](../BrassIsles.md) · [Screens](../Previews/BrassIsles.md)

## Coverage

Run `Flux.Outrider.BrassIsles` in [IsleTrial.cpp](../Source/Flux/IsleTrial.cpp) and `Flux.Expedition.WeaponFinder` in [IsleTargetTrial.cpp](../Source/Flux/IsleTargetTrial.cpp). Compare the [chart plans](../Source/Flux/IslePlans.h) with each guardian and target. Award a missing gun once, confirm it stays unequipped, save to memory and repeat the claim. The second claim must pay nothing.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/IsleTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxIsles -FluxSiege` to the game launch. Add `-FluxShots` for captures.

Look for all twelve maps, twelve encounters, 36 breaks, 36 releases, twelve awards and six Warden visits. Check the armor family, melee family and three-break magic reward separately. The Warden must end the keep without issuing another island prize.
