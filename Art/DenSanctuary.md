# Sanctuary | ground companions

Open DenSanctuary.blend in Blender 5.3.1. Solo the Faro, Gasket or Tock collection with Stage left visible. Each part carries its game filename, slot, actor ID and detail tier. Vertex groups select the named pieces of each sculpture. The camera uses a horizontal compositor flip for the game coordinate convention. +X points forward, +Y to the animal's right, Z up, centimeters. Keep the rig floor at Z0. Curves key local parts separately. Frame 1 is the first sample, frame 501 the last at 50 fps.

- Faro's chest latch echoes a warmth lamp. The split scrolls cup the head and lead the ram's plunge. Watch the soft ears under acceleration.
- Gasket has a rotating shoulder fairlead, sprung paired antenna tools, a little grin and six articulated legs in opposing tripods.
- Tock sweeps the ears back in flight. The narrow cheek whips and broad haunches answer the cast, then the long toes and hocks compress on landing.

The study turns in place, walks at 2 seconds, runs near 4, clears a step, winds up at 6.73, releases at 7.5, celebrates and steps onto an offset floor. Bond finish changes at seconds 4 and 8 let you inspect the same trim masks at all three levels. The clip samples an illustrative sequence of inputs through the runtime solver. The game computes fresh transforms for actual movement and ground residuals.

## Rebuild

Work in a source tree including Source/Flux/EscortRig.h. Install Python 3 with NumPy, SciPy and Pillow. The offline native check uses Visual Studio 2022 Build Tools. Put Blender 5.3.1 on PATH or supply its path. From the project root run these commands in order.

~~~powershell
python -B Art/DenFigures.py
.\Art\DenProbe.cmd --bounds
.\Art\DenPreview.cmd --motion
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/DenStudio.py -- --study --render
blender -b -t 1 Art/DenSanctuary.blend --python-exit-code 1 -P Art/DenStudio.py -- --check
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/DenContact.py -- --strict --all
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/DenSeams.py -- --strict
python -B Art/DenCheck.py --portraits
~~~

DenFigures.py is the editable shape source. It writes the .tri exports and GroundParts.inl. Rebuilding the Blender master replaces manual changes, so save a separate copy before sculpting in Blender. DenSamples.z contains the compressed output of DenProbe, sufficient for rendering without the compiler. DenPreview draws CPU depth-tested studies and places the optional motion proof in QA. Its lighting approximates the game. DenStudio renders transparent portraits with Cycles, studio lights and depth. Use --existing in place of rebuilding when running against a loaded master. Revisit the compositor API if upgrading to Blender 6.

The loader expects 12 tokens per triangle, sRGB bytes and three local corners. Preserve the reversed winding for game export. The fixed lamp mask is #FFF0FF, powered light #FF355C and bond trim #FEB668. All other faces have red below 255. Use a dynamic lamp slot only where GroundKinetics::Channel selects it. A missing near or low mesh rejects that rig. Use the same part at both distances. Swap finish via the movement owner's bond-tier rebind. Avoid nonuniform parent scales.
