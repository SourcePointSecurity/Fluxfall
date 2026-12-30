# Victory Mantle checks

[Player guide](../Mantles.md) · [Screens](../Previews/Mantles.md)

## Coverage

Run the three [Flux.Armor.Mantles tests](../Source/Flux/MantleTests.cpp) for Entitlements, Techniques and Continuity. Check that a simultaneous Rainkite and Starwarden award pays once. Jewelry alone cannot activate a technique. Three worn body pieces enable rank one, while six pieces at level four enable rank two.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/MantleTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxMantles` to the game launch. Add `-FluxShots` for captures.

Check five looks, ten technique activations and nine views. Compare a full sample with the actual armor. Verify the saved item IDs and ranks after switching only the look. Dash and complete a reload for Ignition. Expect one payout, no extension from another opener and no cooldown reset when swapping techniques.
