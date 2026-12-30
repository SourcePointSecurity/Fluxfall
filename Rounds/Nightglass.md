# Nightglass • work 821–860

[43 gameplay and comparison frames](../Previews/Nightglass.md) · [Weapon techniques](../Glassworks.md) · [Sky mechanisms](../Art/Nightglass.md) · [Previous release](Slipstream.md)

## A first run

Choose the Gauntlet with Y or G. In the armory, select Side by Side, then hold the trigger on one enemy. A left and right hit within 0.64 seconds pay a bonus. Try the same drill while casting and watch which hand is available. Switch to Roundhouse and aim at the pavement short of a group to get the ball to skip. Pick up Glass Thorns to practice the difference between a tap and a held charge. Torchlight rewards a streak of three connections with a crowned fourth round. The Gauntlet keeps practice separate from your campaign.

## Development and checks

| Work | What changed | How to check it |
| --- | --- | --- |
| 821–824 | Duet paired receivers, alternating grip, independent recoil, left hand spell transition | Hold a target, miss, cast and reload. Each connected pair awards at most one mark. |
| 825–828 | Hailstone feed, skip preview, swept motion, ground contact and area hit | Bank a round and compare a direct strike. The shell tests sampled 480 radial points. |
| 829–832 | Shiver outer wings, staged draw, moving blades and delayed shatter | Use three rounds for the full fan. Geometry checks swept 486 sight lines. |
| 833–836 | Diadem cradle, independent lights, streak and visible chain targets | Compare a miss with a completed chain. Geometry checks swept 247 sight lines. |
| 837–840 | 48 permanent entries through level 720, request priority, 29 filter groups and five in-game sorts | The inventory verifier checks both fresh and older profiles. The 224-gun fixture retains ownership and its last gun. |
| 841–844 | Technique contacts, rank gain, linked signatures and a reversible mana or cooldown reward | The native adapter checked 4,656 magazine configurations and 23 Temper cases. |
| 845–848 | Halcyon, Bellows, Cirrus and Garland with independently moving companions | The Blender source contains 16 meshes and 1,452 sampled animated poses. |
| 849–852 | Seamless 1,024-pixel noise tile, layered sky material, directional light response and animated aurora | The same eight district cameras run with the full sky, clear sky and previous horizon. |
| 853–856 | Workshop support, finish masks, the interactive arsenal and twelve custom gun cues | The offline arsenal tests covered 272 guns, 39 families, six sorts and 14 signature tiers. |
| 857–860 | Simulated controls, save migration, live projectile checks and packaged content verification | Use the checks below. |

### Implementation references

The sky uses a custom material expression for the cloud sampling and a generated tile for the noise. The material varies its lighting and wind with the district, leaving the combat simulation unchanged. The relevant Epic references cover [custom expression inputs](https://dev.epicgames.com/documentation/en-us/unreal-engine/custom-material-expressions-in-unreal-engine), [texture sampling](https://dev.epicgames.com/documentation/en-us/unreal-engine/texture-material-expressions-in-unreal-engine) and [atmospheric lighting](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-atmosphere-component-in-unreal-engine).

The four weapons share the existing Workshop materials. Shiver has 12,856 triangles and Diadem 13,148. The dual grip switches between the mirrored weapon pose and the normal off-hand casting pose. The off-hand and chamber transforms are independent of the weapon's central camera anchor.

### Issues found during integration

The first magazine test simulated the unmodified capacity. MK 3 already adds rounds, so the check now spends the actual equipped count. The trigger trial now checks the shallow zone between weapon activation and the armory Workshop binding. A fixed sky camera initially selected a district introduced in a later map pool. The comparison now pins the original 44-plan selector in a disposable profile for all three passes. Active campaign selection is unchanged.


## Release validation

Editor and Shipping compiled. The full rerun passed all 60 automation cases and 56 other editor scenarios. One earlier parallel run logged an Unreal thread access failure in the automation worker and shader startup call stacks before gameplay. Despite completing its eight poses the editor exited with an access violation, which counted as a failed run. Four isolated repeats and the full repeat all passed. This does not establish that the engine issue is resolved.

The firing trial completed 54 assertions. Endurance reached sector 17 with 319 kills, 4 boss kills and 81 guns. The 480-map survey exercised 6,933 rooms and 3,840 caches. The hand trial covered 39 models and 12 operators. The geometry audit checked 589 meshes and 1,538,798 triangles. The package verifier checked the launcher, executable, prerequisites, pak integrity and 774 required resources. Both save hashes matched. No standalone launch or physical controller test. The gallery uses simulated controls in the offscreen Unreal Editor.

