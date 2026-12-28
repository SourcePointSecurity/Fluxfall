# Atlas

Open `Atlas.blend` in Blender 5.3.1 and choose a scene in the top bar. The three studies use metres. Each timeline lasts 108 seconds at 12 fps, with both endpoints included. The scene opens on its Approach camera. The camera names and timeline markers give the intended frame for each angle. Render a frame to see the atmosphere and the studio lights.

| Scene | Approach | Street | Crossing | Aerial | Banks |
| --- | ---: | ---: | ---: | ---: | ---: |
| Hearthrift | 122 | 151 | 308 | 241 | 584 |
| Frostharp | 41 | 151 | 574 | 321 | 620 |
| Rainwright | 12 | 151 | 241 | 68 | 1030 |

Street uses a 94° horizontal lens at an eye height of 1.66 m. The studio water plane receives shadows and reflections. In the game the foreground comes from the actual district.

## What moves

**Hearthrift** has three streams following shared triangulated beds. Clinker, columnar outcrops and a split crater interrupt their path to the coast. Each flow has a slower crust near the banks. The source light rises with the gas, carrying a darker ash plume downwind. The rock's local datum is 55 m above its foot before the regional scale is applied.

**Frostharp** has two winding directions across three helical rotors. The orange cabin hangs from a roller on a sagging line. Its sway is independent of the cable curve. Two folded auroral curtains and three low veils of blowing snow extend the silhouette of the ridge.

**Rainwright** follows a 108-second service circuit. The carrier pitches with the rise and fall of the route. Roll follows the curvature at the current speed. Twin heat exchangers reef as the four cooling outlets strengthen. Condensation trails behind the superstructure. The path repeats, while cooling, steam and drift keep their own time.

## Editing

- **01 Assembly** contains the solid meshes in pivot coordinates. Each model uses a fixed paint palette. Steady lamps use `#FFF0FF` in the exported stream and animated signals use `#FF355C`. The export bakes eight short contact rays into painted swatches. The field material handles directional lighting and reflection.
- **02 Air** contains one curved mesh per region. UV layer Across carries the surface coordinates. Design carries the channel and offset. Density stores tint and opacity. Object colour supplies time and event power. In solid view the surface uses wire display so that the mechanical parts remain visible.
- **03 Motion** carries the world anchor, moving joints and the Y reflection from game space into Blender. Meshes export at four units per metre. The game applies a 25 cm component scale and a uniform regional size on the parent.
- **04 Studio** contains the waterline, cameras and lights. Only the first two collections supply game geometry.

The Python source is authoritative for rebuilds. `Hearthrift.py`, `Frostharp.py` and `Rainwright.py` construct the three sets. `Sculpt.py` triangulates closed surfaces, bakes contact shading and writes the joint meshes. `Studio.py` and `Mist.py` build the artist scenes and procedural material previews.

## Rebuild

Run from the project root. Use an empty output directory to keep a separate review copy.

```powershell
blender --background --factory-startup -noaudio --python-exit-code 1 --python Art/Atlas/Build.py -- export --out AtlasExport
blender --background --factory-startup -noaudio --python-exit-code 1 --python Art/Atlas/Build.py -- final --out AtlasStudio --shots Approach Street Crossing Aerial Banks --size 1344 --samples 24 --threads 4
```

The first command writes nine `.tri` files, `AtlasCatalog.h` and `Catalog.json`. The second also writes the animated master and camera studies. For a quick check, use `draft --out AtlasDraft --only 3 --shots Street Approach`. Draft keys only the requested frames. A full export of all three regions is required for the combined header. The preview renderer uses Cycles on the CPU.

`Motion.z` contains the zlib-compressed, LF-delimited output of `Sample.cpp` against `Source/Flux/AtlasMotion.h`. If the trajectory changes, refresh the samples alongside the art. In a Visual Studio developer shell the following creates a new copy for verification.

```powershell
New-Item -ItemType Directory -Path AtlasReview -Force
cl /nologo /std:c++20 /O2 /EHsc /ISource/Flux Art/Atlas/Sample.cpp /Fo:AtlasReview/Sample.obj /Fe:AtlasReview/Sample.exe
python -c "import pathlib,subprocess,zlib; d=subprocess.check_output(['AtlasReview/Sample.exe']).replace(b'\r',b''); pathlib.Path('AtlasReview/Motion.z').write_bytes(zlib.compress(d,9))"
```

`Atmosphere.py` builds the corresponding Unreal material in a fresh isolated project containing no existing `/Game/Finish/M_AtlasWake`. The generator stops if that asset already exists. The success marker is `ATLAS WAKE READY channels=5`. In the game, the five material channels are rain shafts, condensation, molten crust, hot gas and aurora. The material is depth tested, two-sided and driven by the arena's AtlasState parameter. The Blender previews approximate the procedural material under studio lighting. The district fog, engine tonemapping and derivative-based filtering require an in-engine review.

## Landmark surfaces

The Unreal finish for solid landmarks uses a single packed tile and two mip-filtered samples. Red stores broad mineral tone. Green follows open fractures, blue carries the layers of deposition, and alpha follows runoff. AtlasRelief.h projects these fields in local metres before the parts are registered. The existing first UV set supplies a physical tangent basis. The next three sets carry the surface coordinates, material family and inclination, then coverage and source warmth. The material uses the same thermal profile on both sides of the stream edge.

Run `python Art/Atlas/Strata.py` with NumPy to verify the 512 × 512 source. Supply an explicit path to generate a separate TGA. Run `Surface.py` in an isolated Unreal project beside `T_AtlasStrata.tga`. It imports the linear BC7 tile and creates `/Game/Finish/M_AtlasSurface`. The success marker is `ATLAS SURFACE READY taps=2 linear=512`. Existing materials are preserved. The solid finish is independent of the wake graph.

For an isolated comparison use `-ClassicAtlasFinish`. The global `-PlainFinish` setting also restores the earlier look. Missing material or texture leaves the original RailArt finish in place. The in-engine surface check is `Flux.Weatherline.AtlasSurface`. Add `-FluxAtlasSurface` to the `-FluxAtlas` capture trial to require the new material in normal runs.

## Distant hills

`Ridge.py` creates `/Game/Finish/M_AtlasRidge` from the same T_AtlasStrata tile. Bake it after Surface.py in a fresh project or place the same TGA alongside it. Expect `ATLAS RIDGE READY taps=2`. The two original mountain rings and the static Nightglass terraces receive angular texture coordinates and a signed measure of the shelter provided by adjoining faces. Both texture scales wrap at the rear seam. The firing lane receives less contrast. No vertices move and the existing section colours remain available through the Color parameter.

Automation `Flux.Weatherline.AtlasRidge` checks the seam and the forward direction. Add `-FluxAtlasRidge` to the Atlas capture trial for strict material and section checks. The same finish compatibility switches apply to these hills.
