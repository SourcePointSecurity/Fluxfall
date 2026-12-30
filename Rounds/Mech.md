# Machine crew checks

[Player guide](../Mech.md) · [Screens](../Previews/Mech.md)

## Coverage

Use the [pose and mesh checks](../Art/MechCheck.py) with `--pose` and `--art` in separate passes. Compare the [attack rules](../Source/Flux/MechRules.h) with the [physics bodies](../Source/Flux/MechPhysics.cpp). A trace into contact 3 must reach the iris. Aim away from the iris from the same starting point and confirm a miss. Check the wall and ceiling cases before testing the clear lane.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/MechTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxMech -FluxSiege` to the game launch. Add `-FluxShots` for captures.

Expect five rigs, five wall checks, five interruptions, fifteen released attacks and five deaths. Check that five detached parts move under physics without blocking later shots. Repeat with `-FluxQuietContacts` and expect no detached parts. Compare the approach, third warning, strike and wreck. The warning shape and the lens hit must remain readable with motion reduced.
