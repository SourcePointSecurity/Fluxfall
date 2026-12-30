# Slipstream • work 781–820

[Gameplay and comparison gallery](../Previews/Slipstream.md) · [Path guide](../Paths.md) · [Airframe studies](../Art/Slipstream.md) · [Previous release](Carillon.md)

## First flight

On a campaign street, line up the floating ring above its floor arrows. Jump, release and press jump again to take the cable. Lean left or right to change lanes. Aim over the landing and score a hit in the blue portion of the arc to regain up to 12 mana. You only earn that refund once per flight.

Try Vega with Four count, Clear lane and Cover sprint. Cast Quickdraw and land four shots. Use the power again within the next four seconds to fan shots across the enemies in front of you. Dodge within five seconds for a shield. The original power keeps recovering in the background.

| Work | Changes |
| --- | --- |
| 781–784 | Five optional ring sites, seeded placement, overhead clearances and steerable landing corridors. |
| 785–788 | Aim cone, second-jump catch, timed release, early drop and evasive exit. |
| 789–792 | Controller assistance setting, independent keyboard cone, mana award and lockouts for objectives during flight. |
| 793–796 | Animated windlass, cable, chevrons, new sound cues and per-camera clearance for very close dodges. |
| 797–800 | Wisp, Reaper, Hornet and Wasp. New actuation for fans, claw blades, undercarriage, heads and weapons. |
| 801–804 | Three geometry tiers per enemy. Keep limb identities and critical hit locations through transitions. |
| 805–808 | Three path rows on each of twelve operators. Independent openings, styles and finishes unlock at levels 2, 8 and 18. |
| 809–812 | Shot credit, valid target checks, finish timers and protection for delayed damage after a build change. |
| 813–816 | Saved paths and preset recall, free respec, reset confirmation, controller navigation and read-only training preview. |
| 817–820 | Live aim, blocked cable, steering, drop and dodge tests, motion studies, matched comparison captures and packaging. |

## Verification detail

The native harness simulated 5,184 flights over 519,788 frames. A separate 480-map sweep found 2,400 anchors, 3,824 clear side corridors and 9,600 tested jump profiles. In the fixed-step Unreal run, the flight apex was 431.4 cm. The shared 18-enemy art budget allows four close and seven intermediate rigs with the remainder on the distant tier. Real frame costs depend on visibility and hardware.

The first captured path finish showed the camera inside a helmet during a forward dodge. The new camera code excludes only shells intersecting the local viewpoint. A test at 6.7 cm confirmed exclusion and another at 227.1 cm confirmed immediate restoration. An automated sweep repeats that crossing at five scales, seven frame rates and 24 angles. Shooting, hit registration and movement keep their original targets.

[Blizzard’s hero talent design notes](https://worldofwarcraft.blizzard.com/en-gb/news/24038519) informed the choice to build around existing actions. The ring assist setting follows the principle of independently adjustable traversal help discussed in [Insomniac’s accessibility notes](https://blog.playstation.com/2023/09/28/marvels-spider-man-2-builds-on-accessibility-in-previous-titles-and-introduces-new-features/).


Two older scenarios require a live core on Hornet and Wasp. Their new rigs now rebind the core to the lamp-bearing section at every detail change. The damage model samples the same critical eye through all tiers, independent of the mesh pivot. The armor scenario also caught both triggers opening Paths together. A solo RT press or P opens Paths in Crew. The combined trigger chord stays available to combat.


## Release validation

Both Unreal targets compiled. All 57 automation cases and 52 other isolated editor scenarios passed. The 480-map survey exercised 52 plans, 6,933 rooms and 3,840 caches. Endurance reached sector 17 with 320 kills. The geometry audit covered 549 meshes and 1,379,298 triangles. The gallery contains 39 offscreen gameplay and studio frames. Package verification checked 720 resources, the launcher, the Windows executable, prerequisites and pak integrity. Both original save hashes matched. These tests use simulated input in Unreal Editor. No standalone launch or physical gamepad test.

