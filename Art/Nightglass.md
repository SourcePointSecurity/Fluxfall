# Nightglass skies

The solar carrier Halcyon banks around a gravity ring. Bellows runs a slag carrier between twin furnace stacks. The Cirrus balloon lab sweeps a survey dish. Garland's hanging garden revolves an arcade of petals. Each packet boat moves independently between the player and landmark, with cool terraces farther out. The buildings frame the reticle and solar disk. Expect rooftops to hide portions at street level.

| Climate study | Triangles | Mesh sections | Minimum sampled packet depth gap (m) |
|---|---:|---:|---:|
| Halcyon | 8,332 | 21 | 12.40 |
| Bellows | 9,208 | 21 | 30.39 |
| Cirrus | 7,488 | 21 | 6.45 |
| Garland | 11,588 | 21 | 12.03 |

The placement leaves atmospheric attenuation to the existing lighting pass. See [Epic's exponential height fog guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/exponential-height-fog-in-unreal-engine). Four [procedural meshes](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ProceduralMeshComponent/UProceduralMeshComponent) are loaded once per scene with three moving transforms. No additional lights, shadow casters, collisions, navigation or random draws. Coordinates in Blender are meters, exported coordinates in centimeters.

## Reproduce

From Art, Blender 5.3.1 in background with --factory-startup -t 1 --python-exit-code 1 -P NightglassStudio.py regenerates Nightglass.blend and the 16 Content/Models/night_*.tri files. Use -- --verify for a reopen test or -- --render for the four isolated Cycles studies. Four scenes include working study and game-angle cameras with sampled keys from the C++ code. NightglassCheck.py in Blender independently sweeps 121 mechanism poses and tests for unexpected intersections. The only contacts were at the bearings, support race and trolley track. Reopen found 36,616 triangles across 16 meshes and 1,452 animated poses.

Run python -B with NightglassQA.py, NightglassStress.py, NightglassStudy.py or NightglassLanes.py. Install numpy and Pillow for these standalone tools. The two .z files are compressed motion and map samples. Re-recording is developer-only. Use NightglassProbe.cmd with the staged runtime header and Visual Studio, then NightglassPose.py. NightglassSurvey.py depends on the archived Carillon source and Relayfall adapter. NightglassPatch.py concerns the original staging snapshot only.

The independent C++ test covered 190,608 poses. Detailed checks used 5,112 sample frames. A lateral camera baseline of 20 m gave at least 0.31 degrees of differential displacement. The nearest conservative landmark or escort bound was over 163 m from the arena origin. Of 240 level, 94-degree FOV spawn projections, 220 exposed over 20% of the hero silhouette. None overlapped the projected solar disk or center safety rectangle. The eight selected views retained at least 64% of the hero across 56 timed projections. These are approximations using layout envelopes, the approved mask 7 skyline, HUD cards and opaque mesh silhouettes. Color, fog, shadows, frame cost and actual visibility still need engine review.

## Integration

Apply Panorama.patch to the Carillon snapshot and copy Source/Flux/NightglassMotion.h, NightglassPanorama.h and .cpp, NightglassTrial.cpp plus all 16 night_*.tri files. Ensure the current ProofLight mask 7 is present. The default path skips the deck and obeys -ClassicHorizon. Missing meshes fall back to the original skyline. Use the developer game flags -FluxTrial -FluxPanorama -RenderOffscreen -FluxShots, then repeat with -ClassicHorizon. Check eight views per run under Saved/Screenshots, prefixed Nightglass or Classic, with each study name and its Alt. Compare logged layout and RNG for identical waves. No engine run is included in the offline results.

