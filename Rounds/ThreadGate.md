# Thread the Gate development notes

[Player instructions](../ThreadGate.md) · [Combat integration](../Source/Flux/ThreadGate.cpp) · [Rules](../Source/Flux/ThreadGateRules.h)

## Placement

The challenge only runs in a signed, ordinary Expedition district in the active siege. The site waits for a visible enemy between 2.95 and 39 metres away, preferring one near the reticle and a comfortable firing distance. This delay only affects the cosmetic posts. It never delays the wave, the next reinforcement, the Warden, the player's controls or the current contract.

Try the line toward that enemy first. Probe shorter offsets, narrower arches and nearby angles when the lane is occupied. The center must be connected. A three-by-three sample across the lane checks the nav grid and rejects large steps. Visibility rays check the view, the front and back of the arch, and the clear opening. A separate sphere sweep tests each upright. The resulting non-colliding actor is reused for the remainder of the district. Both posts and their lights are removed on the next bind.

If the player leaves the room, moves farther than 17.6 metres away or shifts storey, the gate can redeploy. Each new site starts with the player's current position. Repositioning avoids awarding free movement steps. The crossing test checks the previous-to-current motion segment, rejecting implausible single-frame teleports over 3.4 metres. Closing the map or moving through a doorway leaves progress intact.

## Damage and rewards

FStronghold::Contact observes positive damage against living, visible enemies. No combat attributes are mutated by the gate. An amber opening accepts a clear segment between the player and the enemy's body within the posts and their height. A 160 ms interval prevents shotgun pellets and simultaneous area hits from filling a multi-hit step at once. Blue checks the player’s own passage. The gate deliberately keeps the central view clear, using color, moving dials, folded wings, HUD words and distinct audio for state.

The bit mask records exactly which waves were completed. It survives a relocation and expires on the next sector bind. An optional challenge can be skipped at any time. The settlement runs on a successful, ordinary district clear before Advance. The award increases the existing Bench spring balance, caps it at MaxParts, and does not touch saves separately. Repeated settlement returns zero. Practice, range, replay, automation, protected profiles and loan gear never receive springs.

## Checks

- Build [ThreadGateProbe.cpp](ThreadGateProbe.cpp) as C++20 with assertions enabled. The native probe exercises 192 eligibility combinations, 1,024 possible reward runs, 185,709 aperture intersections and 90 movement sequences.
- `python -B Art/ThreadGateCheck.py` validates syntax, swatches, all four game meshes and their 7,568 total rendered triangles. Running the validator with Blender also reopens [ThreadGate.blend](../Art/ThreadGate.blend) and checks both motor and fan loops. The optional Blender script argument `--render` renders an inspection view.
- Unreal automation `Flux.Arena.ThreadGate` covers the three wave patterns, missed gates, settlement caps, exclusions and crossings.
- `Verify.ps1 -Only ThreadGateCheck` uses a temporary test profile. The replay signs Discovery and Mastery with gamepad buttons, tracks a target, fires using an injected right trigger and crosses using the left stick. It checks that both routes grant zero permanent springs during a replay. Add `-FluxShots` and a renderer in an isolated editor run for six gameplay views.

