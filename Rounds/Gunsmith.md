# Gunsmith release notes

The [player guide](../Gunsmith.md) explains how to try a build, find or craft parts and compare the results in the range. The [offline planner](../Previews/Gunsmith.html) has two independent builds, a rotatable mesh, 14 worked examples, a crafting estimate and FF1 / FF2 design exchange.

## What changed

- [Gunsmith expansion](GunsmithExpansion.md) covers the 512 weapons, 120 fittings in 15 sockets, three free cosmetic sockets, six grades and the extra points at MK 12 and MK 18. It records the power forecast, legacy data paths and art pipeline.
- [Receiver motion](ReceiverMotion.md) explains the 61 weapon profiles, 13 action families, sight alignment, support hand contact and the distinction between immediate and retained ejection.
- The display uses the actual in-game housing and finish. A parts draft and an applied finish have separate lifetimes. Switching to Skins preserves the draft. Trying locked paint stays local to the display.
- In Inspect, small corner marks follow a selected trigger, sling, spring, sensor or throw lever. Turning the assembly over offers **Reveal** in the reset button. The perk line names any other part sharing a one-time effect. Both parts still contribute their ordinary stats.

## Verification

| Test | Result |
| --- | --- |
| Portable progression and fitting probe | 4,052,286 checks, including mixed legacy and extended codes and 128 drop targets |
| Portable receiver and wrist probe | 1,356,762 pose samples, 26,026 feed samples, 62,464 launch inputs |
| Seat audit | 305 mounting points with 2,440 choices, 17 motion samples per choice |
| Inspection projection | 19,520 front poses and their reverse views at two aspect ratios, two zoom levels and both travel endpoints |
| Offline planner in a network-disabled browser | 4,608 configurations and 442,368 stat evaluations, 64 rendered assemblies, 14 viewport widths |
| Bench24 offscreen replay | 55 checks, 24 views. The opening loan comparison now agrees with the installed build |
| Shoulder24 offscreen replay | 6,962 checks, 61 live receiver families, six sights, seven reloads, 282 wrist contacts, three wheel extractions, 21 views |

The replays use isolated practice loans and simulated controller events. Physical controller reconnect testing is separate. The automated inspection test is named `Flux.Gunsmith.PartVisibility`. The [expansion notes](GunsmithExpansion.md) and [motion notes](ReceiverMotion.md) list the companion checks.
