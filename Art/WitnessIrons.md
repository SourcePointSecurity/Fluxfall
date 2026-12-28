# Witness • precision optics

The seven masks share a black ceramic surround, a bright lens, a dark die cut to the guild's shape and a lit pin at its center. Porcelain-faced leaves ride over this assembly. They part in anticipation of the existing attack and contract once after a precision hit. The Loom mask has a narrow spool, the Kilnback a gate, Haven a diamond, Zenith a flight delta, Vesper a needle, Piledriver a circular ram and Harrier a swept eye. The same central stamp is visible on a simplified long-range casting.

## Studio

Open WitnessIrons.blend in Blender 5.3 and enter camera view. Use the individual study cameras or the full squad. The file contains the original near bodies, the replacement irises and their paired animated lids. Each style has its own collection. The near lens and eyelid models retain original primitive geometry, named vertex groups, role-specific enamel, metal roughness and animated emission. The parent of each leaf is the same moving iris used in game. Distances are in cm. Frames 1–210 at 30 fps include a walk, a wind-up, a full release, a second interrupted wind-up, recoil and recovery. The heads of the airborne roles move with the same root lift used for the hit test.

The geometry source is WitnessForge.py. The iris and lid are authored independently, and the distant hood reuses the existing low-tier housing after removing its original dynamic emitter triangles. Changes to the studio alone do not change the generated assets. Save any custom Blender work to a separate file before rebuilding. Alter the procedural art or Source/Flux/WitnessOptic.h and rerun the following in a working copy. The generator requires the original guild_* and aegisguard_* meshes. It recognizes the staging layout used for development as well as the ordinary project layout.

## Reproduction

Use a project copy with Python 3, NumPy, Pillow, Blender 5.3 and MSVC 2022 Build Tools. From the project root run one command at a time. Temporary native build products and samples go under QA.

```powershell
python -B Art/WitnessForge.py
& .\Art\WitnessProbe.cmd
& .\Art\WitnessBindings.cmd
python -B Art/WitnessPlanes.py
python -B Art/WitnessCheck.py
python -B Art/WitnessRead.py
$b = 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe'
& $b -b -t 1 --factory-startup --python-exit-code 1 -P Art/WitnessSight.py -- --seat
& $b -b -t 1 --factory-startup --python-exit-code 1 -P Art/WitnessSight.py -- --both --strict
& $b -b -t 1 --factory-startup --python-exit-code 1 -P Art/WitnessRange.py
& $b -b -t 1 --factory-startup --python-exit-code 1 -P Art/WitnessStudio.py
& $b -b -t 1 --factory-startup Art/WitnessIrons.blend --python-exit-code 1 -P Art/WitnessReopen.py
& $b -b -t 1 --factory-startup Art/WitnessIrons.blend --python-exit-code 1 -P Art/WitnessCinema.py -- 0.17 1.17 2.17 3.17 4.17 5.17 6.17 0.163
python -B Art/WitnessSheet.py
```

In the development staging layout only, pass the frozen Source/Flux absolute directory to each cmd helper. The native reader harness depends on named sections of the existing RailArt and Vanguard visual sources. If their organization changes, update the extraction markers in WitnessBindings.py. The test doubles cover registration data, draw counts, swaps and partial assets. Only Unreal can certify the real renderer, materials and reflected game objects.

## Reading the studies

- WitnessGallery.jpg shows the seven new masks and the Loom interrupt compressing its leaves.
- WitnessStudy.png rows show the original and new optical plates, the tell, the interrupted pose and the long-range version. WitnessGuard.png shows full upper silhouettes at attack commitment.
- Witness840.png and Witness2310.png use native sampling at a 1280-pixel viewport and 94° horizontal FOV, enlarged with nearest-neighbor replication. Rows show an original and upgraded pair in shadow, then an original and upgraded pair in bright light. The CPU sensor models direct diffuse light and a small bloom kernel. It tests silhouette contrast under controlled assumptions, without reconstructing Unreal's lighting or display pipeline.
- WitnessSight.py traces against the actual moving meshes, including arms, shutters and tools. It checks the clear central patch at 28 times during movement, attack, contact and interruption. Every emitting face vertex is also projected back through the existing four shell radii and closest-range ordering. The test assumes an unobstructed line to a single actor. Shields, walls and nearer enemies retain their normal behavior.

Use -ClassicWitness for the old appearance, or compare the two offscreen trial galleries. Reduced flash settings damp the new movement and face emission. The arms and warning timing stay on the original system.
