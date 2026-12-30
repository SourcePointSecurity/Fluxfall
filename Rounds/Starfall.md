# Starfall • work 701–740

[Operator guide](../Starfall.md) · [Offline planner](../Previews/Crew.html) · [Gameplay gallery](../Previews/Starfall.md) · [Previous release](Undertow.md)

## Picking a lane

With Lyra, look for a clear angle across a group. Sweep it once to mark each enemy. If a survivor ducks behind a wall, step around the corner while its diamond is hollow. For a single warden, switch to Needlepoint and make sure your first round lands on the intended target.

With Beryl, move across enemy fire and drop a bell in the middle of the lane. Charge it quickly against a volley. A current farther down the lane catches anything you miss. For a shield build, start with Shelter chime and check the shield meter before casting again.

| Work | Changes |
| --- | --- |
| 701–704 | Two deployment models, moving meridian, shoulder escapement, fitted armor and individual portraits. |
| 705–708 | Two operator badges, crew carousel wrap, selection screens and deployment. Prior operator indices stay stable. |
| 709–712 | Six two-rank talents and three advanced decisions per operator. Budget checks, prerequisites and resets follow the existing shard rules. |
| 713–716 | Star Loom records unique living targets, tracks the window and telegraphs the final volley. |
| 717–720 | Needlepoint focuses repeated strikes. Constellation trades damage for extra marks and stuns. An obstructed strike waits up to 1.5 seconds for sight. |
| 721–724 | Ward Bell tests the swept path of incoming bolts, counts charges and releases at capacity or expiry. The empty bell dissipates harmlessly. |
| 725–728 | Shelter chime replenishes shield. Thunderclap rewards catching larger volleys. Current and bell contacts resolve in travel order. |
| 729–732 | Animated bell hardware, glass material, a simplified sigil path and distinct activation, catch and release sounds. |
| 733–736 | Persistent crew allocation, four saved build slots, locked-in cast choices and the twelve-operator planner. |
| 737–740 | Armor and badge fitting, interruption checks, controller and keyboard playback and full and simplified captures. |

## Verification detail

The planner tests exercise 26,244 rank and mode snapshots, 264 preset budgets and 2,970 utility boundaries. Blender reopened the original scene and checked 432 armor combinations and 241 keyed phases for each new operator. Placement tests covered 74 badge mounts and a 3,535-pose hand and weapon sweep.

The sphere test sweeps three radii and 102 offsets at 120 orientations. Its edge cases include a tangent, a stationary point, a chord that crosses the entire volume in one tick and a projectile stopped by a current. A timing test hides a marked target, changes the upgrade after the cast and confirms the original burst when the target returns.

[Blender character notes](../Art/Starfall.md) · [Ward study](../Art/WardBell.png)


## Release validation

Unreal 5.9 Editor and x64 Shipping compiled. All 50 automation cases and 46 other Unreal scenarios passed. A 480-map survey covered all 52 plans, 6,933 rooms, 521 atriums and 2,400 sites. Endurance reached sector 17 with 321 kills, four bosses and 79 guns. Hand validation covered all 35 weapon families and 12 operators. The gallery includes 32 captured frames. Mesh validation covered 486 files and 1,335,862 triangles. The Windows launcher, game binary, prerequisites, pak and 625 required resources passed inspection. Controls were simulated in Unreal Editor. The standalone stayed closed and both original saves retained their hashes.

