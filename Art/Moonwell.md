# Moonwell | three guardian forms

Open Moonwell.blend in Blender 5.3 or later and select Spirit Wolf, Shield Hound or Rift Hart from the scene selector. Play 180 frames at 30 fps. Frame 1 listens, 25 accelerates, 57 bounds, 80 settles, 101 winds up, 110 strikes and 149 looks toward the camera. Each scene holds an active near group and a second hidden distance group. For checking the low meshes in isolation, hide the near group before revealing the second collection. Mesh-group names refer to editable anatomical pieces and the tri field carries the exported filename. Scale is one centimeter per unit.

## Plates

MoonStudy.png shows the original seven-piece wolf in the first row, followed by the three final forms, viewed at rest, lunging from the front and at speed. MoonInitial.png keeps the earlier comparison. Early testing exposed converging elbows and stifles, a pendant suspended too far forward and a Hart skull too close to the hound. The later Hart has a long sloping muzzle, lateral irises, swept ears, branched tines, tall neck, reduced chest and fetlock width, cloven hooves and its own charge stance. The Shield Hound has paired enamel pauldrons, a castellated ridge, shorter skull, armored tail, broader stance and a guard-ready crouch. The ice-blue wolf has a long brush, expressive pinnae, blade-like fur and a sharp pounce. A mint chevron of two wings identifies all three as allies, even with their eyes turned away.

MoonDistance.png shows the deployed shapes projected at 6.8 m and a comparison of the two tiers at 15.5 m. Columns use a central 328 × 224 crop of a 1920 px view at horizontal 94°. This is an isolated CPU raster check. The transparent 512 px portraits are the separate Cycles renders in Content/Portraits/Moonwell0.png, Moonwell1.png and Moonwell2.png. No downloaded models, textures or rigs are used.

## Sockets and animation

MoonStride.h is the common local-space solver for Blender keyframes, runtime rendering and native tests. +X nose, +Y right, +Z up, feet at zero. At plus Facing supplies the floor frame. The hip, heart, cervical, skull, jaw, left and right ear, tail base and tail tip occupy joints 0–8. Four three-piece chains start at 9, 12, 15 and 18 in fore-left, fore-right, hind-left, hind-right order. Long bones point down local Z for 33 cm and use positive axial scaling. Paws have their own orientation with a nominal socket 8 cm above the sole.

Stride is accumulated travel in cm times .035. The contact part of each gait moves backward in local space in proportion to distance travelled. Foot drift is therefore low under steady heading, speed and flat terrain. Turning, acceleration and recoil deliberately permit some slip. Highline floor samples under the four paws are clamped to ±21 cm from the body support to avoid stretching across a cliff. Straight contact uses level paw orientation. Sloped polygons may intersect individual claws. The model does not perform terrain collision or ground traces. Close IK limits elbow and stifle convergence, and joints share the load by compressing the sleeve length when gathered.

Motion 0–1, Age seconds and pack Index offset cadence. Wind rises 0–1, Lunge is remaining strike time from .24 s, Guard is a normalized preparedness signal. Face provides the close-aim vector. Short exponential filters maintain follow-through. Tail is an output particle socket only. Combat timing, target choice, damage, positioning and progression belong to the separate pack implementation.

## Draw budget and lifetime

| Form | Close triangles | Distant triangles |
|---|---:|---:|
| Spirit Wolf | 6,474 | 1,272 |
| Shield Hound | 7,486 | 1,302 |
| Rift Hart | 7,230 | 1,508 |

Each summon registers 21 collision-free, non-shadowing components with two resident tiers. Near uses 21 articulated pieces and 22 visible sections. Above 16.8 m, the solver reuses 12 animated pieces and 13 sections. The high mesh returns below 14.1 m. At distance, jaw and ears are fused into the skull, throat into the breast, paws into the legs and both tail pieces into one. Moving silhouettes are deliberately simplified there. Transform updates skip invisible parts. Material and section visibility change only at light or distance steps. The two tiers cost more resident memory but avoid geometry rebuilds on each approach. Three simultaneous close hounds have 66 visible sections and at most 22,458 triangles. No additive shells, transparency layers or extra dynamic lights are required.

MoonBatch.inl lives after RailArt.cpp's namespace. Its generated 63-entry manifest and strict reader gate filename, triangle count and component-local range. The cached sections have local UV planes at 150 cm per tile and linear vertex colors. #FFF0FF is friend mint under M_Galleria at alpha 188. #FF355C selects the M_Signal eye section, shared across tiers with one dynamic material per spirit. Other colors stay below 255 in the red channel. Missing material or required geometry abandons the entire new binding before registration. The gameplay integration retains all original wolf files and uses those same meshes on failure or under -ClassicWolves. EndPack calls Release on replacement, expiry, death, clear and reset.

## Build and verify

The staged MoonVisual.patch touches only Trial.cpp, RailArt.cpp and the six new source files. Include the separate pack and progression patches, all 63 moon_*.tri and the three portraits. No change is needed to classic assets. The generator uses the existing Art/Galleria.py helpers, GalleriaPlanes.py, and HighlineReview.py for comparison plates. Use Python with Pillow, Blender with CPU rendering and the optional native sampler in Visual Studio 2022 Build Tools. The compressed MoonSamples.z is sufficient for art generation if the solver has not changed.

~~~powershell
python -B Art/Moonwell.py
python -B Art/MoonManifest.py
.\Art\MoonProbe.cmd
python -B Art/MoonCheck.py
python -B Art/MoonStudy.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/MoonStudio.py -- --render
blender -b Art/Moonwell.blend -t 1 --python-exit-code 1 -P Art/MoonRead.py
~~~

Native /W4 /WX validation exercised 96,000 poses and 2,016,000 transforms with independent floor offsets up to ±21 cm. The worst measured connection gap was .0000116 cm. Minimum same-side opposing knee-center distance was 16 cm and opposing ankle-center distance 23 cm. The 1,500 cm steady straight stance sweep measured peak frame drift of .000244 cm. These checks cover the joint model, not arbitrary anatomical intersections. The deployed geometry passed duplicate, paint overlap, tangent basis, palette, bounds, portable transform and portrait checks. Blender re-open compared 17,820 evaluated matrices to native witness points with maximum error .000023 cm. Color IDs, geometry and close foot-floor alignment passed as well. Sibling patches were checked in all six application orders.

For the engine integrator, run Flux.Moonwell.Matrices and a disposable -game -RenderOffscreen -FluxTrial -FluxMoonVisual -FluxShots session, then repeat with -ClassicWolves. Expect the Legacy view, Idle, Stride, Wind and Distance per form plus Trio on the updated path. The classic pass uses the baseline and checks the real recast path. The trial exercises distance hysteresis, material and section counts, replacement and reset via the production cast call. These runs are separate from the portable tests and were not performed in this staging workspace.
