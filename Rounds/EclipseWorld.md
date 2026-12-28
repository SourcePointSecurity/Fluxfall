# Eclipse world, rounds 141–160

This pass expands the district generator from 16 to 24 plans. The arena still spans 210 metres, with 24 perimeter spawns and a clear opening lane along +X. The campaign continues to select the biome independently. Changing the number of plans and parcel variants can change the geometry associated with an older seed.

## Work and checks

| Round | Change | Check |
| --- | --- | --- |
| 141 | Aster Yard has four corner halls, garden courts and a petalled gateway. | The first sweep found a missing climbable route on seed index 25. Added explicit vault lots and repeated the sweep. |
| 142 | Railhead runs parallel sidings between a pair of freight halls. | Checked the centre lane and routes from all perimeter approaches. |
| 143 | Aqueduct has two long arcades connected by a transverse crossing. | Checked navigation around the paired piers. |
| 144 | Reliquary surrounds an open court with staggered ruins. | Checked interior access through the rubble lanes. |
| 145 | Windfarm places turbines across open and sheltered routes. | Checked full groups of three rotating blades and their nonblocking flags. |
| 146 | Sunken Court concentrates low vaults and braziers around a broad plaza. | Checked traversable banks and distributed room targets. |
| 147 | Signal Hill places receiver terraces along alternating streets. | Checked approach routes, cover and cache spread. |
| 148 | Halo links a ring of sheltered crossings to four signal corners. | Checked all district names and the 24-plan coverage mask. |
| 149 | Split tram sidings have staggered flatbeds, exposed wheels, glowing couplers and rails. | Only the car bodies contribute collision. The harness checks cosmetic batches. |
| 150 | Ruins use stepped masonry, corner blocks and capstones. | Ground collision contributes to the same occupancy grid used by pursuit. |
| 151 | Aqueducts carry lit mains above paired piers and angled braces. | Checked open crossings and overhead clearance in the layout data. |
| 152 | Local wind drives turbine assemblies on lots and gateway towers. | The blades are grouped in threes in the instanced mesh data. |
| 153 | Distinct crowns add signal lights, mechanical frames, rays, halos and antenna racks. | The layout sweep visits every crown. Visual alignment needs a rendered view. |
| 154 | A cached reader batches Blender dishes and fire bowls by finish. | Validated all 1,148 dish triangles and 834 brazier triangles, colour ranges, elevations and mounting radii. |
| 155 | A solar transit, segmented corona and seven descending sky trails change the skyline. | Reviewed sky coordinates, synchronized head and tail indices, and disabled collision. |
| 156 | Climate grading, up to six flickering firelights and a shared contact light supplement existing illumination. | Checked the twelve biome and lighting combinations. Exposure requires rendering. |
| 157 | Fire bowls emit rising embers with wind drift, shrinking tips and nearby blast displacement. | Checked shared instance transforms and safe handling when far from any disturbance. |
| 158 | Three hinged segments form each wind pennant. Local impacts briefly increase its deflection. | Checked segment counts and nonblocking flags on every sampled layout. |
| 159 | Wall contacts and blasts feed a 104-piece spark pool with gravity, bounce and drag. A 48-slot ring retains small surface marks. | Tested the production chip integrator at 24, 60, 120 and 240 updates per second. Verified the ballistic position at a quarter second, floor bound, rebound, damping and expiry. |
| 160 | The offline harness now checks fixture dimensions, reactive mesh groups, debris motion and room-based cache distribution. | Every run below passed. The harness requires at least four accessible cache choices spanning three quadrants. |

## Offline runs

Run `python Rounds/VerifyFrontiers.py N [campaign_seed]` from the project directory. The adapter extracts arena geometry, steering and chip integration from the game source and compiles a temporary standalone runner. The cache check mirrors the room selection in `AField::IndoorLoot`. The 300-sector run uses the campaign survey's base seed and sector increment of 7,919.

| Sectors | Base seed | Distinct grids | Interiors | Large halls | Routes | Climbable banks | Sheltered lots |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 256 | 0 | 256 | 4,084 | 640 | 18,432 | 932 | 5,738 |
| 120 | 757 | 120 | 1,914 | 274 | 8,640 | 388 | 2,651 |
| **300** | **757** | **300** | **4,868** | **712** | **21,600** | **1,018** | **6,769** |
| 512 | 30,112 | 512 | 8,110 | 1,256 | 36,864 | 1,716 | 11,340 |

The 120-sector sample is a subset of the 300-sector campaign. The largest sampled layout and perimeter contained 6,910 instances across 54 batches. This count excludes the atmosphere, fixtures, weather and separate skyline meshes.

## Runtime review

The actor owns each scene component. Sector replacement discards the old animation state and builds fresh instance pools. The impact API accepts confirmed world contacts from gunfire, projectile and hazard code. Only the latest disturbance drives the shared light and temporary wind impulse. Previously launched chips continue moving until they expire or their pool slots are reused.

The decorative chips bounce on the floor plane only. They can pass through nearby walls. Marks use thin discs and can protrude at corners or disappear behind raised trim. Blender fixtures, cloth, fan blades and small attachments use the collision of their parent structures. The offline tests use simplified rotations and cannot verify Unreal rendering, GPU cost, shader colour, input or full mission execution. Those require the separate engine checks.
