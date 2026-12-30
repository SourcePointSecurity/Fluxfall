# Aperture

[Player guide](../Aperture.md) · [Regional comparisons](../Previews/Aperture.md) · [Route Atlas controls](RouteAtlas.md)

The Atlas opens a destination’s existing panel and waits for a fresh confirmation. Its recommendation does not commit a gun, consume a rank, sign a keep or clear a chamber. The Atlas test uses a synthetic profile and checks locked, available and completed destinations.

Each new mechanical set is attached to the current room. The moving parts have no collision. Only one major solid in a set contributes new shadows. The lower weather setting limits the particle budget to 21 cards. The standard one allows 54. All 21 extra meshes are authored in Art/VaultLandmarks.blend.

## Verify and compare

Run Verify.ps1 with AutomationCheck, ApertureCheck, SanctumCheck, SanctumRefCheck, OptionsCheck, Optical11Check and Optical33Check. The two scenery runs visit all nine rooms, climb three ramps with simulated controls and compare against the same paths with the new layer disabled. Capture.ps1 -ApertureOnly records 100 frames.

Rounds/ApertureReview.ps1 -Paced records ten matching camera paths under five lighting and edge combinations, then repeats them without screenshots for timing. It uses the development editor offscreen and a disposable trial. The report separates image statistics, CPU wall time, GPU measurements and unavailable counters. Compare runs at the same resolution, under comparable system load. These measurements describe the local run and do not predict a standalone frame rate.


## Matched 1080p comparison

Unreal 5.9 used the NVIDIA GeForce RTX 5090 Laptop GPU and Direct3D 12 on December 26, 2026 UTC. The test controlled the camera, actors, layout and materials across ten scenes and used separate passes for images and timing. Each of 50 windows contained 160 frame samples. The two median columns summarize the ten scene medians. The last column summarizes the individual scene 95th percentiles.

| Lighting and edges | GPU median, ms | Wall median, ms | GPU p95 median, ms |
|---|---:|---:|---:|
| Default and TAA | 1.355 | 2.896 | 1.380 |
| Fast and FXAA | 1.107 | 2.704 | 1.131 |
| Detail and TAA | 1.408 | 2.718 | 1.429 |
| Shafts and TAA | 1.529 | 2.764 | 1.556 |
| Shafts and TSR | 2.147 | 2.883 | 2.188 |

Shafts and TAA gave a useful contrast change on the skyline and distant geometry, especially in Overlook and Night. The center of Wall changed little. No matched frame crossed the contrast, highlight, shadow or mean luminance review thresholds. The counter values refer to the offscreen scene test. A full horde, other hardware and the packaged renderer can all give different results.
