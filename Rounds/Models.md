# Blender model expansion

## Implementation plan and technique

I used Blender parent objects as local pivots so armor, sensors and lights inherit each rigid part’s movement. This follows the object hierarchy in [Blender’s parenting guide](https://docs.blender.org/manual/en/5.0/scene_layout/object/editing/parent.html). The exporter keeps the mesh coordinates local and reverses the triangle order for Unreal’s left-handed, X-forward, Z-up frame. [Epic’s guide to coordinate spaces](https://dev.epicgames.com/documentation/en-us/unreal-engine/coordinate-system-and-spaces-in-unreal-engine)

| Round | Plan | Acceptance test |
| --- | --- | --- |
| 6 | Build four readable threats with contrasting silhouettes and unique arm shapes. | Inspect a lineup, verify all four parts per design and check foot contact on grounded enemies. |
| 7 | Frame four boss weak points with contrasting armor. | Inspect each front view and check a clear line of sight to each core. |
| 8 | Build six weapon families with replaceable ammunition and the shared glove poses. | Verify muzzle coordinates, magazine separation and reticle clearance. |
| 9 | Animate local pivots, add selectable hero emblems and review the whole set. | Sample animation transforms, render previews and validate all exported geometry. |

## Round 6 · Vanguard

I built a shield Warden, a flying missile Hornet, a paired-scythe Reaper and a healing Medic. Each has a local pivot for the red weak point at (30, 0, 45) relative to its hips. I narrowed the scythes after the first preview showed them crossing in front of the target.

I rendered [the four enemies](../Art/Vanguard.png) in Blender 5.3 and ran `python Art/validate.py`. All 53 active meshes passed, including the 16 additions. Five front-facing rays per design reached the visible core. Grounded feet meet the floor.

## Round 7 · Sovereigns

I built four distinct boss silhouettes. Kraken has coiled tentacles, Pharaoh carries twin sun scepters, Forge has paired cone drills and an exhaust bank, and Oracle floats in concentric rings. Each chest has a red rotating target with three high-contrast tabs. Its local origin matches the previous round, but the red disk has a larger surround.

I inspected [the boss lineup](../Art/Sovereigns.png) and tested all 69 game meshes. The visibility tests covered 40 front-facing rays across eight designs at rest. The checks do not assert visibility at extreme angles or during every attack pose.

## Round 8 · Foundry

I built a six-chamber revolver, a drum-fed scattergun, a long coil rifle, a six-barrel rotary cannon, a short angled-magazine SMG and a split-shroud pulse rifle. Each weapon has a separate ammunition unit and a fixed first-person hand pose. I exported a second, glove-free preview including the magazine for each of the 13 weapon families.

I reviewed [the new armory](../Art/Foundry.png). All 94 current meshes passed validation. The script verifies the 13 barrel lengths within 2 mm, checks each preview against its body and magazine, rejects magazines also baked into a body, and checks the six new sight heights against stationary aim offsets.

## Round 9 · Motion and visual detail

I added V-shaped gold rank markers, mechanical rods, banded scepters, ringed stabilizers and extra armor hardware. Each new enemy scene has a 48-frame demonstration loop at 24 fps. Limb roots and cores move independently. The grounded rigs compensate for sole height. Their geometry exports in a neutral pose and the Unreal game controls movement independently.

I designed [Vega, Moss and Lux](../Art/Operators.png) with matching first-person wrist and receiver insignia. Separate Blender renders are available for [Vega](../Art/Vega.png), [Moss](../Art/Moss.png) and [Lux](../Art/Lux.png).

I reviewed [Vanguard in motion](../Art/Vanguard-pose.png) and [the boss pose](../Art/Sovereigns-pose.png). The generator sampled five frames per rig to check core rotation and location, limb motion and grounded foot height. All eight rigs passed. The final geometry test passed for 97 active meshes and 211,192 triangles across the individual files, including armory previews. The three legacy Sentinel parts remain outside this count.
