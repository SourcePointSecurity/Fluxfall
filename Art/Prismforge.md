# Prismforge fittings

Four open optics sit above the stock receiver. Four side mechanisms attach separately. Names on disk are lowercase prism1.tri to prism8.tri, independent of the preexisting prism_frame family. Eight square transparent Cycles icons use Prism1.png through Prism8.png in Content/Portraits. Each module carries six swatches. Replace signal #FF2945 with the corresponding lamp color below and let earned gold override **only** trim #B7A074 to #FFCF67. The signals identify each module after a finish change.

| ID | Design | Light | Triangles | Clear axial radius at scale 1 |
|---:|---|---|---:|---:|
| 1 | Anchor, vernier telescope | #31E5DE | 2852 | 1.682 cm |
| 2 | Drift, paired swept vanes | #FFB444 | 1352 | 1.695 cm |
| 3 | Blink, open horseshoe | #BB83FF | 2020 | 1.750 cm |
| 4 | Still, clipped triangle | #A8DCFF | 1476 | 1.770 cm |
| 5 | Lockstep, flanged piston | #FF6B69 | 1776 | |
| 6 | Tandem, counterrotating impeller motif | #9CEB74 | 2068 | |
| 7 | Loom, crossing arcs around a crystal | #FF71D9 | 1496 | |
| 8 | Pendulum, jeweled pallet and escapement | #FF8C43 | 1492 | |

## Fitting

Model coordinates are centimeters, +X firing, +Y right and +Z up. Each sight's reference point is on the line of aim. Preserve Y0 Z11 at the optic center. The optics share a contact foot at local Z −2.90 with X ±1.84 and Y ±1.61. The complete bounding box lies within X ±4, Y ±2.65, Z −2.90 to +2.60. No optic contains a lens face crossing the central aperture. Each side unit contacts the left of the receiver at Y0. Its outward envelope is X ±4.10, Y −3.15 to 0 and Z ±2.45. Reflect with the full left assembly on Duet. All module art is readable in reflection.

### Representative fits

The camera studies used the following local transforms at scale s. The rail adapter is 2.7s×2.06s, the side adapter 3.64s×1.87s. Top and flank list the sampled receiver planes. The visual test seats the bridges a further 0.32 cm inward. Live mounts, display angle, lighting, colors and camera recoil are under engine control.

| Receiver | Rail X | s | Side XYZ | s | Top | Flank |
|---|---:|---:|---|---:|---:|---:|
| Kestrel | 16 | 1 | 12, −4, 2.7 | 1 | 6.699 | −3.426 |
| Recurve | −8 | 1 | −0.4, −4.52, 2 | .88 | 6.480 | −3.855 |
| Duet | 13 | .78 | 10, −3.6, 1.9 | .81 | 8.317 | −3.428 |
| Hailstone | 5 | 1 | 11, −6.54, 3.62 | 1 | 7.221 | −5.985 |
| Shiver | −8 | 1 | 8, −3.96, 2.4 | 1 | 7.023 | −3.595 |
| Diadem | 6 | 1 | 6, −4.45, 2.6 | 1 | 7.285 | −3.890 |

## Rebuild

Run Python with -B from Art. Prismforge.py rebuilds the eight .tri files. PrismQA.py verifies disk equivalence, glow isolation, mounting footprints, unique faces, closed directed edges, signed volume and every projected triangle against the sight channel. After rendering, add --icons to verify icon alpha and framing and to reproduce Prismforge.png. PrismPlanes.py checks coplanar paint. With Blender 5.3.1 use `--background --factory-startup -t 1 --python-exit-code 1 -P PrismStudio.py -- --icons` for eight fully editable scenes and their transparent 512² renders. Use --check instead of --icons for a reopen test. The reopened scenes matched all 14,532 triangles and swatches. PrismContact.py found one connected assembly per part.

PrismFit.py uses the Highline glove source and the six game assemblies. Add --render for PrismBench, PrismAim and PrismHip close studies plus PrismField with a 94°/76° pair of horizontal FOVs. PrismDynamic.py checks full linear action travel, representative secondary pivots and 101 magazine samples per family. The first Recurve side placement needed adjustment so the bridge would clear the moving carrier. The revised fit above passed. The paired Duet module envelopes retained at least 5.71 cm lateral separation across the tested viewing, firing and ejection sweeps. Pillow and NumPy are needed for the optional image and motion tools. These tests cover the six listed weapon assemblies. The remaining production anchor table and live gameplay checks are separate from this art kit.

