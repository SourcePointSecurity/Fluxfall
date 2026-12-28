# Weatherline | Kilnheart and Stormwake

Both trophies read the already-equipped Boss Brand. The three lamp slots along the top of the clasp show rank. The warm copper mammoth opens its hinged ear bellows as the current enemy is hit, then holds its fire lens open through the damage window. The teal ray spreads two independent spark foils on the alternating-hit chain, flashes at discharge and folds again. The visual cue follows combat. It never drives it.

## Inspect the originals

Open WeatherTally.blend in Blender 5.3. Each animal has a collection of individually editable machined solids grouped beneath transforms. Scrub frames 1 through 301 at 60 fps. The rotating display rail gives a clear view of both hinges. The in-game rail points out along the port side of the weapon instead. Coordinates in the authoring scripts and exported triangles are centimetres.

The primary source of gameplay geometry is TallyFigures.py. Keep changes there so the studio scene can be regenerated. Saving edits only inside the Blender file will lose those edits on the next generation. Back up local changes first. The common arm is stretched along its local length. Its three signal colors have red 255 and green 19, 140 and 241. The hinge has no signal paint. The other six parts each reserve #FF355C for one moving light. Other swatches use the existing beacon lacquer.

## Rebuild

Use the project root after integration. The Python checks use Python 3.10 or later, NumPy, SciPy and Pillow. The two Windows commands use Visual Studio 2022 Build Tools. Point the blender command to Blender 5.3.1. The scripts generate fresh files under Art, Source/Flux, Content/Models and QA. The frame solver reads all current game weapons and attachment tables. Regenerate its table only on an art branch and review diffs before deploying.

~~~powershell
python -B Art/TallyFigures.py
python -B Art/TallySeat.py
.\Art\TallyProbe.cmd
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/TallyStudio.py -- --render
blender -b -t 1 Art/WeatherTally.blend --python-exit-code 1 -P Art/TallyStudio.py -- --check
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/TallyInspect.py -- --strict
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/TallyFit.py -- --deep --strict
.\Art\TallyLens.cmd
python -B Art/TallyProjection.py --strict
python -B Art/TallyLens.py
python -B Art/TallyGallery.py
~~~

TallyProbe shares the game meter and spring and writes TallyMotion.csv for Blender. The Blender inspector verifies paint, triangle winding consistency per solid, quantized vertices and the mechanical connections. TallyFit checks actual exported triangles against sampled weapon, operator pin, glove, magazine, moving bolt, scope, Prism and Caravan poses with Blender BVH. The insertion end of the press foot is allowed inside its own receiver. Recheck the table and travel data in TallySeat, TallyPose and TallyLens when changing any weapon or attachment.

The projection sweep models both horizontal and vertical FOV constraints and uses a conservative hull around the sampled hinge motion. Aim, recoil, reload and attachment combinations are discrete samples. TallyView.png shows a CPU z-buffer study of the right-hand receiver. The dark blocks represent foreground HUD masks at actual logical sizes, including the spell tray. TallyZoom.png shows assembly closeups. The CPU study uses studio lighting, proxy arm and weapon poses and no scene. Detailed game materials, secondary pistol, camera sway, HUD labels, moving ammunition and first-person depth require the Unreal check.

## Runtime

Use the nonshipping test arguments below in a development build on a disposable profile. Omit FluxShots if captures are unnecessary.

~~~text
-FluxTrial -FluxBrandCharm -RenderOffscreen -NoGamepad -FluxShots
~~~

The controller fixture fits Kilnheart through the forge, sights, changes magnification, fires and reloads. It injects transient rank, charge and Expedition fittings to exercise both brands, reduced effects, removal and reuse of the same five components across 53 families. Inspect BrandCharmKiln, Sight, Boost, Impulse, Bellows and Storm with that common prefix. Long optics intentionally crop some or all of the receiver. The sight and the frontmost UI take priority over the collectible. No trophy is added to the left-hand copy of the paired pistol, third-person previews or the workbench. Both prototypes turn off with the game's existing Boss Brand eligibility checks.
