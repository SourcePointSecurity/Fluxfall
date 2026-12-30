# World design and test log

## Research and plan

[Josh Foreman’s first-person level design notes](https://joshforeman.artstation.com/blog/PrbL/level-design-for-pvp-fps) informed the use of recognizable landmarks, distinct locations, and circulation around strong positions. [Epic’s navigation settings](https://dev.epicgames.com/documentation/unreal-engine/navigation-mesh-settings-in-the-unreal-engine-project-settings) describe agent dimensions and cell sizes. [Amit Patel’s flow-field guide](https://www.redblobgames.com/pathfinding/tower-defense/) explains searching from one shared destination for many agents. The game uses a custom field built from the solids that Unreal uses for collision.

1. Expand the playable square to 150 metres, keep 24 boundary approaches clear, and expose map rectangles and spawn positions.
2. Design five street plans with distinct plazas, straight avenues, winding alleys and exposed crossings. Preserve a clear opening lane.
3. Add navigable buildings with sheltered routes, working sight lines, open doors, furnishings and local lights.
4. Change sight lines and orientation cues with local landmarks, themed surroundings and environmental details.
5. Validate connectivity and movement across at least 120 seeds. Reuse navigation work when the goal stays in a cell.

## Round 1 · World size and navigation

Expanded the floor and walls to a 150 × 150 metre play area. The 237 × 237 navigation grid uses 64 cm cells with a 54 cm obstacle margin. Map geometry and evenly spaced entry points are available to the HUD and encounter code. Sight lines, fog, shadows, mountains, moving objects and perimeter geometry now use the larger bounds.

A coordinate check confirmed 24 unique spawn points, each more than 15 metres from the next and at least 128 cm clear of the playable boundary and district footprint. The field extends beyond the outer wall. Full route tests follow in round 5.

## Round 2 · District layouts

Crossroads has two intersecting avenues. Freight Row uses parallel transport lanes. The Commons links public squares around a central court. Switchback alternates short streets and blind turns. Arcade uses a perimeter circuit and cross passages. Seeded reflection, heading, and prop choices change each plan.

A source-data check parsed all 35 rows and verified five distinct 7 × 7 plans. Each reserves the starting tile and its eastern neighbour, leaving more than 25 metres clear down the positive X axis.

## Round 3 · Interiors

Added control rooms, clinics and supply depots. Every building has two permanently open 4.2 metre entrances, a solid roof, local light, floor markings, overhead fixtures, exterior signs, furniture and opposing firing windows. The lower walls are solid and the open window height spans 1.11 to 2.53 metres.

A clearance check swept three paths through the paired doors using all four rotations and every one-centimetre grid offset. All 768 sweeps cleared the expanded collision boxes. Rendered interaction remains part of integrated game testing.

## Round 4 · Landmarks and atmosphere

Suspended pallets signal the orbital cargo lift. Glowing exhausts mark industrial heat exchangers. The ice station has a relay dish and the night district has a lantern-lined transit gate. The opening pad now has flanking cover. Crosswalks, road lights, rooftop air handlers, stocked cabinets, operating consoles and medical cots give each place a purpose. Weather particles and shadow distance were adjusted for the larger district.

Checked all 387 landmark height settings. The lowest suspended pallet clears the ground by 440.5 cm, and each landmark maintains more than 7 m of space between its bases.

## Round 5 · Navigation validation and optimization

Cached the reverse search while the player remains in the same destination cell, limited long-distance visibility checks, and replaced spaced line samples with exact grid crossings. The simulation originally found 1,149 steps that touched padded collision cells despite reaching the destination. With grid crossings, the same 1,024 routes reached their destinations with zero such steps.

The independent collision-grid model produced 128 distinct masks across all five districts. Every free cell connected to the origin. The model found 1,590 accessible interiors and checked 3,072 perimeter starts. The Unreal automation case `Flux.Arena.Nav` rebuilds the actual geometry, tests opening lanes, connectivity, every room and spawn, and simulates 1,024 routes to outdoor and indoor goals. Independent simulation results are separate from this engine test.

An additional full pass of the independent steering model covered all 24 approaches to both targets across all 128 seeds. All 6,144 routes arrived without touching a padded obstacle. The final C++ file also passed an MSVC syntax check against the project’s Unreal headers.
