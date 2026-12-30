# Convoy Giants development notes

[Player guide](../ConvoyGiants.md) · [Eligibility and attacks](../Source/Flux/ConvoyGiants.cpp) · [Rules](../Source/Flux/ConvoyGiantRules.h) · [Rig](../Source/Flux/ConvoyGiantArt.cpp)

## Appointments and accounting

Expedition checks an ordinary signed district on the seventh reinforcement wave at sector 2 and 5 + 4n. Swarm checks surge two at district 2 and 5 + 3n. The seed and mode choose the first machine. The visit index alternates later appointments with no random draw. The first eligible stock arrival after the first four and before the last three in that wave or surge can host a giant. An appointment can be skipped if that quota has no eligible slot. An explicit override, specialist or variant always wins. The encounter does not add an enemy or change the final boss, escort count, siege quota or campaign checkpoint.

ThunderRun defers a new pursuit until the current giant is down. The normal Swarm queue can keep moving during the encounter. Seed 757 in the controller trial checks that the second-surge hunt still materializes afterward.

A giant has three health bands with no damage cap. A tell locks its band and projected markers to the player’s current deck. Collision queries reject obstructed rays, unsupported floor transitions and cross-room positions. The hammer gap is decorative and deals no damage. A broken ferry attack leaves a smaller center zone. Breaking the ray cancels every target. Repeated criticals or sustained positive damage can interrupt new windups, with a multiplier for a mark or elemental status. Stunning an undamaged giant ends the attack but does not credit a break.

Only one bit per starting band counts. The second distinct bit unlocks the improved amount. The existing district clear performs a single capped settlement before moving to the next sector. A defeat loses pending break credits. Practice, protected saves, loans, replay and test profiles have no payout. Other per-kill rewards use their ordinary rules.

## Verification

- Compile [ConvoyGiantsProbe.cpp](ConvoyGiantsProbe.cpp) as C++20 with assertions enabled. The native probe checks 2,611,200 route combinations, 507,904 single-payment cases and 16,524 breaks at nine update rates. It also checks release multiplicity, decline after payment, rejection of negative damage, blast timing and clearance of the marked gap.
- Run `python -B Art/ConvoyGiantsCheck.py` for the runtime meshes. The 24 files include both attack marker patterns and the gap. Body parts render 23,524 triangles on the Coal Ferry and 15,936 on the Storm Ray. In headless Blender, the same validator reopens [ConvoyGiants.blend](../Art/ConvoyGiants.blend), checks all 42 animated components and samples seven poses in each loop. Use `-- --render` after the Blender script for an inspection render.
- Unreal automation `Flux.Arena.ConvoyGiants` tests the rotation, valid claim, refused replay, repeated break and release paths.
- The transient game trial uses `-FluxTrial -FluxConvoyGiants -FluxSiege -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60`. It tests the first visit in both modes, real spawn accounting and actor components, right-trigger fire into a moving aperture, the exposed damage multiplier, a second band interruption, a live third stage release, final boss preservation and refusal of test-profile rewards. Add `-FluxShots` with a renderer for six inspection scenes. The trial does not write to the player profile.

