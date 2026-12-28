# Moonsail observatory

This Blender 5.3 studio contains the animated instrument pair, city, fractured moon, bird charts and drifting debris. The clock runs for 325 frames at 30 fps. Frames 127 and 199 show the two coronal arcs. Frame 205 is the overview. Cameras 1, 9 and 10 use representative entry, strafe and approach positions.

Open Skyline.blend and use the timeline markers. The fourth collection is a simple studio floor and low wall for checking the silhouette. The game supplies its own Celestial Loom. The studio uses a sky gradient in place of the live cloud dome. The gameplay camera mirror on the root applies to the studio view only. Mesh data are in unmirrored centimetres, X forward and Z up.

## Rebuilding

Run these commands from a disposable output folder with Blender 5.3 on the path. Supply the absolute path to Build.py if the art folder lives elsewhere.

~~~powershell
blender --background --factory-startup -noaudio --python-exit-code 1 --python .\Art\Skyline\Build.py -- export --out .\SkylineExport
blender --background --factory-startup -noaudio --python-exit-code 1 --python .\Art\Skyline\Build.py -- final --out .\SkylineStudio --shots Current Solar Instrument Overview Moon
~~~

The first command writes six model files and Catalog.json. Each face is one RGB triplet followed by three positions ordered for the game loader. The second command also writes the Blender master and studio views. Use draft for quicker reviews. Adding --quiet removes the moving hands, distant towers, charts, drifting flecks and lightning for comparison. No editor process or external art assets are required.

Craft.py defines the component surfaces. Instruments.py supplies the brass and porcelain structures. Heavens.py supplies the lunar contours, torches, star charts and fragments. Studio.py supplies the unexported preview floor and the two additive solar loops. Pose.csv records the runtime clock every three frames. Arc.csv contains the original vertices and UVs of the single procedural lightning mesh built directly by SkylineArc.h in game. Both CSV tables were sampled from the native code.
