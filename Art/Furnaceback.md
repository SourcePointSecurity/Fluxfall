# Furnaceback

Open Furnaceback.blend in Blender 5.3.1 for the animated study. Timeline frames 0 to 600 sample the runtime pose solver at 50 Hz. The body stays in place for inspection. The scene keeps both detail levels on the same clock. Inspect the tusk joints and throat tubing during the lift, the barrel at the end of the trunk during the salvo, and the ankle cylinders under braking. In the game, small changes in body roll and a handoff between walk and charge respond to actual travel.

## Editing

The production source for shape and materials is KilnFigures.py. Assemble new ornaments with closed bevel solids, overlap socket caps, and preserve part keys and pivot axes. KilnStudy.png and KilnLOD.png show the registered parts. KilnSamples.z holds native motion samples. One Blender unit represents one centimetre. The runtime points forward along X and right along Y. The studio corrects the image orientation for Unreal. Any sculpting directly in the Blender scene lives there only. Save it separately before regenerating the master.

Change timing in Source/Flux/FurnacebackDrive.h and pose math in FurnacebackBody.h. Keep all six hittable spheres and all three effect origins on that shared path. The dark shroud around each vent and the eye is part of the target. Preserve its projected negative space through the front 70 degree arc. The lamp mask is FF355C, auxiliary FE355C and static light FFF0FF. All other colors are physical sRGB. The game uses tiled surface detail and emissive masks. Cycles uses its own studio lighting and materials.

## Rebuild

Run from the project root with Python 3, NumPy, SciPy, Pillow, Visual Studio 2022 Build Tools and Blender 5.3.1. Include the matching Pursuit.h from the combat package. Use a scratch project for changes since the following write generated files.

```powershell
python -B Art/KilnFigures.py
.\Art\KilnProbe.cmd --bounds
.\Art\KilnPreview.cmd --motion
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/FurnacebackStudio.py -- --study --render
blender -b -t 1 Art/Furnaceback.blend --python-exit-code 1 -P Art/FurnacebackStudio.py -- --check
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/KilnContact.py -- --strict --all
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/KilnSeams.py -- --strict
python -B Art/KilnCheck.py --portraits
blender -b -t 1 Art/Furnaceback.blend --python-exit-code 1 -P Art/KilnMarch.py
```

The final command adds an optional temporary set for a still. The screen tests, intermediate files and animation GIF go in QA. The game needs only Content/Models/furnaceback_*.tri and Content/Portraits/Furnaceback.png together with the compiled code. Keep the art files for future revisions.
