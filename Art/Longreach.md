# Longreach architecture and kinetic landmarks

The canopy transfers water between four pouring inlets and a two-start screw. The orange mountain works pivot an open industrial skyhook between cable stays and stacked ballast. An azimuth scale, captured sun and copper telescope rotate above the alpine monastery. Small suspended bells remain visible in both distance tiers. Recessed shutters, stone skirting and roofline details use solid geometry.

| Family | Districts | Landmark near / far | Facade / portal | Console | Emission |
|---|---|---:|---:|---:|---|
| canopy | 52–55 | 8788 / 1436 | 1936 / 1852 | 1380 | #68F5EF |
| driver | 56–59 | 8492 / 1252 | 1816 / 1888 | 1340 | #FFD17A |
| summit | 60–63 | 8020 / 1476 | 1656 / 1716 | 1372 | #FFC454 |

## Mounting

All 33 long_*.tri files go in Content/Models. Use long_FAMILY_base and long_FAMILY_rotor together, with _lo appended to both for a distant pair. Keep rotation continuous through the swap. The rotor pivot is 470 cm directly above the base, rotating about local Z. Static geometry ends at Z469.5. The lowest moving surface begins at Z472. The 2.5 cm gap and full-radius envelope hold at every yaw. The assembly is inside a 350 cm radius and 920 cm height. The skyhook has its clearest entry profile 70–115° across the lane, the telescope 0–35° or 145–180°.

Portal, facade and story assets face +X and sit flush at X0 with Z0 at the bottom. Portals occupy up to 90 cm depth and Y ±335 within 410 cm height. Every triangle clears the inner passage of Y ±245 by Z315. Facades are within 110 cm depth and Y ±320 by Z570. The story reliefs are within 88 cm depth and Y ±230 by Z300. Place them above solid workbenches. All movement and collision remain in the world system.

The long_FAMILY_console pivot sits at floor center, radius ≤48, height ≤144. The front status lens radius is 21 cm at (29,0,110). All palettes are sRGB. Reserve RGB (255,250,255) for the family lamp and (255,184,74) for the responsive lens. A pair of upward chevrons gives the same wind instruction in every district, including in grayscale. The runtime can change the lens emission without recoloring the whole console.

## Twelve story reliefs

The long_FAMILY_story0 to story3 index resets in each region. One through four square seals repeat the district position on the lower frame. Canopy uses a miniature stepped cascade, a seven-petal orchid, nine siphon columns and a partially flooded archive. Driver has a crane, a balance weighing ingots, a furnace gauge and a launching sled. Summit has a set of cast bells, a pipe organ, a stained-glass rose and an orrery. Each uses 752–2192 triangles and no more than six materials.

## Rebuild and inspect

Use Python 3 with NumPy and Pillow. Run Longreach.py to regenerate .tri files. LongreachQA.py checks serialized colors, winding, sections, duplicate faces, closed edges, clearance including clipped triangles and per-mesh budgets. LongreachPlanes.py checks coplanar overlaps between colors. LongreachStudy.py renders the comparative studies with approximate light. LongreachLOD.py uses a 94° horizontal perspective, 166 cm eye and 125 cm plinth. Across 144 sampled orientations and camera distances from 33.6 to 68.6 m, minimum near/far silhouette intersection over union was 91.77% canopy, 93.53% driver and 93.71% summit. Orange pixels in LongreachLOD.png are near-only. Mint pixels are far-only.

From Art run Blender 5.3.1 in background with `--factory-startup -t 1 --python-exit-code 1 -P LongreachStudio.py` for the animated Blender source or append `-- --check` for verification only. Native groups retain named details and per-material export_rgb data. The final scene reopened and passed 60,324 triangle comparisons and 1,446 posed socket checks. LongreachContact.py checked that no meshes had disconnected solids. These are geometry and camera studies. In-game lighting, visibility culling and frame times require the integration run.

