# Fathom • work 581–620

[Unreal captures](../Previews/Fathom.md) · [How to save a build](../README.md) · [Blender motion study](../Art/Fathom.md) · [Previous release](Sightline.md)

The same character can carry a boss build and a crowd build. Save the first one in Crew, then change specialization, operator, weapons or spells and record the second. The compare screen shows how your current equipment would perform with each combination. A second confirmation protects a slot when it already contains a build.

| Work | Changes |
| --- | --- |
| 581–584 | Four persistent build slots with twelve short labels, renaming and a migration for previous profiles. |
| 585–588 | Side-by-side character, weapon, spell, relic, focus, HP and sustained fire estimates. Individual differences show the actual destination's skill allocations. |
| 589–592 | Validate before applying, block unresolved attacks, preserve ammunition and cooldowns and separate campaign and practice presets. |
| 593–596 | Four distinct instruments for the spell schools, each with two hand and two impact pieces. |
| 597–600 | Grip poses, animated casting, live contacts, registration in an effects pool and eight controlled renders. |
| 601–604 | Local precipitation, storm-driven eddies, rising cinders and paired spores. Four original climate cues. |
| 605–608 | Catchment map for walls, overhangs, station roofs, doorway drips, ground rings and splash flecks. |
| 609–612 | Fixed particle budgets, contrast correction, aim aperture, scoped damping and quality options. |
| 613–616 | Side-by-side testing at nine cameras with no weather, light and rich weather and the old cube system. |
| 617–620 | Three paired timing runs at 1080p, rendered controller trials, regression and release checks. |

## Readability

The first rich rain pass lost its ground rings against Jade Night at 720p. We adjusted the reflected light of each weather layer, keeping particle footprint and center protection intact. In the street capture, the mean absolute channel difference relative to weather off rose from 0.138 to 0.268 on an eight-bit scale. In the 58-pixel square at the aim point the final difference was 0.004. The matched interior had zero live particles and rejected 386 candidates due to cover. Dynamic effects elsewhere can also introduce small differences between frames.

Each climate uses three instanced layers and a shared, depth-tested shader. The light and rich presets allow up to 252 and 540 active cards. Screen center and close-up surfaces are protected before submitting instances. The preset does not influence the district seed or combat. The layout hash, camera and non-weather counts match in all 36 views. See [Epic’s instanced mesh guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/instanced-static-mesh-component-in-unreal-engine) and [effect budget guidance](https://dev.epicgames.com/documentation/en-us/unreal-engine/performance-budgeting-using-effect-types-in-niagara-for-unreal-engine).

The spell presentation pool holds at most 16 reusable components and shows at most ten at once. The 16 meshes passed the geometry audit. Reopened Blender source matched 160 keyed transforms. Separate hand tests measure 112 pixels of minimum center clearance in the 1920-pixel projection.

## Weather rendering cost

Three pairs of offscreen editor sessions at 1920 × 1080 tested rich weather against off. Session order alternated. Each run sampled 160 frames after warm-up at each of nine cameras. All five counters reported throughout the 8,640 sampled frames. Take the median of three runs at each camera and setting, subtract off from rich, then take the median across cameras. Raw per-view results are in [the timing table](FathomTiming.md).

| Extra time or calls per frame | Median | 95th percentile |
| --- | ---: | ---: |
| Game thread | +0.402 ms | +0.567 ms |
| Render thread | −0.072 ms | +0.047 ms |
| GPU | +0.083 ms | +0.132 ms |
| Draw calls | +3 | +3 |

Weather sampling and submission alone averaged a median 0.125 ms per frame. Total thread counters include other work, scheduling and background activity. A small negative difference is consistent with run-to-run variation. These are local editor samples. A different GPU, standalone rendering or combat load can change the result.


## Release validation

UE 5.9 Editor and x64 Shipping compiled. All 40 Unreal automation cases and 38 additional scenarios passed. The 480-map survey covered 44 plans, 7,312 rooms and 2,400 sites. Endurance reached sector 17 with 321 kills, four wardens and 71 guns. The visual checks used 49 controlled Unreal captures. Mesh validation covered 417 files and 1,064,546 triangles. Windows launcher, executable, prerequisites, archive integrity and 518 required resources passed inspection. The standalone remained closed. Controller events were simulated and both original campaign saves kept their hashes.

