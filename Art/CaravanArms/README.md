# Caravan weapon cores

Arsenal.blend contains the moving hardpoints, projectiles and effects for Giltspike, Murmur and Cinderwell. Each camera frames one receiver. Play frames 1 to 121 at 30 fps. Frame 65 is the charged pose used for the bench portraits.

Build.py uses the baked production samples in Pose.csv, the original meshes in Cores.py and the material and mesh library in Metal.py. Rebuild the master, fifteen models and three portraits into the local Exports folder with the command below. The input master and game resources are left intact.

    blender --background --factory-startup -noaudio --python-exit-code 1 --python Build.py -- final

Blender 5.3 was used for the master. Replacing final with build skips the portraits. The optional receiver mount solver runs with Python and NumPy from the source project. It reads the existing weapon surfaces and Prism anchors and writes its table to Exports/Source/Flux/CaravanSeats.inl.

    python -B Seats.py

The game's Source/Flux/CaravanPose.h drives the three moving parts on each gun. Both neutral and charged poses keep their original receiver axes and units in centimetres. Signal colours use a red-channel marker in the exported files. CaravanView.cpp restores the display colour before drawing.
