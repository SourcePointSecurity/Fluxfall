# The late field bosses

[Player guide](../WakeEngines.md) · [Rules](../Source/Flux/WakeEngineRules.h) · [Flight simulation](../Source/Flux/WakeEngines.cpp) · [Runtime pose](../Source/Flux/WakeEngineArt.cpp) · [Settlement](../Source/Flux/ConvoyLedger.cpp)

## Scheduling and combat

Starting with sector 18, each fourth Expedition sector and each third Swarm sector can visit Chainwright or Cinder Heron. The route seed selects the first boss and the visit number alternates the pair without spending a profile roll. Wave six or surge one admits one eligible reinforcement between the opening five rolls and final four positions. The two other field boss schedules, Keep, surge finale, escorts and named specialists are independent. The original sector and the active contract or Swarm run are rechecked before settlement. The death flag alone cannot pay a reward.

The attack has a warning followed by an independent flight interval. A stun can cancel the warning. Once released, a payload keeps its trajectory even if the attacker is stunned. The health band is sampled once per warning. The moving core owns one critical volume. The twelve other samples follow body parts. A completed flight, lethal hit or retry retires the attack. In the last two stages the crane pulls back on an arc and the bird releases additional seeds. Each seed owns a separate release time, path, sight test and pressure accumulator.

The anchor uses a swept sphere, once-per-leg player contact and a return path that can collide with cover. The chain itself is decorative. A melee attack tests range and facing at the animation's impact frame, with sight and Prism checks. A successful parry takes priority over striking an environmental machine. Trigger input can counter either boss in every melee layout. A seed trajectory measures ceiling clearance then sweeps along its arc. A hit on scenery removes that seed. Only seeds reaching a valid surface can leave an area attack.

A cleared attack with at least one successful counter grants a single 2.86 second opening and 1.37 damage multiplier. The live receipt records the first and second counters separately. A second seed intercepted during one clutch qualifies. The shared convoy ledger clamps Alloy, spring stock, blade mastery, pet growth and both spell slots independently and reports actual changes. No new persistent profile fields are required.

## Assets and tests

- [WakeEngines.py](../Art/WakeEngines.py) creates 35 unique meshes. [WakeEngines.blend](../Art/WakeEngines.blend) contains the two 240-frame actions. The 35-part crane uses 17,544 triangles and the 35-part bird uses 17,590. The runtime rigs track clearance above and to each side before unfolding.
- [WakeEnginesCheck.py](../Art/WakeEnginesCheck.py) validates the compact triangle format, color groups and lamp channels. Running it under Blender checks 25 poses per rig including travel and loop closure. Adding `-- --render` saves a comparison view.
- Build [WakeEnginesProbe.cpp](WakeEnginesProbe.cpp) with C++20 and assertions enabled. It checks 6,291,456 routes, 1,218,560 appointments, 3,655,680 settlement cases, 63,168 flights and 2,433,600 blade and layout combinations.
- Unreal automation `Flux.Arena.WakeEngines` checks appointment isolation, pressure resets and parry direction. `Flux.Arena.WakeLedger` uses a memory-only checkpoint backend to exercise both modes and both reward tiers with each pet or no pet. It checks an invalid ticket, an incomplete run, replay suppression and a synthetic save reload.
- `Verify.ps1 -Only WakeEnginesCheck` uses a transient profile. It recruits both machines on sector 18, verifies the original boss ticket and runs all six stages. Right-trigger shots intercept an anchor and two fire seeds. A right-shoulder parry uses layout 2. The second stage lets attacks through. A final cast into a box introduced after release checks dynamic cover. Optional `-FluxShots` captures twelve views.

