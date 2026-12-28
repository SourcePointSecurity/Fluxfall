# Caravan sentries

Open CaravanGuard.blend in Blender 5.3. Each sentry has a scene named after it. The starting camera is the Hunt portrait. Far detail lives in a second collection. Toggle both the viewport and render visibility of the two collections to compare them. Each part is a rigid mesh with named vertex groups for its fabricated pieces, and shares its geometry with mirrored positions when the shape allows that. The 385 frames at 60 Hz include watch, travel, impact, windup, release, a second attempt cut short by an interrupt, and recovery. Timeline markers identify the main beats.

The source of truth for game geometry is CaravanGuard.py. It builds the same mechanical parts for Blender and for the game's triangle reader. To keep the outputs in sync, put edits to part geometry in this script and edits to motion in Source/Flux/CaravanDrive.h. Saving over the Blender scene alone does not change gameplay. Rebuilding replaces the generated scene, samples, models, manifest and images. Work in a copy if you have unsaved art changes.

## Rebuild

From a project root with Art, Source and Content, use Python 3 with NumPy and Pillow, MSVC 2022 Build Tools for the native probe, and Blender 5.3.1. Supply the local Blender executable in place of blender if needed. The studio can read the included compressed native samples directly if no animation math changed. The native probe writes its executable and trace to QA under that root.

```powershell
python -B Art/CaravanGuard.py
.\Art\CaravanProbe.cmd
python -B Art/CaravanStudy.py
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/CaravanStudio.py -- --render
blender -b -t 1 Art/CaravanGuard.blend --python-exit-code 1 -P Art/CaravanStudio.py -- --check
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/CaravanContact.py -- --strict
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/CaravanSeams.py -- --strict
python -B Art/CaravanCheck.py --portraits
```

To review silhouettes quickly, use CaravanStudy.png. Columns show observation, locomotion, charge, release and interrupt. CaravanRange.png compares near and far geometry as adjacent pairs at 20 m, 94° horizontal FOV and 1920 physical pixels. Each half shows rest and charge. The dark half approximates a dim district. These are software projections from the exported data. Lighting and depth sorting differ from Unreal. The portraits are 640×640 transparent CPU Cycles renders. Camera lights provide a rim, a cool underside and highlights along enamel and brass. There is no baked card border.

## Role and animation

| Kind | Host | Signal | Tool pair | Near / far triangles | Visible sections |
| --- | --- | --- | --- | --- | --- |
| 1 Tollhorn | 7 | Round amber seal above snout | Hydraulic front hooves, open horns | 13,756 / 1,852 | 20 |
| 2 Waxwing | 3 | Lilac diamond between antennae | Crossed flying pennants with twin discharge tips | 7,912 / 1,108 | 17 |
| 3 Caskguard | 9 | Hexagonal gold iris above honeycomb | Telescoping, spring-loaded howitzers | 12,228 / 1,332 | 17 |

Coordinates use centimeters with +X forward and +Z up. A sentry's origin is B.At(0). The host supplies position, lift and uniform scale. The eye gimbal stays near (20,0,164) and is the precision target. The chest reel, honeycomb and purge nozzles are mechanical detail. The local seal is component 2. A pair of dynamic materials controls the eye and tools independently. Static inlays use RGB 255 240 255. Moving signal paint uses 255 53 92. Remaining swatches are sRGB mapped to the project's linear vertex colors. The hardware tile repeats every 37.5 cm.

Each tool responds to normalized tell progress. Tollhorn lowers its head and raises its horn tips. The hooves rise sharply at 49–94% and strike nearly together, with the pressure ports above the toe tread. Waxwing moves the two spars to staggered angles, crosses the forewings by 76%, and opens the two launch paths before release. Caskguard compresses its suspension and presents a raised pair of charged chambers, then pulls the pistons in and winds the collars out. The 0.34 s strike follows the movement code's clock. The staggered 0.95 s recovery cuts the tool signals, splays or drops the equipment and leaves the eye visible. No gameplay timer is advanced by the art.

## Checks and limits

CaravanContact checks that every sampled part touches the assembly and tests first surfaces on rays to the center seal. It also checks the folding blades against one another. Shafts slide through sleeves, pivots overlap their housings and secondary mounts may pass slightly into nearby trim during compression. The seam probe is a heuristic for stray ornaments. These checks are not physics simulation. Shots, movement and cover use host volumes. Aerial bounds may extend slightly below the local pivot with the 85 cm flight lift.

The stand-alone probe tests the math. The Blender reopen test compares exported vertex positions, swatches and transform matrices. The offline bounds test checks distances to posed part boxes. For the game path use the nonshipping Flux.CaravanArt.Matrices automation and the dedicated -FluxTrial -FluxCaravanArt -RenderOffscreen -FluxShots comparison. The screenshot trial uses recruitment overrides 111, 112 and 113 and exercises both sides of the LOD hysteresis. Confirm colors and lens contrast under the game's own post-processing.
