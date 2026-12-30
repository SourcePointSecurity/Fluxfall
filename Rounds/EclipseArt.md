# Eclipse art delivery, rounds 101–120

The review scene in [EclipseReview.blend](../Art/EclipseReview.blend) reconstructs the shipped triangles. Its [contact sheet](../Art/EclipseReview.png) includes both bosses, the two world props and four complete armory previews. Workbench displays the base colors. Emission, the weapon finishes and the combat effects are applied in Unreal.

## Production log

| Round | Goal | Build | Check |
| --- | --- | --- | --- |
| 101 | Give the flying boss a solar silhouette | Built Eclipse's faceted thorax, five overlapping abdominal segments, swept antennae and a dark disk with 13 rays. | Rendered [Eclipse](../Art/Eclipse.png) from a front three-quarter camera. Body has 2,360 triangles. |
| 102 | Make the wings readable from either side | Constructed separate forewing and hindwing contours with layered amber cells, paired eye markings and metal veins. Each wing uses one 1,408-triangle local mesh. | The first render showed edge diamonds protruding beyond the outer contour. Moved them inward and shortened the lower vein, then rerendered. |
| 103 | Articulate the flying silhouette | Mirrored the negative-side wing about local Y, keyed a double wingbeat over two seconds, added trailing legs and vertical hover. | Loaded the saved scene, sampled opposite wing tips and checked matching heights and mirrored lateral travel on 49 frames. |
| 104 | Show the sun boss's weak point | Built a rotating nine-vane red iris on a gold and carbon mount. Kept the face ahead of the armor. | Five front rays reached the core ahead of both mirrored arms, both legs and the torso. |
| 105 | Build a grounded fortress | Modeled Citadel's stepped pauldrons, exhaust stacks, vented jaw and battlement helmet with a barred blue visor. | Reviewed [Citadel](../Art/Citadel.png). Body has 3,348 triangles. |
| 106 | Give the juggernaut a distinct slam | Built each gauntlet as a telescoping ram, paired lower spikes and a three-by-three array of bright knuckles. | Checked the [striking pose](../Art/Citadel-pose.png) and reconstructed the neutral guard with both copies of the 1,568-triangle arm. |
| 107 | Keep a heavy step grounded | Keyed opposite strides with sole compensation calculated from actual leg vertices. | Evaluated all 49 frames in the reopened file. At least one foot stayed within 0.01 cm of the ground and neither toe crossed below tolerance. |
| 108 | Make Citadel's vulnerable center easy to identify | Added a six-vane ice reactor with ivory trim and a separate spin pivot. | Five forward rays checked face visibility. Confirmed the loop returned to its initial transform. |
| 109 | Give Rook an engineer's profile | Built a hard-shell teal exosuit, visor loupe, shoulder tanks, radio whip and armored breathing filters. | Rendered and inspected [Rook](../Content/Portraits/Rook.png), 672 × 768 pixels. |
| 110 | Give Iris an orbital motif | Built a tapered magenta mask, floating crescent, segmented eye slits and swept shoulder vanes. | Rendered and inspected [Iris](../Content/Portraits/Iris.png), 672 × 768 pixels. |
| 111 | Carry operator identity into first person | Repeated the tower and almond-eye motifs on chest plates, receiver badges and wrist plates. | The broad stock obscured the early badges. Offset the receiver mounts 1.38 cm outward and rechecked the [Breaker view](../Art/Breaker-view.png). |
| 112 | Design a plasma rifle | Built Vortex with three helical waveguides, cyan plasma channel, open sight, sprung side rails and a dual-cell magazine. | Inspected [Vortex](../Art/Vortex-view.png). Barrel reaches X 74 cm. Action moves 5 cm. |
| 113 | Design a heavy shotgun | Built Breaker's triangular three-barrel cluster, shell caddy, ribbed wood pump, piston rods and exposed shells. | Checked 68 cm reach, 7 cm pump travel and the fully assembled 7,364-triangle preview. |
| 114 | Design an identifiable precision railgun | Built Needle with split rails, underbarrel supports, luminous carriage, graduated magazine and a full scope with turrets. | Inspected [Needle](../Art/Needle-view.png). The 98 cm model clears its Z 18 cm aim ray through 6 cm travel. |
| 115 | Build a rotary LMG | Built Cyclone's six rotating barrels about local X, selector wheel, drum and curved brass feed. | Inspected the [rotating assembly](../Art/Cyclone-view.png). All barrel vertices stay inside a 9 cm radius. The muzzle reaches X 82 cm. |
| 116 | Provide editable mechanical timing | Grouped each action and magazine under separate pivots in [Helix.blend](../Art/Helix.blend). Keyed firing, rotation, drop, return and loop closure. | Reopened the file. Checked all four stroke lengths, full 16 cm demonstration magazine drops, travel limits and closed transforms on 49 samples. |
| 117 | Supply a low-cost fire landmark | Modeled a floor-mounted brazier with cage uprights, radial braces and tapered flame geometry. | Confirmed 834 triangles, floor contact and 141 cm height. Flame base is at Z 100 cm. |
| 118 | Supply a communications landmark | Modeled a ten-panel parabolic dish, off-axis support, pivots and feed horn. | Reduced the dish from 1,340 to 1,148 triangles. The first render showed rear ribs passing through the reflector. Moved them aft and confirmed the [revised render](../Art/Signal.png). |
| 119 | Validate the serialized kit | Extended the mesh inventory, gun decomposition, face winding, mechanical travel, prop limits, core rays, portrait and badge checks. Added optional Unity reader coverage for the new exports. | Python passed on 181 active meshes and 391,590 triangles. The standalone C# parser passed on 184 files and 394,526 triangles including three legacy meshes. |
| 120 | Review delivered geometry independently of source objects | Reloaded exported triangles in Blender, rebuilt both six-part bosses, all four guns and both landmarks. Rendered four first-person poses. | Center rays cleared all 22 weapons and eight badges. Fixed the contact sheet's clipped right edge and reviewed the final assembly. |

## Attachment notes

Each boss has a body, two instances of its arm, two of its leg and one core. The torso sits 85 cm above the floor before hover and scale. In torso coordinates, legs mount at (0, ±17, 0), arms at (0, ±36, 53) and the core at (30, 0, 45). Only Eclipse's negative-side wing needs scale (1, −1, 1).

Weapons use `vortex`, `breaker`, `needle` and `cyclone` in model order 18–21. Their `_mag` and `_action` files use weapon-local coordinates. Start both at identity. Recoil slides toward negative X by 5, 7, 6 or 3 cm respectively. Cyclone also rolls around X at Y 0, Z 0. Each `_preview` includes both moving components and omits arms and gloves. The new badges are `rook.tri` and `iris.tri`.

## Reproduction

Use the commands in [Art/README.md](../Art/README.md). The Blender pose checks exercise the source loops. The round-trip checks exercise the exported assets. Neither simulates Unreal gameplay. Unity's optional check compiles the C# parser without opening an editor.
