# Breakline weapon art

[Editable rigs](../Art/Breakline.blend) • [Side profiles](../Art/Breakline.png) • [Reimport scene](../Art/BreaklineReview.blend) • [Sights](../Art/Breakline-aim-comparison.png) • [Hip view](../Art/Breakline-view-comparison.png)

The comparison sheets pair Vortex, Breaker, Needle and Cyclone on the left with the new models in ID order on the right. Blender Workbench shows the exported colors and geometry in close-up. The cameras frame the weapon for inspection. Unreal materials, recoil, full gameplay field of view and live effects require an engine review. Gauges, labels and digits are static geometry.

## Rig contract

Units are centimeters with +X forward, +Y right and +Z up. Attach the body, magazine and moving part at identity. The sight line starts at (-38, 0, 11) along +X. Each muzzle lies at (X, 0, 2.5). Slide the action back along X and return it to rest without rotation.

| ID | Basename | Muzzle X | Action displacement X | Details |
|---|---|---:|---:|---|
| 22 | bullpup | 52 | −4 | Rear magazine, paired kinetic fins, textured cheek riser, burst panel and selector |
| 23 | breach | 63 | −6 | Hollow launcher, concentric sleeve, single canister, twin spring dampers, pressure dial and ladder sight |
| 24 | ion | 80 | −5 | Split ceramic forks, crescent aperture, sliding induction rings, graduated charge ladder and cell pack |
| 25 | harpoon | 88 | −8 | Barbed head, braided cable, winch and rollers, tension gauge, brass bearing sight and cassette |

Each basename in Content/Models has a .tri body with gloves, separate _mag and _action files and an assembled _preview with both parts and no hands. Use the preview alone in the inventory. The operator badge attaches separately. The Blender animation demonstrates travel and a 23 cm magazine drop over a two-second loop at 24 fps, with the closing pose on frame 49. Game code controls reload timing.

## Iteration and inspection

The first side profiles established silhouette and mechanical clearance. The camera inspection then exposed a partially covered burst panel and recessed charge lights. The next pass brought controls into view and added layered displays. The final pass shifted pressure housings outward and added knurling, chipped edges, fasteners, glove keys and contrasting stencils to rear surfaces. Both final comparison sheets were inspected after export.

Single-segment bevels catch light on hard edges. Width clamping helps keep narrow details intact. [Blender bevel documentation](https://docs.blender.org/manual/en/4.4/modeling/modifiers/generate/bevel.html). The exporter releases temporary BMeshes and calculates mesh loop triangles before serialization. [Blender BMesh tessellation and memory guidance](https://docs.blender.org/api/current/bmesh.html).

## Geometry measurements

Active totals sum body, magazine and action. Sections count distinct RGB groups separately per active part. Both measures exclude the badge and inventory preview. These are asset counts. GPU timings depend on the game and scene.

| Rig | Body | Mag | Action | Preview | Active | Sections |
|---|---:|---:|---:|---:|---:|---:|
| vortex | 8516 | 420 | 624 | 6516 | 9560 | 23 |
| breaker | 8208 | 1276 | 924 | 7364 | 10408 | 24 |
| needle | 8000 | 472 | 656 | 6084 | 9128 | 25 |
| cyclone | 7120 | 1400 | 2832 | 8308 | 11352 | 26 |
| bullpup | 12567 | 484 | 924 | 10379 | 13975 | 25 |
| breach | 15001 | 796 | 1064 | 13265 | 16861 | 27 |
| ion | 13170 | 376 | 840 | 10790 | 14386 | 24 |
| harpoon | 16362 | 812 | 764 | 14342 | 17938 | 30 |

Mean active triangle counts rose from 10,112 to 15,790. Mean section counts rose from 24.5 to 26.5.

## Reproduction and checks

Run from the project root. The first command sequence regenerates authored assets and overwrites Breakline exports. Preserve any hand edits first.

~~~powershell
$blender = 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe'
& $blender --background --factory-startup --python-exit-code 1 -P Art/Breakline.py
& $blender --background --factory-startup --python-exit-code 1 -P Art/BreaklineQA.py
python Art/validate.py
~~~

Blender 5.3.1 generation, reimport and pose checks passed. The QA script compares serialized vertices and colors with authored geometry and samples all 49 frames. A center ray and four offsets of 0.13 cm check the sight line against each component, the fully translated action, assembled previews and eight operator badges. Library validation passed for 207 meshes and 508,848 triangles at the time of generation, including previews.
