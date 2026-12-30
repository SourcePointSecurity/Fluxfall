# Salt Vow checks

[Player guide](../SaltVow.md) · [Screens](../Previews/SaltVow.md)

## Coverage

Run `Flux.Encounter.SaltVow` from [SaltVowTests.cpp](../Source/Flux/SaltVowTests.cpp). The test compares 5,808 warning and damage samples and 484 joint frames. Use the [pose source](../Source/Flux/SaltVowPose.h) and [asset check](../Art/CheckSaltVow.py) together when changing the weapons or warning timing.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/SaltVowTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxSaltVow -FluxSiege` to the game launch. Add `-FluxShots` for captures.

Check eight duelist seats alongside eight captains, 32 counters and eight reports. Compare an ordinary clear with one after an interrupt. The bonus rises from 7 Alloy and 3 melee XP to 12 Alloy and 8 XP. Change weapons before clearing and verify the XP follows the family worn at arrival. A dry run must grant nothing.
