# Tandem

[Player guide](../Tandem.md) · [Unreal scenes](../Previews/Tandem.md) · [Gauntlet marks](../Art/Triptych.md)

A standard Summit win in one venue opens that venue for a team attempt. One operator has two local partners. Each phase assigns three distinct stations. Completion, timing and the reward are checked against the same signed contract. Missing the gold time leaves the current objective active. A defeat rebinds the team on retry. Each venue retains its record.

## Verification

Flux.Tandem.Stages tests the phase order and credit rules. Verify.ps1 includes TandemCheck, Tandem1Check, Tandem2Check and matching TandemRef0Check, TandemRef1Check and TandemRef2Check runs with the additional station art disabled. Each trial gives a temporary profile enough prior wins to enter Apex. It uses controller input, scripted contact positions and damage to test station assignment, retry, links, cleanup and one-time rewards. TandemMarkCheck covers the three cuffs in both finishes and the exclusions for aiming. Capture.ps1 -TandemOnly records 75 frames.

The Blender masters are Court.blend, TandemFlight.blend and TriptychClock.blend in Art. Use the single-worker scripts TandemChecks.py and TriptychFit.py for the partner and sleeve clearance tests. TriptychRead.py compares the cuff geometry with the exported triangle rows. The trial controllers and scripted encounters are development-only.

