# Archipelago checks

[Player guide](../Archipelago.md) · [Screens](../Previews/Archipelago.md)

## Coverage

Run the [Flux.Arsenal.Archipelago tests](../Source/Flux/ArchipelagoTests.cpp) for Catalog, Drops and Migration. Check gun IDs 512 through 559 as six families of eight. Restore a 512-slot checkpoint, confirm the earlier skin, XP, quickbar and presets survive, and verify the migration grants no new finds. The range loan should contain all 1,400 weapons.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/ArchipelagoTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxArchipelago` to the game launch. Add `-FluxShots` for captures.

Check six models and 24 views across receiver, sights, technique and reload. Each family must land a technique hit and spend exactly the reported shot count. Verify Polestar charges after release and Helmsman vents when the trigger lifts. Exit the loan kit and compare discovery counts with the starting profile.
