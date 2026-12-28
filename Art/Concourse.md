# Concourse art

These are original workshop reliefs for Fluxfall. The dispatchers have a brass rangefinder, mechanics have three hydraulic presses, the clinic has a trauma case and serum columns, growers tend vials and a fern, and the flooded archive keeps its bound records above the tide. The numbers identify trades, as distinct from the building address and the HUD route number.

The library includes six modules per trade. The desk is a 360 by 245 cm cast cabinet. A shutter covers a 550 by 195 cm rectangle. The service header is 640 by 115 cm, the rib is 114 by 410 cm, the vent is 400 by 80 cm and the serial plaque is 156 by 60 cm. The last piece sits on top of an existing vent grille. It needs a raised socket. Each origin is the midpoint of its lower mounting edge. Local +X faces out from the wall, +Z points up. The exporter reverses local Y and adjusts face winding once to keep digits legible in Unreal.

## Revise an object

Open Concourse.blend to inspect the five collections and their materials. Each panel is an editable mesh of loose solids. Select linked geometry in Edit Mode to manipulate individual components. The assembly is on a presentation board. The vertical ribs are shortened for display only.

The reproducible source of game assets is Concourse.py with ConcourseForms.py. Make lasting edits to these files. Hand changes to the board do not propagate back to the procedural source. The generator writes game meshes into Content/Models next to Art. Its export cuts the backs off wall-mounted surfaces and bakes thin strokes as single exposed faces. In-game M_Galleria applies the normal and weathering texture at 150 cm per tile. The shader receives linear vertex colors. Alpha is 129 for marker bulbs, 42 for relief surfaces facing upward and 32 for remaining paint. The aqua lamp key ff63ec becomes 58f0fa at import. Amber, pink and cream lamps keep their authored colors.

Work in a copy. Running ConcourseStudio.py replaces the board and exports all 30 meshes. Python 3 regeneration of only the meshes is possible with `python -B Art/Concourse.py`. If a triangle count changes, update the corresponding Expected entry in Source/Flux/Concourse.inl. Family order is optic, press, aid, grow, folio. Column order is desk, header, tag, shutter, rib, vent. An obsolete count causes that model to fall back to its original socket.

## Reproduce the studies

The following commands run from the directory containing Art with Blender 5.3 on PATH. The second render reads ConcourseMounts.csv in Art, checked against the native socket code by Rounds/CheckStudio.py. It reloads all 30 assemblies before inspecting the Verdant pier with the exported game triangles and a cropped architectural mockup.

```
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/ConcourseStudio.py
blender -b Art/Concourse.blend -t 2 --python-exit-code 1 -P Art/ConcourseRoom.py
```

ConcourseSheet.png uses the high detail solids and ConcourseRoom.png uses a single pier from plan 84. The latter uses a closer camera than the offscreen game trial to show fastening tabs, powder coat and labels. Both use Blender lights and have no game post-processing. Treat the Unreal captures as the reference for game lighting, fog, weapon clearance and tonal response.

The source package also includes ConcourseOverlap.py, ConcourseQA.py and ConcourseParcels.py. The tests use the matching generation of Arena.cpp and its plan tables and Galleria originals. Install Python 3 with Pillow, NumPy, SciPy, MSVC and Blender 5.3. From the project root run `python -B Rounds/CheckStudio.py --blender` to compare the generated mount table, reconstruct placement bounds, check portraits in motion and reopen the Blender files.

