# Break a captain's signal checks

[Player guide](../Captains.md) · [Screens](../Previews/Captains.md)

## Admission and counters

[StandardRules.h](../Source/Flux/StandardRules.h) chooses waves and rotates three roles deterministically. [Standard.cpp](../Source/Flux/Standard.cpp) promotes a living infantry seat once per eligible wave, never an extra boss or objective. Two noncolliding meshes are attached to the existing actor. The marker and payload both use the committed aim. Stagger or a matching effect breaks a signal during its warning. Critical damage both pierces nearby cover and interrupts the leader.

## Timing and safety

An arriving captain can raise the panels after 0.21 seconds, inside 25.9 m with a forward bearing above 0.62. A clear line of sight is required. The complete warning always plays before a successful release. An extended entry grace delays the start. A rear arrival cannot signal while it is still classified as rear. A captain cannot start a jump or sidestep while charging.

Rear arrivals keep their normal infantry role so the next eligible soldier in the wave can carry a signal. The Ward trial verifies a shared guard, a solo guard, critical bypass and shield expiry before testing its two interrupts. The opening pilot reports each defeat separately. Each warning must end with a successful cast, an interrupt, a cancelled attack or a defeat during windup. The release checker rejects missing outcomes and a set of opening runs with no warnings. A player can defeat every captain before its payload lands.

## Repeatable test

Run CaptainCheck through Verify.ps1. [StandardTrial](../Source/Flux/StandardTrial.cpp) uses a disposable two-unit lane and checks the three telegraphs, visibility, folded panels, payloads, weak points, six interrupts and all three pairs of gear rolls. Check the live counts at the release tick because marks from the preceding wave can expire while the next effect winds up. The [HarborRun input replay](../Source/Flux/HarborRun.cpp) also counts real admissions and defeats on all three first districts.
