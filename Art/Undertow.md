# Undertow · kinetic architecture

## Install and axes

All 29 new .tri files belong under Content/Models. Preserve the names. Use the matching Undertow game module for movement, visibility, lamp recoloring and operation. Nothing here changes gameplay, shots or collision. The .blend and Python sources, previews and these notes belong together under Art. They contain no game dependencies.

Centimeters, +X outward, +Y right, +Z up. Load undertow_THEME_base and undertow_THEME_rotor on a common yaw, placing only the latter 380 cm above the stand origin. For far display, append _lo to both names and keep the same yaw and rotation phase. One shared standing position supports both tiers. Base geometry spans Z0–384. Rotors use local Z4.25 to 269.5. This slight gap between fitted races prevents overlap at every yaw. Radius stays below 300 cm, with a smaller 226 cm clearance envelope below Z84.

All triangles carry their own sRGB triplet followed by 9 coordinates in the game's winding. The (255,250,255) triplet is the district lamp mask and the (255,184,74) triplet is the interactive vent signal. The static palettes never use R=255. Blender preview colors and runtime masks coexist in each material. Custom export_rgb stores the original bytes.

| District pair | Theme | Physical motif | Lamp RGB | Near tris | Far tris | Portal tris |
|---|---|---|---|---:|---:|---:|
| 44–45 | abyss | Ribbed pressure bell and trailing jelly | 75,234,255 | 7,824 | 1,240 | 2,332 |
| 46–47 | salt | Horizon clock and three stringed vanes | 255,211,113 | 7,050 | 1,198 | 2,168 |
| 48–49 | bloom | Basalt roots and folding gills | 113,255,211 | 7,392 | 1,212 | 2,212 |
| 50–51 | caldera | Twin boilers and weighted governor | 255,118,50 | 7,968 | 1,192 | 2,312 |

Mount undertow_THEME_portal at the center of the existing threshold. The profile is inside X0..80, Y±310 and Z0..340 with a clear Y±235 by Z0..285 passage. The shared 492-triangle undertow_vent has a floor pivot, a status lens at (33,0,93) and radius ≤42. Its body stays below 128 cm.

## Story markers

The eight ornaments mount at Z150 on solid upper wall faces above the side benches, inside X0..95, Y±308 and Z0..365 from the wall origin. Each uses six color sections. Leave them cosmetic.

| Asset | Location | Relief | Tris |
|---|---|---|---:|
| undertow_story44 | Bellwater | Helmet with recovered hose and illuminated mask | 2,084 |
| undertow_story45 | Sounding Lock | Search sweep and tethered probe | 1,848 |
| undertow_story46 | Sun Choir | Winged lyre with strings and sun rays | 1,828 |
| undertow_story47 | Argent Steps | Quarry ascent, survey line and summit flag | 1,548 |
| undertow_story48 | Lantern Root | Suspended seed-pod garden | 1,636 |
| undertow_story49 | Violet Hollow | Crystal moth and luminous eyespots | 1,408 |
| undertow_story50 | Cobalt Spring | Coupled pump wheels and overflow conduits | 2,012 |
| undertow_story51 | Ash Weir | Molten spillway and three sluice gates | 1,784 |

## Authoring and checks

Use Python 3 with -B for the following scripts in Art. Use Blender 5.3.1 in background with -b --factory-startup -t 1 --python-exit-code 1 -P for Studio scripts. Both scripts regenerate and immediately reopen their own .blend files. Append -- --check to inspect without overwriting.

1. Undertow.py and UndertowStories.py generate the native models from the same primitives as the editable scenes. The two generator files remain authoritative when regenerating after manual changes.
2. UndertowQA.py checks paired edges, signed volume, material tags, budgets, exact portal triangle clipping and radial bounds including intersections at Z84. UndertowPlanes.py checks same-facing coplanar paint by polygon clipping. UndertowStoryQA.py --strict checks the eight wall kits. Single-thread Blender additionally verifies triangle-level connectivity of authored islands.
3. UndertowStudio.py and UndertowStoryStudio.py reopen and compare all 58,740 serialized triangles including vertices, winding and material IDs. The first checks 1,928 animated transforms across the four district pairs and both detail tiers. It keys one illustrative turn over ten seconds. Gameplay owns actual speed.
4. UndertowStudy.py and UndertowStoryStudy.py draw the CPU previews with NumPy and Pillow. These are offline geometry studies under virtual studio lighting. No engine process was run. UndertowRead.py compares 288 silhouette pairs using three distances and 24 camera and rotor combinations per theme, including the 31.2 and 36.3 m detail thresholds with 94° horizontal FOV at 1920 px. Mean intersection-over-union per theme is 90–93%, minimum individual 87.7%. Gray is shared coverage, amber near-only and cyan far-only. The spore flower has the most change around thin filaments.

## Reference notes

The jelly's bell, trailing tips and restrained lower lights draw on [MBARI's description of Atolla](https://www.mbari.org/animal/deep-sea-crown-jelly/). The soundboard, pegs and six-string idea came from [the Detroit Historical Society's Aeolian harp](https://www.detroithistorical.org/learn/online-research/collection/object/harp-aeolian). The organic and thermal silhouettes draw on [Kew's plant and fungus guide](https://www.kew.org/read-and-watch/13-creepy-plants-fungi) and [the National Park Service's hydrothermal overview](https://www.nps.gov/yell/learn/nature/hydrothermal-features.htm). All geometry was authored procedurally here. The manually reduced distant versions preserve slots, axes and moving shapes, in line with [Blender's caution on decimating already economical meshes](https://docs.blender.org/manual/en/4.1/modeling/modifiers/generate/decimate.html).
