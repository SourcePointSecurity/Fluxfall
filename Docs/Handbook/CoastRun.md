# Wildcoast crossings

Spend your dodge to get into cover, then run through both striped lines to get it back. A successful crossing also gives you **2.4 seconds of Haste**, raising movement speed by **18%**. If you already have a longer Haste effect, you keep it.

## Find a route

Each of the 24 [Wildcoast districts](Wildcoast.md) in campaign, PvE and swarm has four crossings. One is within 40 metres of the starting point. They follow the terrain when a district is mirrored.

1. Press **D-pad right** or **M** to open the map. Look for a pair of solid cyan bars. Dim, split bars mean the route is recharging.
2. Approach either line from outside. Look for two rows of ivory arrows and a pair of brass plates at each end. Their side lights show the charge.
3. Run straight through both lines within **2.6 seconds**. Stay on the ground between the side markers. A steady full-stick run works. You can sprint or dodge to get across faster.
4. Listen for the local sound and watch for **Haste**. The route takes **25 seconds** to recharge. The other three are ready independently.

Walking in halfway, jumping over the lines or leaving through the side gives no reward. Just circle back and try again. Crossings cost nothing and never take health, mana or gear. The three numbered wells keep their own timing.

## Read the coast

| Region | What moves | What you hear on a crossing |
|---|---|---|
| Lava Fields | The caldera spits molten rock above its rim. | A pressure vent and falling cinders |
| Floodwater | Brass impellers shed spray from the pump wheels. | A sluice opening and the mill catching |
| Palm Island | Two broad fins lift a reef ray out of the sea. | A splash and a falling sheet of water |
| Ochre Desert | Long-tailed kites bank above the sundials. | Silk snapping in a gust |
| Halo Stadium | Pennants fly over a crowd with a travelling wave of lights. | A swell of cheering |
| Cloud Hills | Three-winged seed pods spin above the pines. | A flutter of leaves |

The scenery has no collision or damage. Aiming steadies the new scenery. Reduced motion holds it still, and reduced flash removes the extra particles and local lights. The map markers, dodge refresh and Haste work on every graphics preset.

## Development

The art source is `Art/CoastRun.blend`. The generator and studio readback are in `Art/CoastRun.py` and `Art/CoastRunStudio.py`. Run each with Blender 5.3 in background mode using factory startup, automatic scripts disabled and one thread. The studio checks the colors and coordinates of every exported triangle before drawing the proof.

Run `python -B Art/CoastRunCheck.py` to verify the ten meshes, map contrast and six PCM sounds. The `Flux.Arena.CoastRun` automation check covers the game’s four-route selection, both mirrors, timing, difficult approaches and motion limits. The `-FluxTrial -FluxWildcoast` replay checks assembled scenery, walkable approaches, payouts, cooldowns and teardown alongside the existing well circuit.
