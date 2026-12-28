# High Court â€¢ the three Sovereigns

The encounter names are Sun King, Forgeheart and Oracle. The studio names are Sol, Anvil and Seer. Existing Regalia files in the Art directory belong to earlier weapon work. Everything for these new models starts with HighCourt in Art, reg_ in Content/Models and Regalia in Source/Flux.

## Look at the poses

Open HighCourt.blend in Blender 5.3.1. The saved camera looks across three sets of keyed armor. Each character collection has an animated mesh assembled from the game files and a hidden editable collection of the original formed solids. Disable the animated branch before enabling the editable branch. The grouped solids share vertices within each individual casting. Separate them by loose parts to work on individual pieces. Each actor has a parent and six rigid pieces. Left and right boots share the same mesh. The arm pairs have separate meshes to accommodate the different tools.

The scene plays at 30 frames per second. Frame 34 starts a warning, frame 58 shows the charged stance and frame 59 releases the attack. Frame 74 shows a hit response. The animation follows the pitch, roll, bob and arm equations in Encounter.cpp, with a fixed studio heading for each actor. The keyed approach and recovery are illustrative inputs. Combat uses its existing simulation and timing. Studio lamps and procedural grain let you inspect edges in Blender. In game the characters receive the actual scene lighting and project surface materials.

HighCourtIdle.png and HighCourtStrike.png show the ensemble at rest and during a tell. HighCourtSol.png, HighCourtAnvil.png and HighCourtSeer.png show details of each face, weapon and shoulder.

## Rebuild from a development copy

Use the project root as your working directory. The first command writes the fifteen game meshes. The studio commands read those files and replace the local study outputs. Back up any manual edits first. A change made by hand in Blender must also be applied to the generator to survive regeneration.

    python -B Art/HighCourt.py
    python -B Art/HighCourtQA.py
    blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/HighCourtJoints.py
    blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/HighCourtStudio.py -- full
    blender -b Art/HighCourt.blend -t 1 --python-exit-code 1 -P Art/HighCourtReopen.py
    blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/HighCourtStudio.py -- solo
    python -B Art/HighCourtProbe.py

Use full norender to create the animation and master without rendering. A smaller draft uses the draft option, with armed as a second option for full charge. The geometry generator and QA require Python 3.10 or later. The probe compiles a CPU harness in a temporary directory under Art and writes HighCourtSight.csv. It needs C++20 plus the current project Source/Flux and original Content/Models. Windows testing used Visual Studio 2022 Build Tools, x64. No Blender plug-ins or network assets are needed.

HighCourtForms.py builds the local solids. HighCourt.py assembles and colors them. HighCourtPose.py reproduces the pose inputs. HighCourtPlanes.py detects overlapping finishes. HighCourtQA.py checks counts, coordinates, winding, materials, load bounds and support. HighCourtJoints.py checks connectivity in Blender and samples articulated sockets. HighCourtReopen.py tests the actual file after saving. If topology changes, update the five counts per style in Source/Flux/RegaliaCounts.inl to match body, leg, arm, off, core. Review the loader envelope and existing trial count limits whenever changing the silhouette.

## Authoring contract

Coordinates use centimetres, +X forward, +Y right, +Z upward. The root sits 85 scaled centimetres above ground with the normal gait and flight offsets. Keep all sockets in local frame coordinates.

| Part | X | Y | Z | Function |
| --- | ---: | ---: | ---: | --- |
| leg twice | 0 | -17 and 17 | 0 | Planted foot or vent pod |
| off | 0 | -36 | 53 | Left tool |
| arm | 0 | 36 | 53 | Right tool |
| body | 0 | 0 | 0 | Sternum, head and mantle |
| core | 30 | 0 | 45 | Actual rotating critical target |

Triangles carry three sRGB bytes followed by three XYZ positions. FF355C selects a moving light, FFF0FF the fixed face lights and FF9042 the warm inserts. Keep other red values below 255. The engine assigns the named dye swatch and one metal swatch per operator to M_Lacquer when available. The local tangent tile repeats every 25 cm there and every 61 cm on the remaining enamel. The signal masks rotate with their components. The two arm masks share one parameter, while the chest has its own. Each layer uses the actual surface normal to orient its tangent.

The Sol variant wears an open solar collar with six illuminated bands and opposed ceremonial tools. Anvil has a paired impact shoe and pilot screw with three charge arrows on each return rack. Each head sits on a nine-degree dropped, fifteen-degree outward trunnion so the pilot bore stays clear at oblique camera angles. Seer's seven inward prisms echo the fan of projectiles. The lamps have opposing faces so the warning remains visible when the weapon turns edge-on.

## Reading the probe

Each row of HighCourtSight.csv represents a 1920 by 1080 projection at 94 degrees horizontal field of view. The software depth buffer covers a 680-pixel square centered on the core. Columns report the center ray, visible lit and total core pixels, and the left and right tell mask pixels. Distances are in centimetres and angles in degrees. Values represent opaque geometric coverage before tone mapping, occluding scenery, UI, weapon and postprocessing. Nearby objects outside the crop do not count. The harness exercises the project parser, material grouping, attachment offsets and UV construction with small substitutes for Unreal types. It does not test actual shader compilation, texture transfer or GPU cost.

For engine comparisons, run a disposable nonshipping test twice using seed 757.

    -FluxTrial -FluxRegalia -RenderOffscreen -FluxShots
    -FluxTrial -FluxRegalia -RenderOffscreen -FluxShots -ClassicRegalia

Pair Regalia and ClassicRegalia captures in Saved/Screenshots by their Sun, Forge and Oracle names. Idle, Tell and Cast use the same 13.5 m viewing distance. Cameo turns the actor at 4.53 m and Range checks the charged silhouette at 29.5 m. These are controlled pose captures using the actual spawn and animation paths. They freeze the encounter and hide the HUD, so verify hazard timing separately during combat. A successful run logs Regalia complete PASS and 15 views.

