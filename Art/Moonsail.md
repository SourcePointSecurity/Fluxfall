# Moonsail • the lunar survey crane

Moonsail conducts the Night Court with a survey arm on port and a six-barrel telescope to starboard. Its luminous breast is a fixed target even as the shell banks. The left or right pair of flight panels lifts to identify an aimed cast. For the rain attack both scopes tilt up and one turns white hot. A toll attack opens both sails around the breast. On an interrupt the affected optics extinguish, the neck bows and one wing slackens. A gold-embroidered vermilion pennant unrolls below each inner panel at the two health thresholds.

## Open the study

Open Moonsail.blend with Blender 5.3.1. The first visible collection contains the detailed 29-part assembly. The alternate collection reuses its motion on a second topology. Switch both viewport and render visibility between the collections to compare. Never enable both for a final render. Each piece is a separate object. Named vertex groups select its constituent plates and hardware. All the materials and keyframes are local. No external texture files or automatic scripts are necessary.

Play frames 1–865 at 50 frames per second. Timeline markers identify emergence, a normal hit, three attack cycles, the two phase changes, interruption and the final fold. The moving plate colors are keyed too. The art demo compresses encounter pacing and exercises both turns. It does not set in-game timing. The portrait camera is an orthographic still framing of frame 662. Reframe for other poses. The final compositor mirrors horizontal camera handedness, so looking at the bird from ahead places its port instrument on the viewer’s right, as in Unreal. This affects final renders only.

## Rebuild from source

The scripts expect sibling Art, Content and Source directories in the project. Work in a copy. Hand edits to the Blender model are for studies. To preserve geometry in subsequent game exports, edit Moonsail.py. The game reads .tri files and never executes Blender or Python.

Use a system Python 3 environment with NumPy, SciPy and Pillow. The native probe assumes VS 2022 Build Tools in the default Windows location. From the project root, run the following.

```powershell
$blender = "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe"
python -B Art/Moonsail.py
.\Art\MoonsailProbe.cmd --bounds
python -B Art/MoonsailCheck.py
& $blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/MoonsailStudio.py -- --study --render
& $blender -b -t 1 Art/Moonsail.blend --python-exit-code 1 -P Art/MoonsailStudio.py -- --check
& $blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/MoonsailContact.py -- --strict
& $blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/MoonsailSeams.py -- --strict
python -B Art/MoonsailStudy.py
python -B Art/MoonsailMotion.py
```

* Moonsail.py rewrites 46 meshes under Content/Models and one generated manifest under Source/Flux. Change only the generator to adjust a shape or its pivot. Preserve closed winding and the two signal colors.
* MoonsailProbe.cmd compiles the freestanding C++ study in QA with the actual pose header. It regenerates Art/MoonsailSamples.z. With --bounds, SciPy derives the extreme points of the convex hull of each pair of local meshes. The C++ test transforms those same points through all its samples. The supplied motion cache also lets the art tools run without a compiler.
* MoonsailCheck.py compares the game bytes, winding, independent closed pieces, signal masks, names, budgets and cached sockets. MoonsailStudio.py creates the editable master. --study writes eight inspection views into QA. --render writes the square RGBA portrait. --check on a reopened scene verifies mesh coordinates, palette labels and sampled matrices against the exported models and native motion. The compositor targets Blender 5.3. For Blender 6 the Scene compositing node group API may require migration.
* MoonsailContact.py uses Blender triangle BVHs to check physical contact and designated forbidden intersections, then casts first-surface rays from height 166 cm to each control point. Each ray must first touch the intended lens component, including the brass frame over the lit glass. The additional 320 cm and 55° tests allow the breast to hide the distant inactive instrument. They reject pennant occlusion and any loss of the active target. The separate seam test flags potentially detached small details. Mechanical meshes intentionally overlap around pivots.
* MoonsailStudy.py writes the static overview and distance sheets beside the scripts. MoonsailMotion.py writes a silent 173-frame looping clip in QA. Those CPU previews use approximate projection and depth ordering, without the game’s effects, lighting or postprocess.

## Rig and materials

All coordinates are centimeters, with +X forward, +Y right, +Z up. All local scales stay positive. MoonsailDrive.h produces one complete pose. It takes normalized approach, collapse, charge, recoil, flinch and stagger, two directional travel inputs and the independently eased banner deployment. The two telescopes use their own lengths and angles. Input phase and action advance in the fight code. The procedural animation never chooses a cast or enemy target.

| Slot | Joint or function | Contact radius |
|---|---|---|
| 0 | Body 1, breast at (63, 0, 220) during combat | 37 cm |
| 1 | Body 17, single scope, local −Y | 34 cm |
| 2 | Body 18, multi-lens scope, local +Y | 34 cm |
| 3 | Keel | 77 cm |
| 4 | Head | 40 cm |
| 5 | Neck | 35 cm |

Tip side 0 or 1 is 22 cm along the matching optic's current local +X axis. The muzzle and lens share the same transform as the contact. The prepared meshes have no independent navigation or collision.

All painted triangles share M_Galleria and 54.55 cm UV tiling. RGB #FFF0FF marks fixed apricot highlights. #FF355C selects a separate M_Signal channel. Six independently dimmed lamps drive the breast, each optic, each pair of wing panels and the crown. The optional pooled particles and flares respond to user effects and flash settings. Removing those accents never changes physical target placement.

One actor uses 29 mesh components and 37 **visible** sections per tier, with 33,424 visible triangles near and 5,096 far. Both tiers reside in the same components. Beyond 27.6 m the near sections hide and dynamic shadows disable. The detailed tier returns inside 22.6 m. The first bind caches parsed buffers for 46 distinct pieces. No part is rebuilt per frame.

In-game validation belongs to the nonshipping Flux.Moonsail.Matrices automation and the isolated -FluxMoonsailVisual trial in MoonsailVisualTrial.cpp. The trial requires the Aviary encounter. It inspects registration, tier changes, world sockets, visible materials, destruction and replacement on a temporary actor. The gameplay trial is separate.
