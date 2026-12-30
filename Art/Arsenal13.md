# Fluxfall 1.2.1 weapon art

## Runtime coordinates

All meshes use Unreal camera coordinates in centimetres. X points forward, Y points right and Z points up. The ASCII triangle format stores RGB bytes and three vertices per line in renderer winding order. The stored models share no dependencies on a local Blender install.

### Highwater

IDs 480 to 511 are the Gannet, Killick, Snowline and Thresher groups. Eight IDs share each of four receiver kits. These IDs start at model 57 and use the established action and optics fittings from models 53 through 56. The `_preview` file is the concatenation of all nine pieces in their rest pose. [Highwater](../Highwater.md) explains the charge rules and discovery order.

`Highwater.blend` contains bench and first-person views of each family. The source supports Blender 5.3 in background mode. From the project root run these commands with your Blender executable on PATH.

```text
python -B Art/Highwater.py --export --check
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/Highwater.py -- --studio --stills
python -B Art/arsenal.py
node Art/arsenal_test.cjs
python -B Art/workshop.py
node Art/workshop_test.cjs
```

### Close combat

`Tackle.blend` has 24 scenes, 24 animation actions, four fitted glove and cuff pairs, and 40 material swatches. Each of eight families has 12 IDs. Divide an ID by four and discard the remainder to get its silhouette index. The remainder selects the finish and wrist hardware. The portrait path uses the two-digit item ID. [Melee presentation](TackleMotion.md) covers the timing profiles, accessibility controls and replay checks.

The shaft of a model lies on the local X axis with the hand at the origin. The cutting edge faces negative Z. The hand uses the same transform as its weapon. The cuff extends along local X from the wrist joint at (-0.42, 6.27, -2.42) to a camera-relative elbow below the screen. The first-person rig uses absolute normalized playback. A regular strike crosses the reticle at 42 percent, a heavy strike at 58 percent. The contact points in `BladeView.cpp` use the striking face of each model. The two tapered trails sample the previous arc of the same swing.

```text
python -B Art/TackleForge.py --export --check
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/TackleForge.py -- --studio --portraits
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/TackleFit.py
python -B Art/TackleCheck.py
```

The offline check uses Pillow, NumPy and SciPy. It rejects invalid winding, degenerate triangles, duplicate portraits and clipping at the configured 2 cm near plane. It compares all four in-game swatch rows with the forge palette.

### Gunsmith

The gun mount table has six stations per receiver. In order they are muzzle, barrel, grip, magazine, stock and laser. Each station has a factory position at zero and eight custom parts. `WorkshopFittings.blend` is the orthographic studio scene. Its transparent `Fittings.png` atlas has 300 × 160 pixel cells. For item numbers 1 through 8 and zero-based station numbers, use pixel origin `((item - 1) * 300, station * 160)`.

`WorkshopSeat.py` measures the exported assemblies, fits the contact points and emits `Source/Flux/WorkshopSeats.inl`. Regenerate the table when a receiver changes. A magazine part always follows the moving magazine. The mirrored Duet uses the left frame and left magazine as a second pair of parents. Cyclone rotates its muzzle and sleeve with its barrel cluster. Beam and light components use visibility traces and have no authority over damage or aim.

```text
python -B Art/WorkshopForge.py --export --check
python -B Art/WorkshopSeat.py --export
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/WorkshopStudio.py -- --render
python -B Art/WorkshopFitCheck.py
```

The fit check uses NumPy and Pillow. It verifies each mesh, checks that the eight options in a station use the same mounting geometry, samples the coupling against the actual frame or magazine, checks firing paths through the openings, and checks padding for every atlas cell. The Unreal editor tests are `Flux.Arsenal.Highwater`, `Flux.Arsenal.HighwaterMigration`, `Flux.Arsenal.TacklePose` and `Flux.Arsenal.WorkshopRig`. The Highwater range trial exercises charged shots and controller inputs on real range targets.

Use `-FluxTrial -FluxWorkshopTrial -RenderOffscreen -UseFixedTimeStep -FPS=60` in a development test process. The workshop trial borrows a practice profile and calls the actual equip and controller paths. It checks all six mounts across the 61 receivers and all eight variants per station. The live sequence also checks legal build limits, laser and spotlight placement, aiming, recoil, magazine movement, weapon restoration after melee, and the factory reset. Add `-FluxShots` to request 29 diagnostic views. The test writes screenshots into its own Saved directory.
