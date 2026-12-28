# Redoubt machines

The brass garden uses the same circular docking feet and concentric lenses across all six stations. Three luminous conductors carry the generator above head height, keeping the street open behind the core. A generator health needle travels 276 degrees around the foot. The upper bowl rolls around a suspended crystal while a smaller governor counterrotates. Three leaves arch inward as power drains.

Each deployed turret pans on a yoke, raises its barrel and recoils inside a sleeve. The second level adds counter-rotating feed drums. The third adds two sliding induction rails and a rising finder. The arc snare splays its paired field tines around a prism, then gains a levitated outer race and three independently moving electrodes. The owl raises its wings to draw fire. A spinning reflector and two signal plumes distinguish its upgraded forms.

The console has independently moving purchase keys under a turning compass. The cache opens in four steps. Both clasps fold away, the dial under the hood comes into view, a pair of pistons raises a hollow receiver and a levitated mint capsule rises free. Reversing the power value stows the prize before the hatch comes down.

## Editing

Open RedoubtEngines.blend in Blender 5.3. Each collection corresponds to one unit. Use its study camera or the assembly camera. At 30 fps the 300-frame study shows installation, both upgrades, low health, recovery, repeated firing and chest opening. Select any mesh and inspect its asset and runtime_joint custom properties. Vertex groups distinguish major castings, struts and inserts. One copy of the master feeds paired parts. Duplicated members can have separate lamp material assignments. The original centimeter coordinates remain unchanged in object space.

The authored primitives in RedoubtForge.py are the production source. It writes the same surfaces used in RedoubtStudio.py. Edit those primitives for revisions that must survive generation. Interactive edits to the blend file alone do not update the game or survive rebuilding the scene. Keep a separate working copy of any hand-edited study. The native placement source is Source/Flux/RedoubtMotion.h. Regenerate RedoubtSamples.z after changing angles, pivots, power curves, ranks or emitters.

Mesh +X points forwards, +Y to the right and +Z up. The text triangle stream uses reversed winding for Unreal, integral sRGB tags and centimeters with at most three fractional digits. FFF0FF identifies the constant accent and FF355C the driven signal. RailArt batches physical colors in the Galleria material. The studio uses dedicated brushed metal, glazed enamel, porcelain and luminous shaders for presentation. The in-game result depends on map lighting and renderer configuration.

## Rebuild

Use an isolated project copy and run these commands from its root. The art scripts target Python 3 with NumPy and Pillow, Blender 5.3, and Visual Studio 2022 Build Tools on Windows. The default native scripts expect the art folder alongside Source and Content, and write disposable probes into QA. The portable host test reads the RailArt parser from Source/Flux/RailArt.cpp. When reproducing in a separate staging folder, pass the existing RailArt.cpp absolute path to RedoubtNative.cmd. The stub tests exercise actual C++ data and transforms, without a game world, shader runtime or renderer.

```powershell
python -B Art/RedoubtForge.py
& .\Art\RedoubtSamples.cmd
& .\Art\RedoubtNative.cmd
python -B Art/RedoubtCheck.py
python -B Art/RedoubtPlanes.py
python -B Art/RedoubtRead.py
$blender = 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe'
& $blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/RedoubtTravel.py -- --strict
& $blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/RedoubtContact.py -- --strict
& $blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/RedoubtStudio.py
& $blender -b -t 1 --factory-startup Art/RedoubtEngines.blend --python-exit-code 1 -P Art/RedoubtReopen.py
& $blender -b -t 1 --factory-startup Art/RedoubtEngines.blend --python-exit-code 1 -P Art/RedoubtCinema.py -- --icons
python -B Art/RedoubtIcons.py
```

Pass unit.frame instead of --icons for a single larger presentation image, e.g. 3.247 to render the fully upgraded owl. The unit order is generator, turret, snare, decoy, console and chest. Frame numbers start at 1. The separate --proof option makes small drafts in QA. To see all upgrades with near-matching pan, use frames 63, 124 and 247.

## Checks

RedoubtCheck compares exported triangles to the original geometric solids, colors and allowlist order. It also audits rank costs and animated extents. RedoubtPlanes flags intersecting coplanar paint on a single rigid part. RedoubtTravel samples the baseline and stress animation with Blender BVHs, allowing specific articulating contacts, including hinge bearings and the closed chest locks. The visibility check looks through the generator at a 56 cm by 72 cm rectangular upper body centered 340 cm behind it. It uses two eye heights, four player distances, five machine poses and 36 azimuths. This is a geometric proxy for visibility. It does not model engine bloom, chromatic contrast or every terrain slope.

RedoubtContact checks the connectivity of each independently suspended group at six poses. Intentional separations include the charged seed and its governor, the snare cage and crown blades, the projected console marker and the prize. RedoubtReopen compares the saved scene's joint transforms, visibility and material channels against the native motion sample. These are sampled checks. They cannot certify every continuous pose. The Unreal gallery supplements them with direct runtime inspection.
