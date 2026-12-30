# Fluxfall | Proofroom

[Range and graphics gallery](../Previews/Proofroom.md) · [Player guide](../README.md) · [Previous release](Drift.md)

**Can a pistol beat a rifle if both have to reload?** On the same center target the rifle led our opening second by 160 damage. The Courier pulled ahead by 14 DPS over ten seconds. Both builds hit every direct shot and landed the same lightning cast. Different rolls and aim can reverse that result. Try **X / T** at the title to run your own comparison.

The numbered entries group implementation and test work that shares builds.

| Work | Result |
| --- | --- |
| 461–464 | A turbine hall with moving water wheels, illuminated skids, calibration gauges and steel lanes. [Blender study](../Art/Proofroom.png) |
| 465–468 | Aim at a single bullseye, track a strafing dummy, chain through a cluster or line up a piercing shot. The articulated head and body give separate hit feedback. |
| 469–472 | Loan equipment and a disposable copy of the current campaign. Both isolate the player profile, menu changes, progression and scores. |
| 473–476 | Free movement and casting. A clock that waits for your first shot or successful ability, deterministic spread after reset and held-trigger protection. |
| 477–480 | Two comparison slots retain builds, target spacing and range. Replay a setup, inspect opening damage, ten-second DPS, contact accuracy and spell contribution. |
| 481–484 | Spatial water and machinery beds, two hit cues and clean teardown on exit. |
| 485–488 | A 16,748-triangle Kestrel assembly with an open optic, thumb spur and separate magazine. A 10,500-triangle Courier with a sliding upper. [Receiver notes](../Art/Receiver.md) |
| 489–492 | Slide lock on the last round, close on reload, per-family fallback for missing parts, matching finishes and classic comparisons. |
| 493–496 | Adjusted decorative lighting, new material responses and more space between the eclipse, gate and combat silhouettes. |
| 497–500 | Repeated matched-camera comparisons, hardware counter sampling, controller regression cases, rendering checks and Windows packaging. |

## What the counter measures

A ten-second score includes time spent reloading. The opening burst counts damage in the first second. Each emitted round, burst step or beam tick can earn one direct contact. Multiple shotgun pellets and secondary targets cannot inflate accuracy. Splash and delayed effects add to the damage total if they land before time runs out. The spell subtotal covers the two slotted schools. Other powers contribute to the total. A replay restores the kit and target pattern. You still aim, fire and move.

Dummies simulate unarmored targets at full health. They cannot die, pay rewards or trigger kill effects. Compare a finisher or a survival perk in live sectors. The matching-lane check cannot correct for a change of aim or a closer firing position.

## Lighting and receiver checks

**-ClassicLighting** and **-ClassicReceivers** restore their respective earlier versions independently. The editor capture pass runs each receiver through firing, aim, empty lock, reload and switching. The revised model test explicitly checks that switching to a shotgun leaves the pistol slide hidden.

Ten scene setups used identical camera, bot, objective, light and layout checks across five lighting configurations. The editor ran separate uncapped 1920 × 1080 profiling passes without screenshots. After settling, seven paired passes recorded 160 frames per view and three longer pairs recorded 640. That gives 60,800 sampled frames across both versions. The figures below summarize the medians per view across the three longer runs, then the median across ten views. The change column is the median of paired changes.

| Measure | Classic | Updated | Typical paired change |
| --- | ---: | ---: | ---: |
| Median GPU time | 1.687 ms | 1.676 ms | −0.024 ms |
| 95th percentile GPU time | 2.510 ms | 2.835 ms | +0.047 ms |
| Median game thread | 3.178 ms | 3.146 ms | −0.031 ms |
| Median render thread | 7.626 ms | 7.343 ms | −0.174 ms |
| Median draw calls | 532.5 | 535.5 | +3 |

The biggest increase in the longer GPU tail was at the wall view, about 0.44 ms. The short runs saw intermittent spikes in the boss-core view. The direction reversed during the longer test, so that view needs retesting on other machines. These are stationary offscreen editor samples on a shared development machine. They do not predict combat frame rates on another PC. Hardware counters arrive from recent completed frames, so the test uses long stationary windows.

## Reproducing the checks

Run **Verify.ps1** against the Development Editor and **Capture.ps1 -ProofroomOnly** for 71 frames. Use **Rounds/CompareLight.py** on the five Light capture logs, in order 0, 1, 2, 4, 7. The profile driver accepts **-FluxTrial -RenderOffscreen -FluxLightTrial -FluxLightProfile -FluxLightMask=7 -FluxExtended**. Repeat with mask 0. Save each set of logs as LightBench0-1.log and LightBench7-1.log with increasing run numbers. Run **python Rounds/CompareCounters.py directory Light 7**.

The range studies drew on [EA’s practice presets](https://forums.ea.com/blog/apex-legends-game-info-hub-en/new-updates-coming-with-apex-legends%E2%84%A2-arsenal/9466209) and [Xbox guidance on contrast](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/102). [Epic’s stat reference](https://dev.epicgames.com/documentation/unreal-engine/stat-commands-in-unreal-engine?lang=en-US) informed the choice to report game, render and GPU time separately.

## Release validation

Both Unreal targets built successfully. All 32 automation cases and 25 additional editor scenarios passed. The survey covered 480 sectors, 40 street plans, 7,644 rooms and 2,400 objective sites. The endurance run reached sector 17 with 321 kills, four wardens, level 26 and 71 guns. The asset check passed for 346 meshes with 933,068 triangles. All 71 offscreen captures completed and 41 are in the gallery. Packaging validated the Windows launchers, installer, pak integrity and 438 required resources. Both campaign save hashes were unchanged. The controller runs used synthetic input. The standalone executable was not launched.
