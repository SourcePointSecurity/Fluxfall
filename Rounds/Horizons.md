# Horizons, rounds 61–70

The plan was to make districts recognizable from the skyline, give ground combat more route choices, and signal the contents of buildings from the street. Existing movement, map, weather shelter and enemy navigation use the same arena interfaces.

| Round | Change | Verification |
| --- | --- | --- |
| 61 | Six new 9 × 9 plans bring the total to 16. Canopy Walk, Breakwater, Meridian, Old Quarter, Substation and Glassworks mix long lanes with enclosed blocks. | Both test runs visited all 16 and returned distinct occupancy grids within each run. |
| 62 | Staggered raised planters and trunks make cover in tree-lined lots. Layered foliage changes with climate. | Ground collision and steering checks include the new lots. |
| 63 | Paired banks of electrical equipment, insulators and lit strips flank a central passage. | Solid footprints feed the navigation tests and minimap. |
| 64 | Workshops add offset side entrances, workbenches and sawtooth roofing. | Interior center access and roof protection at the center and opposite corners passed. |
| 65 | New gate crowns use branching canopies, leaning shields, a dial, lanterns, power insulators and a suspended diamond to identify the six districts. | Reviewed source placement. Gate art needs an engine render check. |
| 66 | Three survey skiffs fly a circular route. Instanced hull, engine and light groups share the same turn and vertical movement. | The harness counts 87 pieces and checks altitude with the downward movement allowance. |
| 67 | Suspended cables and lanterns follow the outer wall on all four sides. | The harness checks placement outside the lanes, 48 warm lanterns, no collision and no added map entries. |
| 68 | Architecture uses M_Cladding, lit markers use M_Signal and falling particles retain BasicShapeMaterial. Four palettes include bark and two foliage tones. | A compile-time bound protects the material index. Shader appearance requires engine verification. |
| 69 | Clinics, control offices and storage rooms have distinct side panels, plus window awnings and corner trim. | Cosmetic detail has no collision. The harness rejects solid detail batches. |
| 70 | Slow variations in sunlight and haze follow the district weather, with precipitation counts ranging from 80% to 120% of baseline. | Both runs covered all twelve climate and lighting combinations. Real-time exposure still needs visual review. |

## Offline results

Run from the project root with the local C++ toolchain available.

| Command | Unique grids | Interiors | Large halls | Routes | Climbable banks | Sheltered lots |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `python Rounds/VerifyFrontiers.py 256` | 256 | 4,357 | 612 | 18,432 | 1,083 | 6,058 |
| `python Rounds/VerifyFrontiers.py 120 757` | 120 | 1,960 | 296 | 8,640 | 467 | 2,810 |

Both commands passed. The peak across the sampled layout and perimeter batches was 6,796 instances and 50 batches. These exclude sky traffic, cables, weather and other rendering passes. The harness extracts generation and steering code and uses standalone math adapters with simplified rotations. The checks cover route and geometry invariants. Unreal compilation, frame rate, shader and animation checks are separate.
