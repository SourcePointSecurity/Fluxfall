# Roost

Nori and Cirrus are rigid, articulated companions. Each gameplay joint drives two mesh objects. Their local origins, colors and moving seams match the exported .tri assets.

## Studio

Open **Roost.blend** in Blender 5.3. The embedded *Start here · Roost* text lists the camera frames. The default view is Nori’s portrait at frame 39. Cirrus opens her wings at frame 45. Both 30 fps performances run from frame 1 to 241.

- Use **Surface** for the close meshes or **Distance** for the lighter set. Toggle the collection in both the viewport and render columns.
- To view Cirrus, disable **Surface / Nori**, enable **Surface / Cirrus** and choose **Cirrus / Portrait** in Scene Properties. Keep both **Pose** collections enabled.
- Each animated child owns its local transform. Its two geometry objects share the same transform. The outer preview root mirrors Y once. Dimensions are in centimetres, with +X forward and +Z up. Pitch raises the nose, positive roll lowers the right wing.
- The prelit eyes and throat share a uniform color within each emission group. The material node reads the object alpha keyed from the flight solver. The optional bond trim appears as bronze in the master. The runtime recolors that inlay at bonds 6 and 12.

## Rebuild

Use the included Python sources as the export masters. Edits made solely inside the saved studio are local to that file. Run these commands from the project root with Blender 5.3.1 on the executable path.

```powershell
blender --background --factory-startup -noaudio --python-exit-code 1 --python Art/Roost/Build.py -- export --out RoostExport
blender --background --factory-startup -noaudio --python-exit-code 1 --python Art/Roost/Build.py -- draft --out RoostDraft --shots Portrait Flight Wind Strike Joy Rear
blender --background --factory-startup -noaudio --python-exit-code 1 --python Art/Roost/Build.py -- final --out RoostStudio --shots Portrait Flight Strike Call
```

The export produces **Models** and **Catalog.json**. Draft and final also render **Portraits** with a clear border. Final writes the compressed studio and 768 × 768 RGBA portraits. Additional named shots are *Front*, *Side*, *Top*, *Low*, *Rest* and *Bank*. Use `--species 3` or `--species 4` to work on a single character.

**Shell.py** defines surface builders and colors. **Nori.py** and **Cirrus.py** construct the articulated shells. **Build.py** triangulates, checks marker colors, emits clockwise local faces and frames each named camera. **Rig.z** is a compressed UTF-8 CSV of the solver samples used to author the animation. Everything required to rebuild the meshes and portraits is in this directory.

After changing **SkyPetMotion.h** or **RoostChecks.h**, rebuild the native sample data before running Blender. In a Visual Studio x64 developer prompt opened at the project root, compile **Sample.cpp** with the Flux source directory on the include path. The executable writes samples to standard output and checks to standard error.

```powershell
cl.exe /nologo /std:c++20 /O2 /EHsc /ISource\Flux Art\Roost\Sample.cpp /Fe:RoostSample.exe
python -c "from pathlib import Path;import subprocess,zlib;d=subprocess.check_output(['RoostSample.exe']);Path('Art/Roost/Rig.z').write_bytes(zlib.compress(d.replace(b'\r',b''),9))"
```

The runtime binds **skypet_nori_** and **skypet_cirrus_** file pairs through EscortMetal. Every near mesh has a matching **_lo** mesh. The dynamic lamp marker is #FF355C, the fixed lamp is #FFF0FF and the changing trim is #FEB668. Reserve other colors starting with 255 for future loader definitions. Both meshes in a pair must agree on the presence of a moving lamp and a shell.
