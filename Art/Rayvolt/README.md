# Rayvolt

Open Rayvolt.blend in Blender 5.3.1. The scene starts at frame 277, with Storm lifting the wingtips and the vulnerable coil open. Render the selected camera for a transparent 768-pixel portrait. For a comparison shot, choose a camera in Studio and visit the frame number in its name. The start-here text and timeline markers identify the attack and release frames.

## Artwork

The porcelain armour, brushed copper rings, carbon undercarriage and translucent-looking lens use procedural shading. Each moving assembly has a single origin in centimetres. Positive X points forward, positive Z points up, and the preview root reflects Y once. The labelled Mechanism empties carry the same thirty-one joint transforms as the game. Close and Distance both follow the same pivots. Toggle both viewport and render visibility of those collections to compare shells. Turn Current off for distant gameplay, where the lightning is omitted.

The 571 frames at 30 fps include an interrupted charge and an enraged counterattack. The preview holds the actor in place so that the rig can be inspected. The game adds translation, yaw and height. The light rig and local reflected fills are for the studio. Gameplay uses the district lighting and the materials M_Galleria and M_Signal.

## Rebuild

Run these commands from the project root, using the Blender executable on your path. Choose an empty output folder. Export creates the 48 meshes and a hash catalogue. Final adds the keyed master and renders the requested views. Draft is useful for a single pose without saving a master.

~~~powershell
blender --background --factory-startup -noaudio --python-exit-code 1 --python Art/Rayvolt/Build.py -- export --out RayvoltExport
blender --background --factory-startup -noaudio --python-exit-code 1 --python Art/Rayvolt/Build.py -- draft --out RayvoltLook --shots Fork Dive Storm --size 512 --samples 12
blender --background --factory-startup -noaudio --python-exit-code 1 --python Art/Rayvolt/Build.py -- final --out RayvoltStudio --shots Portrait Front Fork Dive Storm Rear Low --threads 4
~~~

Edit Body.py for the keel, crest and tail, Wings.py for the shoulder, sails and stabilizers, Optics.py for the eye and capacitors, and Surface.py for lofts, paints, bevels and face removal. Build.py creates and exports the meshes before posing. Sculpt changes made directly to the saved scene stay in that file. Rebuilding uses the Python sources. Pivot changes also require the matching changes in RayvoltMotion.h and a fresh motion sample.

The game mesh colours reserve FF355C for the primary signal, FE355C for the secondary signal and FFF0FF for a fixed ice highlight. Maintain the same signal channels at both detail levels. The hub, capacitor housing and shutter mesh datablocks are linked across instances. Each material in the studio carries its exported colour as tri_hex. The exporter reverses triangle winding and groups coplanar fans to reduce the prepared vertex budget.

## Motion samples

Rig.z and Arc.z contain compressed numeric tables. Only refresh these when changing the C++ animation. From a Visual Studio x64 developer shell in the project root, build the standalone sampler against RayvoltMotion.h, RayvoltChecks.h and Pursuit.h. The first pass runs the same solver assertions as the development automation test. Each run uses the 571-frame study in RayvoltChecks.h.

~~~powershell
cl.exe /std:c++20 /EHsc /O2 /ISource\Flux Art\Rayvolt\Sample.cpp /Fe:RayvoltSample.exe
python -c "from pathlib import Path; import subprocess,zlib; Path('Art/Rayvolt/Rig.z').write_bytes(zlib.compress(subprocess.check_output(['RayvoltSample.exe']).replace(b'\r',b''),9))"
python -c "from pathlib import Path; import subprocess,zlib; Path('Art/Rayvolt/Arc.z').write_bytes(zlib.compress(subprocess.check_output(['RayvoltSample.exe','--wire']).replace(b'\r',b''),9))"
~~~
