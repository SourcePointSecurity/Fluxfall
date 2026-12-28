# Breakline world

Eight new districts join the previous 24. The sector remains 210 m across, retaining the existing minimap scale, enemy flow field and 24 perimeter spawn points. Each new district combines two to four 40 m blocks with smaller structures, thoroughfares and four purpose-built beacon plazas. Each block contains a six-door atrium. The long interior spine is open at both ends, and four offset entrances give players and enemies a route around the central sightline.

## Design decisions

The existing generator rotates and reflects a nine-by-nine array of parcels. Cache identity depends on the ordered room list and seeded selection in `AField::IndoorLoot`. The old navigation system uses one floor plane with a margin around solid cover. Keeping new fights on that plane lets the wolf, player and pursuing enemies use the same entrances.

* Epic's [shape grammar guidance](https://dev.epicgames.com/documentation/unreal-engine/using-shape-grammar-with-pcg-in-unreal-engine) informed the use of compound parcels. The existing C++ generator now reads a four-cell `Mm/Nn` block as one structure. The offline harness rejects broken continuations and malformed rows.
* Epic's [level design best practices](https://dev.epicgames.com/documentation/fortnite/level-design-best-practices-in-fortnite-creative?lang=en-US) informed the visible through-routes, flank doors and central approach. Wide openings, framed entrances, overhead names and floor chevrons identify the exits.
* Microsoft's [game accessibility feature guidance](https://learn.microsoft.com/en-us/xbox/accessibility/accessibility-feature-tags) recommends additional cues for information conveyed through colour. The districts pair contrasting finishes with different roof silhouettes, portal titles, lobby signs, physical window slats and three-bar plaza pylons.

## District guide

The last two columns show the first appearance and total visits in the 480-sector survey using campaign seed 757.

| ID | District | Tactical layout and landmark | First wave | Visits |
| ---: | --- | --- | ---: | ---: |
| 24 | Lantern Court | Public promenades and four night markets. Low counters permit firing over the stalls, with an outer loop beneath tiered roofs. | 38 | 10 |
| 25 | Floodgate | Mains divide two parallel approaches. Tall pump banks break diagonal shots, while low service benches protect the outer ring. | 8 | 19 |
| 26 | Dry Dock | Offset tram sidings run beside two crane bays. Hull supports create side cover under a suspended keel. | 68 | 12 |
| 27 | Helix Station | A turning route links staggered plazas. Clockwise interior baffles interrupt the flank sightlines beneath twisted towers. | 94 | 13 |
| 28 | Archive | Alternating reading rooms and long halls. Tall shelves divide parallel lanes with low catalogue counters at selected crossings. | 7 | 16 |
| 29 | Furnace Mile | A central line of climbing banks crosses two casting halls. Jumpable crucibles break up the floor below illuminated hot lines and stacks. | 9 | 14 |
| 30 | Sky Garden | Four nurseries frame a planted central corridor. Low planting beds and elevated foliage preserve sightlines at player height. | 71 | 11 |
| 31 | Relay Keep | A perimeter of stepped ruins surrounds shielded uplinks. Offset blast walls protect short approaches beneath antenna masts. | 12 | 15 |

## Gameplay and presentation

* Two opposite firing slots in each atrium have complementary shutters. In a ten-second cycle each shutter stays shut for 3.5 seconds, slides open over 1.5 seconds, holds open for 3.5 seconds, then closes over 1.5 seconds. The fixed sill controls movement. The moving panel only blocks visibility-channel queries, including weapon traces and line-of-sight checks. It cannot close on a pawn. Permanent impact marks are suppressed at the moving surfaces.
* Steel panels and warning slats move as four shared instanced groups per arena. The scene skips unchanged transforms during the hold phases. Each atrium uses one additional unshadowed point light. The existing shader assets support the new architecture, roads, trim and signal colours.
* The four existing weather families gain alternate finishes and atmospheric lighting on the new plans. Amber Reach uses golden sky light and turquoise trim. Copper Delta has oxidized cladding and green haze. Polar Dusk combines violet sky light with pale roads. Jade Night pairs emerald signals with gold accents. The original biome order and weather simulation remain intact.
* `FluxObjectiveSites(World)` returns five ground-level positions in order of distance from insertion. The first is approximately 20.6 m ahead at (2050, −165, 0) cm. The others cover all four quadrants. Older districts select clear plazas or unoccupied road intersections without consuming random numbers or changing the map records. New districts reserve four plazas with clear approaches and diagonal cover.

## Save compatibility

The original hash modulo 24 remains the legacy selection. For fresh sectors, a separate pair of hash bits assigns roughly a quarter of seeds to IDs 24–31. Seeds outside that branch retain their old geometry. The field checks the saved cache wave and the new district-wave marker before calling the selector. An in-progress pre-update sector keeps the original plan until advancement. This prevents an already collected cache bit from referring to a different room after loading.

The legacy fingerprint combines every blocked grid byte and each ordered rectangle's centre, half size and kind across 480 deterministic layouts. The original source produced `10684224511283198599`. The legacy replay matched it exactly. This check covers geometry and ordered cache inputs. The separate Unreal integration checks passed the legacy active-sector case.

## Offline verification

The standalone math harness extracts combat-space generation, grid marking and steering from the production source. It uses a small vector adapter for cardinal rotations. It does not launch the game.

| Command | Unique grids | Interiors | Large halls | New atria | Spawn routes | Beacon sites |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `python Rounds/VerifyFrontiers.py 480 757` | 480 | 7,679 | 1,427 | 337 | 46,080 | 2,400 |
| `python Rounds/VerifyFrontiers.py 480 757 legacy` | 480 | 7,723 | 1,134 | 0 | 46,080 | 2,400 |
| `python Rounds/VerifyFrontiers.py 256` | 256 | 4,054 | 748 | 130 | 24,576 | 1,280 |

The modern seed-757 run additionally simulated all 2,400 objective returns to insertion. It sampled all six entrances of each new atrium, four clear approaches to each new beacon site and the full shutter cycle at 60 samples per second. All checks passed. The highest sampled layout and perimeter count was 6,902 instances and 54 batches. These figures exclude sky, weather, labels and separate rendering passes.

The integrated `FluxSurvey` now expects 480 maps, 32 plans, 120 wardens and 2,400 objective sites. It checks room and cache availability, quadrant spread, perimeter placement, selected pursuit routes and every beacon return. `Flux.Arena.Nav` also compares unchanged plans against the legacy generator. Engine collision response while shutters travel, controller play, visual contrast and frame timing still need verification in Unreal.
