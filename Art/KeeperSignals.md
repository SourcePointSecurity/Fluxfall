# The Last Signal • puzzle receivers

All three puzzle models use the local origin as their pivot with +Z up. The aperture looks down −X so an observer facing +X sees the engraved front. The target center is the origin. Apply yaw for other placements. Keep scale positive. Carillon::Load may remap the sole R255 material to cyan or to the parent puzzle state. The reserved marker is RGB 255,53,92. The centered luminous lens is about 9 cm across with an additional light ring 12 cm across.

| Model | Icon in Content/Portraits | Triangles | Sections | Radius in cm |
| --- | --- | ---: | ---: | ---: |
| signal_bell.tri | SignalBell.png | 2,000 | 6 | 32.11 |
| signal_needle.tri | SignalNeedle.png | 1,868 | 6 | 33.70 |
| signal_wings.tri | SignalWings.png | 1,124 | 5 | 32.61 |

Use the supplied 512 × 512 transparent white PNGs with a tint in the HUD. Their angles match world +X viewing. The cyan areas are cut out to keep the interior of each icon open at reduced size. The three full-color Keeper*.png images are artist checks only.

Run `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/KeeperSignalStage.py -- --render` with AuroraForge.py, AuroraStage.py and their project dependencies in Art. It builds each mesh, checks emitted colors, bounds, face areas and round-trip serialization, saves and reopens KeeperSignals.blend and checks triangle counts before rendering full-color plates and white icons from the same orthographic cameras. The Blender artist collection reflects Y for the UE view. This conversion is already handled in export. Do not bake a second reflection.
