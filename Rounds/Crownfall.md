# Crownfall checks

[Player guide](../Crownfall.md) · [Screens](../Previews/Crownfall.md)

## Coverage

Run `Flux.Expedition.Crownfall` from [CrownfallTest.cpp](../Source/Flux/CrownfallTest.cpp). Follow the same lane through six successive Keeps and check that each court appears once. Load a signed run with two [Brass Isles hunts](BrassIsles.md). Both island choices and the promised court must survive the save. Older signatures and scored contracts should remain outside the court schedule.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/CrownfallTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxCrownfall -FluxSiege` to the game launch. Add `-FluxShots` for captures.

Check six routes, twelve gates, twelve warnings, eighteen critical hits, six interrupts and six dodges. Try settling after the Warden falls while an escort lives. Wait for a complete clear before granting the ring. Repeating settlement after loading must preserve the reward and leave the Alloy balance unchanged.
