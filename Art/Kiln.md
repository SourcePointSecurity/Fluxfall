# Kiln · 30–34

The editable Kiln.blend contains five modular assemblies with 97 demonstration frames. The early frames show firing and moving indices, then a magazine handoff and return. Each root stores grip and reload positions. The game uses independent timing driven by FKiln and existing recoil. All transforms are local to Weapon, +X forward +Y right +Z up in cm. The sight channel is y=0 z=11.

| Family | Tip X | Action travel | Mechanism | Active tris | Sections |
|---|---:|---:|---|---:|---:|
| 30 Cadence | 29 | 3.6 | Beat dial centered z=3.68, warm to cyan during tap window | 9,760 | 28 |
| 31 Bellows | 72 | 4.4 | Fifteen turbine vanes at z=2.5 and gold spin tracers | 15,528 | 26 |
| 32 Cleaver | 59 | 3.2 | Dual sleeves at y=±2.72, z=2.5 indexed ±63° with 3.61 cm travel | 14,412 | 26 |
| 33 Trident | 65 | 4.7 | Burst index advancing 120° per step at z=3.71 | 12,196 | 19 |
| 34 Pitch | 53 | 4.2 | Dose collar at z=2.5, mint pulse while a charge is deployed | 13,524 | 25 |

Muzzles have z=2.5 and y=0 except the split pair. Each animated rigid body shares the receiver origin. Stroke travels toward the shooter. Each rotor rolls around a local X-parallel axis. Trident has a clear-through annular optic. The grip, arm pose, trigger and operator pins remain separate from the finish. Section counts exclude hands. The two first-person extras borrow inactive VectorParts[0] and [1] on occupied Kiln weapons. Other models release these paths through VectorView.Bind. Rebuilding occurs on equip or skin changes. A missing extra falls back to an assembled preview. The bench uses the complete static preview.

## Integration

Copy Source/Flux/KilnRender.h and .cpp, the 26 new Content/Models triangles and the Art/Kiln* sources. Apply KilnFinish.patch and KilnRender.patch alongside Combat.patch. Build with the FKiln gameplay module. Code generation via KilnPatch.py reads the staged Sightline snapshot and the final sockets. Git apply --check accepted the three patches together. FKilnRender exposes ActiveModel, IsAssembled, Angle and Travel for integration. Flux.Kiln.Mechanisms is a developer automation test. Unreal execution and any in-engine performance review are left to the integrator.

## Checks

* Run python -B Kiln.py to regenerate all parts. Blender 5.3.1 in background with -t 1 --python-exit-code 1 -P KilnStudio.py builds and reopens the editable file. All 485 indexed poses and serialized vertices, windings and colors passed. Peak measured working set about 220 MiB.
* Run python -B KilnQA.py for reimport, watertight edges, duplicate faces, signed volumes, idle preview equivalence, 3 stroke poses per receiver, hand fit and five independent center rays at each pose. Use --render to reproduce Kiln.png, KilnAim.png and KilnMotion.png. These are cropped CPU studies with a held operator, approximate light, no engine shaders and camera framing chosen for inspection. HighlineCheck and its dependencies must be present in the game's Art folder.
* Run python -B KilnSockets.py for 50 pin fits, 275 magazine handoff samples, 726 pivot samples, six open muzzle rims and moving lamp checks. The fast overlap test counts hand vertices more than 1 mm inside along the bore axis. Minor designed contact remains around the gloves, at most 1.3% of loading-hand vertices against the magazine and 0.2% against the frame during the seated portion. Released magazines cleared the body in all sampled poses. KilnFit.py is a coarse fitting aid for future edits.
* Run python -B KilnFinish.py to check the 12 paint and emission masks across all five families. This checks eligibility, not rendered material response.
