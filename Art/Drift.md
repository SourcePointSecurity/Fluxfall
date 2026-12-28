# Drift landmark set

The four production meshes live in Content/Models. The editable source is Art/Drift.blend. Its gallery offsets are for viewing only. Use the exported local pivots below with X forward and Z up, in centimeters.

| ID | File | Pivot and orientation | X, Y and Z bounds in cm | Triangles | Sections |
| --- | --- | --- | --- | ---: | ---: |
| 36 | drift_skiff.tri | Suspended centered hull, bow +X | −987…990, −280…279.2, −110…112 | 2052 | 7 |
| 37 | drift_robot.tri | Foot at Z0, reach +X | −194.5…230, −108…108, 0…334.5 | 2088 | 7 |
| 38 | drift_bell.tri | Crown at Z0, hangs downward | ±161, ±161, −309…0 | 2072 | 6 |
| 39 | drift_chart.tri | Floor at Z0, operator faces the console from −Y | ±218, ±131, 0…282.8 | 2076 | 7 |

Tideglass uses a glazed passenger cabin, swept pontoons and aft waterjets. Meridian's casting arm has nested bearings, a hydraulic return, a high-voltage harness, hot sprue and opposing jaws. Choir's open bell includes a clapper, diamond register and tuning bands. Parallax uses nested tilted orbits, chart keys, twin compass heads and a fixed central star at (0,0,205). Additional animated orbits should clear a 102 cm radius around this center.

The district importer interprets exactly 255 in red as emissive. Amber, fire and cold white use this rule. Sea green, cobalt, indigo, brass and silver remain physical swatches. No model spawns lights. The static geometry needs no animation tick. Use architecture-level collision appropriate to the placement.

Drift.png is a single-threaded software lighting study made from the source triangles. The game's lighting and bloom will differ. Preview review led to joining the skiff's side strip and bow accents, covering the casting arm's cable bends with ferrules, and sharpening the console scales. Geometry budgets include the whole visible model.

## Rebuild and verify

From Art with Blender 5.3.1, Python, NumPy and Pillow installed, the reference commands are

```powershell
$Blender = 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe'
& $Blender -b --factory-startup -t 1 --python-exit-code 1 -P Drift.py
& $Blender -b Drift.blend -t 1 --python-exit-code 1 -P DriftQA.py
python -B DriftQA.py
python -B DriftStudy.py
```

All four commands passed. The reopened scene matched per-material triangle counts and root-relative placement. Portable checks covered coordinate bounds, the radial bell constraint, winding, closed directed edge pairs, degenerate or duplicate faces, palette, emissive presence, section count and triangle budgets. These checks omit Unreal rendering and map placement. No engine deployment is performed by the generators.
