# Frontiers · World rounds 21–30

## Research and implementation plan

Epic’s [instancing guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/instanced-static-mesh-component-in-unreal-engine) informs the batching strategy. Collision and render settings belong to the shared component, so cosmetic trim stays separate from the blocking architecture. [Epic’s fog documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/exponential-height-fog-in-unreal-engine) informs the protected near field and weather transitions. [Josh Foreman’s notes on first-person level design](https://joshforeman.artstation.com/blog/PrbL/level-design-for-pvp-fps) suggest testing both circulation around cover and local landmark recognition. [Amit Patel’s flow-field explanation](https://www.redblobgames.com/pathfinding/tower-defense/) describes the shared destination search used by the horde.

The plan starts with a wider boundary and ten street networks. It then adds multi-room halls, local route variations, traversal lanes, landmark silhouettes, surface information, lighting, and sheltered weather. The final pass measures accessibility across the generated geometry. Each entry below includes a check. These are offline checks and do not launch the game.

## 21 · Boundary and approaches

The playable square grew from 150 m to 210 m per side. The floor covers 44,100 m². Each of the four perimeter streets has six approach points at 96.5 m from the centre line. The surrounding structures, mountain ridges, rotating turbine and dock collar moved with the boundary.

The coordinate check found 24 unique entrances. Each is more than a metre clear of both the district footprint and the perimeter wall. The edge pursuit test checks that an enemy follows the player to the last walkable cell and stops there.

## 22 · Ten district plans

The five original road networks now span 9 × 9 parcels. Slipstream adds paired fast lanes. Ring Road makes a loop around a central street. Tangle Market weaves stalls and stations through narrow passages. Overpass alternates shelters and angled approaches. Twin Spires places paired terminals on opposite sides. Rotations and reflection change the route into each district.

A plan check parsed all 90 rows and confirmed ten different layouts, paired double parcels, and the reserved opening. The steering test checks three lines through a four-metre-wide opening for the first 25 m in every layout.

## 23 · Four-exit interiors

Terminals and research halls occupy two adjacent lots. Their combined footprint is 34.24 × 15.24 m. Offset partition walls, window sills, benches, lamps, equipment and four entrances create two shorter rooms connected by a cross passage. Each hall has a clear centre for a loot cache. Elevated lintels and roof panels stop bullets while leaving floor movement open.

The 256-seed test found 558 halls and at least one hall on every map. Every hall centre belonged to the open navigation component. The route test directs enemies to a hall in each run.

## 24 · Parcel variation

Market stalls, banked cover, transit canopies and staggered industrial props can occupy the same service sites in different runs. The layout generator always reserves room for a covered passage and a climbable bank. Prop headings and offsets vary within their lot.

The harness compared occupancy grids byte for byte. All 256 were distinct. Every map had at least eight accessible interiors and the starting pad remained clear.

## 25 · Traversal and elevation

Equipment banks have 26 cm steps at both ends and a 104 cm platform. Opposed banks leave a path down the middle. Ground enemies can pass between them or flank the ends. Warning circles now trace downward from their aim points. Strike origins follow the surface and melee attacks target the player’s actual height.

The geometry check counted 1,186 paired bank sites across the sweep. The Unreal test named Flux.Arena.Elevation checks marker and blast offsets for the deck, all stair heights and two crate tops. The C++ files passed standalone syntax checks. Player movement and live physics require the engine test.

## 26 · Landmarks

The eastern pad exit has a district-specific silhouette. Examples include the suspended direction cross, cargo gantry, market canopies, banked vanes and paired spires. The structures retain an open view toward the initial enemy. Upper floors, windows, antennae and roof equipment interrupt long repeating rooflines. Upper floors are scenery.

The sweep included all ten district indices. The entrance lane stayed open after adding the beacon supports.

## 27 · Surfaces and batching

Inset drains, painted road edges, worn runway markings, pad stripes and curb details now distinguish streets from shelter. Thin decorative marks use render-only batches with distance culling. They cannot catch a moving capsule.

The harness checked all lot meshes for positive dimensions and rejected decorative collision. The largest layout in the 256-seed sweep used 6,441 lot instances. No layout exceeded 37 lot batches. These counts exclude the perimeter scenery, common deck, weather, lights and labels. They are not frame-rate measurements.

## 28 · Lighting

Each biome has three lighting states with different sun heights, intensity and haze. Low-angle fill softens the darkest room walls. Interior and exterior light ranges are limited so distant buildings do not require active point lighting.

All twelve biome and lighting combinations appeared in the deterministic sweep. The check covers selection and compilation. It does not measure perceived brightness.

## 29 · Sheltered weather

Wind gusts affect the rain, dust, sparks and snow. The roof lookup uses one tile per parcel. Long halls register both halves. Particles below a roof move beneath the deck until they emerge outside. Fog and lamp variations update less frequently than movement.

The sweep registered 6,316 covered parcels. Centre and opposite-corner checks passed in all 4,717 rooms, including both ends of every hall. The sky above each test room and the outdoor starting pad stayed open.

## 30 · Offline route regression

[VerifyFrontiers.py](VerifyFrontiers.py) extracts the actual C++ lot generation, occupancy, roof lookup and steering methods into a temporary console test with lightweight math adapters. It uses a C++20 compiler and Python’s standard library. It checks every free cell, all entrances, room centres, 16 cm movement steps, unreachable targets at the boundary and duplicate layouts. The test does not start Unreal or touch a game save.

| Command | Unique grids | Interiors | Halls | Routes passed |
|---|---:|---:|---:|---:|
| `python Rounds/VerifyFrontiers.py 256` | 256 | 4,717 | 558 | 18,432 |
| `python Rounds/VerifyFrontiers.py 120 757` | 120 | 2,195 | 264 | 8,640 |

The second run follows campaign seed 757 and the campaign’s actual biome ordering. Each map is tested from 24 approaches toward the starting pad, a selected room and a selected large hall. The adapter models quarter-turn collision boxes and conservative cylinder footprints. It omits rendering, animation, live physics and simultaneous crowd separation.
