# Pressureworks development notes

[Player guide](../Pressureworks.md) · [Rules](../Source/Flux/PressureworksRules.h) · [Physics](../Source/Flux/Pressureworks.cpp) · [Meshes and debris](../Source/Flux/PressureworksArt.cpp)

## Lifecycle

The ordinary district allocates up to three opening machines and three farther machines. Each group uses a seeded permutation and bounded placement attempts, with one try per machine at a time. The placement stream is independent of the profile, arena and loot. A valid site needs connected floor, clearance on four sides, an unobstructed box and distance from other supplies, the player, the opening lane and initial enemies. The first three approaches additionally require a sightline from the operator.

Use the stock supply hit volumes for all firearm families. The weak actor handle distinguishes a machine from an ordinary tank of the same height after array swaps. A trigger removes the volume and records the firing weapon immediately. Damage waits until the next simulation step. The supply owns an intact machine. A broken machine stays with the local encounter until its pieces settle or the sector resets. The district holds no new save data.

## Physics and gameplay

Swept spheres clip the moving piston and reel against world solids. A Prism panel shortens the segment. Only then is each potential body hit evaluated, including a sight check to the body. Each machine remembers up to 16 contact actors. The reel reflects its heading from the wall normal, loses 17% speed and gains 14 base damage per bank. Three returns are possible. The bell waits 220 ms, checks the same deck and visibility, applies chill and pulls inward. No stand-alone enemy credit, loot or progression path is added.

A separate set of up to twelve shoves tracks weak enemy identities. The analytic deceleration curve integrates distance over each time interval. Movement is bounded by the floor, the navigation grid, the operator's capsule and physical sweeps. A true surface normal with more than 240 cm/s of closing speed is required for impact damage. Heavy and scripted units retain their own movement. The rest of the broken machine travels under world gravity, with tangential damping and a normal coefficient of restitution of 0.39. Decorative pieces cannot cause damage. Low-motion and low-flash configurations retain contact timing and visibility of the moving projectile while suppressing decorative trajectories.

## Checks

- Compile [PressureworksProbe.cpp](PressureworksProbe.cpp) as C++20 with assertions enabled. The probe checks 393,216 seeded choices, 370,881 placement coordinates, 46,665 shove cases at 17 frame rates and 160 routing combinations.
- Run `python -B Art/PressureworksCheck.py` to inspect geometry, moving materials and dimensions. In Blender the validator also reopens [Pressureworks.blend](../Art/Pressureworks.blend), checks launch keyframes and samples seven poses per machine. The three machines use 3,400, 4,964 and 5,512 triangles.
- Unreal automation `Flux.Arena.Pressureworks` covers route authorization, body eligibility and movement integration.
- `Verify.ps1 -Only PressureworksCheck` exercises placement in three modes and then moves one registered prop to a controlled firing lane. A physical cover object separates the visible target from a second enemy. The test injects a right-trigger shot, then checks the wall collision, covered enemy, frost pull with reduced motion, banked shot, debris lifetime, protected operator and remaining enemy quota. The isolated test profile receives no persistent changes. With a renderer, `-FluxShots` records six inspection views.

## Melee verification

A nearby machine accepts a strike only when there was no visible enemy in the melee attack's candidate list. The line to the machine must clear both normal scenery and the Prism panel. An aimed strike is limited by current weapon reach plus 28 cm of machine radius, the weapon's swing arc and a 27 degree cone around the reticle. The selected machine is looked up by actor again at contact. Its destruction uses the same deferred application as a firearm hit. A heavy input changes its physical impulse and speed or pull radius. A machine cannot trigger the direct-hit melee mastery and sustain paths.

The standalone check also runs 12,367,872 strike cases over 96 blades and 2,373 launch and displacement combinations. Unreal automation `Flux.Arena.Hammerworks` covers angle, range, throw and distance bounds. `Verify.ps1 -Only HammerworksCheck` sends three real controller actions in each melee layout. It checks enemy priority, a blocked swing and a heavy strike on each machine. The bell target starts 6.95 m away, beyond ordinary bell range. The trial requires unchanged operator health, ammunition, wave size, and no additional melee XP for striking a prop.

## Machine detail and motion

The press gauge, rim markings, frost marks and remaining fittings share the existing four movable parts on each machine. Weathering uses shallow paired cuts along the original triangle normals with a fixed local seed. The exposed signal channels stay separate. Each complete machine remains below 6,000 triangles, with unchanged collision spheres and impulse calculations.

The two-second idle loop reads absolute time. A nonlinear spring winds the jack before its latch catches up. The bell skirt and clapper swing against one another. A flywheel eases through a revolution beneath a rocking hood. Low motion or reduced flash returns all pieces to their neutral transforms. The standalone pressureworks probe verifies 62,856 samples across eight update rates including angles at the loop seam and negative phase offsets. The Blender check reopens the 12 assembled parts and validates the idle and fracture poses along with the original machine bounds.

