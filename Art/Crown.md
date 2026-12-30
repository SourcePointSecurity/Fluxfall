# Crown • Undertide and Moon Gate

![Casting study](CrownBoard.png)

## Design

Undertide winds inward from a spreading wave to a channeled spire. Brass chamber walls increase in length as the seal opens. The glowing conch motif uses [the Smithsonian's chambered-shell reference](https://ocean.si.edu/ocean-life/invertebrates/couple-nautiluses) and [a cutaway specimen](https://www.si.edu/object/chambered-nautilus-emperor-nautilus%3Anmnheducation_11004283) for growth and compartment shapes. Moon Gate uses a suspended pearl, open crescent cuts and a contrasting four-point eclipse. The settings and bright edges take inspiration from the construction of [a silver and gilt pendant at The Met](https://www.metmuseum.org/art/collection/search/471929). All meshes are original and procedural. No third-party models or textures are needed.

![Conch Seal and Halo Pearl](CrownIcons.png)

## Integration

Apply Casting.patch once against the frozen Crown baseline with CrownBook and CrownCombat. Copy all ten files under Content/Models and both 512-square transparent PNGs in Content/Portraits. The included Source/Flux files are a staging view of the patch. Use the patch for merging. The other modules own save data, loadout state, unlocks, targeting and combat. No damage logic in this adapter.

|School|Wrist|Palm|Gameplay shapes|
|---|---|---|---|
|4 Undertide|focus5.tri and Focus5.png|crown_tide_heart, crown_tide_orbit|wavecrest, tide_spire|
|5 Moon Gate|focus6.tri and Focus6.png|crown_moon_heart, crown_moon_orbit|moon_blade, moon_pearl|

ArcShow retains indices 0–15 for the first four schools. New local pairs use 16–17 and 18–19. Its 20 slots are lazily allocated, with at most ten visible including the eight original impact slots. No new world impact queues. CrownCombat drives its own gameplay geometry. Passing school 4 selects an open palm. School 5 cups the pearl. The existing weapon overrides for reload, switching, pause and teardown remain in charge. WearFocus already resolves 1-based filenames through RitualOwned.

All moving spell pieces dedicate #FF355C to a single retintable Color signal through Carillon::Load. Wrist signals use #55F6EE or #BFAAFF. The YZ plane faces camera −X for palm geometry, and +X is the direction of travel on the grounded wave. Values in centimeters. Wave X−31 through +40.1, half-width 88.67, Z0.6–72.29. Neighboring centers at 161 cm overlap the tapered outer skirts. The moving spire has radius 58.14 and height 218.65. Moon blades sweep radius 30.85 about Z with a center opening. The rotating pearl is contained in a radius of 11.76. Each blade and pearl share the same center, with separate scales.

## Validation

![Three Lens styles](CrownWrist.png)

- Checked the 10 exports for reversed edge pairing, material and exact data re-import. Blender checked one connected assembly per mesh and zero unlike-material coplanar conflicts.
- 2,744 new palm samples recorded from ArcShowMotion.h, seven FOVs 24–104°, both layers, focused and uncharged, frames 0–48 at 120 Hz. Closest projected left-side clearance at 1280 wide was 94.48 px for Undertide and 90.11 for Moon Gate. The Blender palm clips use those actual samples at FOV 94. Reopened transform error below 0.000008 cm.
- Each wrist piece contacts the legacy sleeve and three Lens sleeves. No dial overlaps over 726 angle checks. No contact between held hand and palm pieces at tested times. No weapon-frame intersections for 72 focus, glove, weapon and ADS combinations using Reed, Ox and Kite. The nearest sampled ADS vertex to center was 174.47 px from the reticle at 1280 width. These tests cover representative glove and frame geometry. Engine-only depth, light bloom and post-processing still need review.
- The staging merge test compared SHA-256 of files after applying all six patch orders with git apply --whitespace=error. The native C++ probe compiles standalone. No Unreal session was launched in staging.
- In game use -FluxTrial -FluxArcShow -RenderOffscreen -FluxShots -UseFixedTimeStep -FPS=60. Expect 10 views including FathomUndertidePalm.png and FathomMoonGatePalm.png. The developer trial lasts 7.79 game seconds. Check the 20-slot high-water mark, ten visible cap, reset, denial and normal cast. -NoArcShow disables the decorative palm layer and legacy impact art. It does not remove gameplay shapes.

## Rebuild

Crown.blend includes five editable scenes. The wave and blade scenes are representative 60 fps motion studies. The palm scenes contain the 120 Hz flight paths. Focus mounts use their actual sleeve-space coordinates, shifted sideways in the scene to display them separately. The PNG inventory cards render the original local relief before applying wrist alignment. Studio lighting and runtime lighting differ.

From the staging or project root, with the project's original Lens and Ironwork support scripts, Python, NumPy, Pillow and Blender 5.3, run the following commands. The optional standalone probe uses Visual Studio 2022 Build Tools to refresh CrownSamples.z on the next CrownFit run. The cached samples are included for use without a compiler. Regeneration replaces outputs including the Blender master.

~~~text
python -B Art/Crown.py
python -B Art/CrownIcons.py
Art\CrownProbe.cmd
python -B Art/CrownFit.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/CrownContact.py -- --strict
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/CrownSockets.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/CrownStudio.py -- --render
python -B Art/CrownBoard.py
~~~

CrownMerge.py and CrownPatch.py are staging-only scripts that use the frozen baseline and sibling patches.

