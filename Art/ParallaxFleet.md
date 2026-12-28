# Parallax fleet

These four sky landmarks were built for Fluxfall. All shapes are generated locally. No downloads, texture imports or plugins are needed. Open ParallaxStudio.blend with Blender 5.3 and choose one of the four scenes at the top right. Each scene contains the authoring solids under five named empties and a mounted camera, plus a second camera looking forward from the arena origin. The study camera deliberately frames the flagship. Its two outriders travel in a separate, closer lane. The lighting in the .blend is a studio setup. In game the fleet uses the existing arena lighting and M_Galleria.

| Climate | Silhouette and motion | Triangles |
| --- | --- | ---: |
| Orbital | Tidewing, two bowed sails trimming independently over a paddlewheel and gilded prow | 5,512 |
| Foundry | Rookery, a high ore crane offset by a spoked furnace wheel, with a shuttle below the keel | 6,580 |
| Glacier | Lifeline, a safety-orange twin-duct rescue launch with contra-rotating fans and a lowering gondola | 5,276 |
| Ward | Bellgarden, a flowering shrine with two revolving islets, a rotating crown and pendant roots | 6,376 |

## Revise a design

Edit the corresponding function in ParallaxFleet.py. The four entry points are tidal, furnace, rescue and pavilion. Blade, hull, tape and trunk sections are closed solids. Each solid is wound by signed volume. The exporter chooses a valid cap fan or splits an awkward diagonal before writing Unreal's reverse winding. Check both the front three-quarter view and the projected opening. Additional ornament smaller than a pixel at the projected scale often adds noise.

One Blender unit is one decimetre. In each local frame X points inward toward the yard, Z up. In the game the component carries scale 10, with centimetre offsets from SkylineCourse.h. The five filenames end with hull, port, starboard, cradle and flight. They share one vertex paint section per component. #FFF0FF is the static lamp mark in these files. Other swatches have a red channel under 255. The rail loader maps static marks to the climate lamp hue, uses a local tile every 150 author units and applies a subtle local patina once at registration. Do not use the moving lamp marker. The source does not request any point lights.

The C++ motion solver supplies Blender's keys. Each scene is 40 seconds at 12 fps, with one additional endpoint. Scrub the timeline to see the independent moving tools. The animation is a sample from continuous motion and does not close on a loop. Changing a key by hand in Blender affects only the study. To change the game, edit SkylineCourse.h and regenerate. The generator overwrites its own twenty .tri files and SkylineFleet.h. The studio script rebuilds the .blend and its renders. Preserve an edited copy before regenerating.

## Reproduce

Work in a disposable copy of the source project. Use Python with NumPy and Pillow, Visual Studio 2022 Build Tools and Blender 5.3. Example from the project root in PowerShell, with Blender in PATH.

~~~powershell
python -B Art/ParallaxFleet.py
.\Art\ParallaxProbe.cmd
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/ParallaxCast.py -- --fit --articulation
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/ParallaxStudio.py -- --render
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/ParallaxStudio.py -- --verify
python -B Art/ParallaxRead.py
python -B Art/ParallaxViews.py
python -B Art/ParallaxStress.py
~~~

ParallaxProbe.cmd compiles the actual pose code and regenerates ParallaxSamples.z in Art. Its second executable exercises the actual rail decimal reader and the display code using small host substitutes for engine types. It writes temporary files in QA. If staging separate from the project, set PARALLAX_BASE to the absolute directory holding NightglassMotion.h and the deck headers. The independent placement test reuses the historical Art/NightglassMaps.z survey. The current 150 and 162 card decks both select plan 16 at seed 757, wave 1. The historical gallery instead uses plan 0 for wave 1.

ParallaxCast compares the export against the source, checks connectivity and winding, and sweeps articulated BVHs at 0.5 s intervals for 110 seconds per design. Bearings, travel guides and spars intentionally overlap at their joints. The two independent escorts in each flight are meant to be separated. ParallaxStudio's verify pass reopens the .blend and compares 9,620 transforms, including signed pitch and roll, to the native poses.

The four single-ship PNGs are Cycles studies. ParallaxStudy.png is a paired silhouette board. ParallaxLaunch.png and ParallaxViews.png are approximate CPU projections with simplified occlusion and guide masks. The masks use archived map geometry and hand-measured bounds from Frostline captures. These images do not include the Unreal fog, all playfield decorations or the real HUD. A roof, card or close cover can naturally block a ship. Horizontal FOV crops some upper geometry on very wide monitors. The landmark never follows a player's view or punches through foreground structures.

## Engine comparison

Use a non-shipping disposable offscreen trial with -FluxTrial -FluxSkyline -RenderOffscreen -FluxShots. Repeat with -ClassicSkyline. Compare the shot labels, map digest, seed and RNG fields in each log. The comparison pins the landmark animation clock. Other environmental effects may differ by a frame. The first and last shots retain HUD and one target on the sight line. The eight middle district views use the historical cameras. The Still view disables motion for the new parts.

-ClassicSkyline keeps the original Nightglass poses. -ClassicHorizon removes the whole Nightglass layer. -BasicRailArt falls back to the original sky because it disables the vertex material. Run the existing -FluxPanorama trial separately if exercising those earlier policies.
