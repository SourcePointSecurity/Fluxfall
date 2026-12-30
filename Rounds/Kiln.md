# Kiln • work 621–660

[Range and material comparisons](../Previews/Kiln.md) · [Firing techniques](../README.md) · [Blender mechanisms](../Art/Kiln.md) · [Previous release](Fathom.md)

Pick a favorite technique and take the gun through the campaign. Temper rewards successful execution. On a gun at MK 3 or above you can turn those marks into a small mana return by combining the technique with its second signature condition. This gives a spell build a reason to weave in well-timed shots.

| Work | Changes |
| --- | --- |
| 621–625 | Five new modular Blender assemblies, 97 demonstration frames, indexed rotating parts and operator pins. |
| 626–630 | The Cadence tap window, Bellows turbine, closing Cleaver sleeves, Trident burst and Pitch charge each respond to the trigger state. |
| 631–635 | Compound shots earn a single direct hit credit. Pitch remembers its owner, follows moving targets and checks cover again before dealing splash. |
| 636–640 | Forty unique guns, late variants through level 600, new armory filters and priority for missing families at the Salvage desk. |
| 641–645 | Five permanent Temper ranks per gun. The double condition pays mana with a shared recovery and an equipped-weapon check. |
| 646–650 | Two more signature tiers, comparison panels, salvage projections and the offline Arsenal and Workshop previews. |
| 651–655 | Moving lamps, action carriers, sight checks, handoffs, scaled controller feedback and eight original firing and mechanism sounds. |
| 656–660 | Live firing tests in the loaner range, controller menu nesting, delayed combat credit on a fresh test character and rendered texture comparisons. |

## Range results

The loaner test took 536 off a plate on the first Cadence shot and 863 on the timed shot. A partial Trident magazine stopped after two rounds. The reload restored a full three-round burst. The Pitch test fired into a wall, one shield, a moving target and three targets separated by a divider. Each charge tracked its recipient and respected the obstacle. One charge remained paused while the simulated player entered the armory, opened the Workshop with RT and backed out twice.

The same script changed guns before a live charge went off in an isolated sector. The original launcher earned the mark. There was no mana refund for the holstered gun. Firing in the loaner range did not earn campaign marks.

## Art and controls

The geometry checks sampled 275 magazine handoffs, 726 pivot placements and ten operator emblems per new family. Released magazines cleared the receivers. The grip intentionally overlaps the seated magazine slightly. Two material passes covered all 35 weapon families. Both ran on Unreal’s offscreen renderer so the test could inspect the Workshop tile and tangents. The gallery contains 10 firing captures and 11 paired material comparisons.

Use the Proofroom from the title screen to test every family on the loaner rack. The in-game technique reticle carries the timing cues even with controller vibration turned down.


## Release validation

Unreal 5.9 Editor and Windows x64 Shipping compiled. All 45 automation cases and 41 additional Unreal scenarios passed. The fixed-seed survey visited 480 layouts, 44 plans and 7,312 rooms. Endurance finished at sector 17 with 321 kills, four wardens and 79 weapons. Art validation checked 443 meshes and 1,195,386 triangles. The Windows package passed checks for both executables, the redistributable, archive integrity and 552 required resources. The controller inputs were simulated. The standalone stayed closed and both original save hashes matched.

