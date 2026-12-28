# Filigree workshop collection

Every piece is a rigid collectible. The figure scale is centimetres. +X points out from the wearer, +Z points up. The rotation origin is the center of the axis-aligned bounds. Hold a piece by this origin and fit the camera to its projected bounds. The openings model a pin, forearm, neck or shin as appropriate. No character skinning or gameplay sockets are required.

| IDs | Set | Theme | Lamp tint (sRGB) |
|---|---|---|---|
| 0–3 | Quay | Brass hawser, eye and mooring cleat over petrol-blue enamel | #6CDDDC |
| 4–7 | Kiln | Blackened heat fins and a flame seen through a refractory arch | #FF9A50 |
| 8–11 | Loom | Woven gold strands, indigo enamel, suspended diamond shuttle | #C4A0FF |
| 12–15 | Choir | Plum bell, tuning fork and graduated pipes | #FFDB83 |
| 16–19 | Reef | Branching coral, asymmetric shells, lime pearl and jade leaves | #97E476 |
| 20–23 | Gale | Cobalt enamel, swept silver pinions and guiding star | #76BDFF |

Within each row the pieces run from mantle clasp to cuff, gorget and greave. Model names are lowercase inlay0.tri through inlay23.tri. Portraits use Inlay0.png through Inlay23.png. The model RGB face format preserves one adjustable #FF355C lamp color. The viewer maps this swatch to the set tint. Nine or ten total swatches are used per model. The full-resolution icon is 740 × 740 RGBA with 6.45% nominal air on the constraining axis and all shadows contained in the silhouette.

## Authoring

Finery.blend opens on the editable gallery at actual scale. Each collection contains named assemblies for the base, body hardware and crest. Casting bench is a linked presentation scene. Step frames 1–24 to inspect the individual pieces at menu framing. The text blocks contain the generating Python. Make lasting source edits in the external scripts. A rebuild overwrites the gallery and the triangle files. A direct mesh edit in the gallery affects the linked presentation but does not update the text recipes.

The procedural authoring path and the Blender gallery both use the same vertices rounded to 0.001 cm. The exporter reverses each triangle once for RailArt. The in-game material uses the authored palette and dynamic lamp. The studio portraits add fine metal grain, lacquer reflections, controlled area-light glints and denoised CPU lighting. Roughness nodes are studio-only. The master includes camera and lighting, with no external textures.

## Rebuild and checks

Run from the folder containing Art and Content. Blender 5.3.1, Python with Pillow and a VS 2022 Build Tools installation are sufficient. The native command assumes Build Tools at its default path and compiles one isolated console geometry test under QA.

~~~powershell
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/FineryJoin.py -- --strict
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/FineryStudio.py -- --blend
blender -b -t 1 --factory-startup Art/Finery.blend --python-exit-code 1 -P Art/FineryReopen.py
.\Art\FineryProbe.cmd
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/FineryStudio.py
python -B Art/FineryProof.py
python -B Art/FineryProof.py --small
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/FineryStudio.py -- --spin
python -B Art/FineryProof.py --spin
~~~

For a quick proof append the arguments -- --proof 0 1 2 3 to the portrait command. Generate just the .tri files with python -B Art/Finery.py. The checker writes a grid into QA and leaves the source PNGs intact.

The native probe reads 24 models using RailArt-compatible number and byte limits. It catches incorrect signal colors, flipped or open edge seams, duplicate triangles, inverted total volume, bad origins, malformed sizes, degenerate normals and hidden forward signal geometry. Raster checks span 24 azimuths per piece at 18° elevation. The lamp minimum is evaluated over ±30° of the front. The loader sees between 3,894 and 8,970 triangles and at most 615,421 bytes per item. All 576 projection checks passed. The smallest forward lamp footprint was 84 pixels at 240 × 240.

Blender's BVH verifies one connected attachment group per model with a 0.006 cm tolerance and checks sample points against a minimum arm, throat or leg bore. Intersecting layers are intentional in these assembled assets. This is a game mesh test rather than a manufacturing or fit certification. The reopen script checks all 181,372 triangle positions, winding, pigment slots, one active piece per frame, and projected camera clearance. The PNG check covers dimensions, margin, empty alpha and luminance contrast. These checks do not launch Unreal or validate the final in-game tone mapping.
