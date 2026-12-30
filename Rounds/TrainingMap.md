# Training Map checks

[Player guide](../TrainingMap.md) · [Screens](../Previews/TrainingMap.md)

## Coverage

Run `Flux.Builds.TrainingMapLogic` in [TrainingMapTests.cpp](../Source/Flux/TrainingMapTests.cpp). Compare [board and pin rules](../Source/Flux/TrainingMapRules.h) with the First steps, Spend now and Milestones filters. A pin belongs to an exact subject and goal. Switching weapons must leave the first goal attached to the original gun.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/TrainingMapTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxTrainingMap` to the game launch. Add `-FluxShots` for captures.

Visit all 29 loadout rows and check eight views with zero disk writes. Pin the starter gun, switch the loadout, locate the Off kit entry and open its collection. Reach the original goal and confirm it stays pinned until cleared. Closing the map must leave ammo unchanged and firing idle.
