# Wildcoast field guide

The coast changes 24 districts in the 192-district rotation. Enter a fresh ordinary sector in the campaign, PvE or swarm. Watch for the region name when you land. The sequence depends on your save. Special destinations, training and an older sector already in progress retain their own layouts.

[Open the offline district atlas](../Previews/Atlas.html), type **Wildcoast** or choose **Wildcoast wells** under routes. Every card has a 14-second timeline. Play it or scrub it to compare the three rings. The example sectors below use survey seed 757. They are directions for the atlas, not guaranteed locations in your own game.

| Region | Four district cards with example sectors | What to try | Bonus on entry |
|---|---|---|---|
| Lava Fields | 12 Substation, 33 Glassworks, 50 Crossroads, 151 Twin Spires | Cross the furnace grates, take a ramp and fire down the trench. The grates are safe to cross. | Take 4 seconds off Nova |
| Floodwater | 139 Breakwater, 161 Aqueduct, 177 Sunken Court, 187 Slipstream | Follow the shallow channels. The pump shelters give cover at the edge of the water. | Take 4 seconds off Heal |
| Palm Island | 80 Old Quarter, 89 Canopy Walk, 97 Freight Row, 115 Railhead | Break line of sight behind a palm outcrop. Run beneath the awnings to flank a bridge. | Restore 9% of max health |
| Ochre Desert | 3 Aster Yard, 19 Meridian, 107 Reliquary, 129 Tangle Market | Work from one sundial to the next. Use the short shelf as a rest before you rush the open lane. | Ready your dodge |
| Halo Stadium | 25 Halo, 57 Ring Road, 121 Arcade, 147 The Commons | Use the bleachers to break crossfire. The yard lines help judge a dash to the next trophy. | Take 5 seconds off your hero power |
| Cloud Hills | 41 Signal Hill, 62 Windfarm, 71 Overpass, 170 Switchback | Take a ridge for the long shot. Drop behind the pines to regroup with your companion. | Take 5 seconds off your pet power |

## Three wells, any order

1. Open the map with **D-pad right** or **M**. A blue **W** is an available well. Numbered squares mark separate survey sites. Time at the wells pauses while your map is open.
2. Step into blue for **22 mana** and the region bonus. Its safe window lasts 10 seconds. A dash is welcome, and no use prompt is required.
3. An amber **!** gives **2.4 seconds** to leave. When the center turns red, an **X** marks a **1.6-second** surge. Dodge on contact, jump clear or go around. A pulse can take up to 12 mana once. It never takes health or gear. If you waited inside the ring, step out and back in on blue.
4. Visit all three to raise your shield to at least **29% of max health**. Leave the ring and score 25 more kills to recharge the set. The dash on a banked well means that its reward has already been claimed this round. It can still surge.

## Build checks

- Regenerate the Blender meshes with the project script `Art/Wildcoast.py`. Use `python -B Art/WildcoastCheck.py` to check the 17 meshes, 24 layouts, assembly vertex limits and shoreline clearance.
- Compile `Rounds/WildcoastProbe.cpp` as C++17 with `Source/Flux` on the include path. It checks visit orders, pause and rearm timing, mana loss, dodge, boundary positions and preservation of old maps.
- `python -B Rounds/VerifyFrontiers.py 2304 127653 wildcoast` runs 288 unique layouts with the actual yard, includes all 24 plans and verifies 80,640 routes and 1,440 objective returns.
- Run native automation `Flux.Arena.Wildcoast`. The rendered trial uses `-FluxTrial -FluxWildcoast -FluxShots -RenderOffscreen -UseFixedTimeStep -FPS=60` on an isolated user directory. It inspects 72 wells and 24 pinned sectors, with 12 environment views and 6 map views.
- `python -B Rounds/Atlas.py Saved/WildcoastPlans` builds the offline page from seed 757. `python -B Rounds/AtlasTest.py Saved/WildcoastShots Saved/WildcoastPlans` compares markers to source coordinates and checks the keyboard, standard gamepad simulator, drag, wheel, narrow screens and pulse timelines.
