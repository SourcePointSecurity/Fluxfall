# Fathom · four casting instruments

Fathom.png shows close, 94-degree hand studies (cropped) and response geometry in order. These are offline CPU studies with approximated light, a held gesture, static sleeve and no world VFX. Inspect the original geometry in Fathom.blend at frame 17. Each collection groups two hand pieces near its glove and a second pair 260 cm lower. Look from negative X. The editable file uses game axes, hence Y appears reversed from the left-handed Unreal view. The source material property srgb carries the export ID. At 120 fps the glove beat ends by frame 49. World samples are every other frame. Spiral arms, teeth, vanes and claws are labeled vertex groups. The snare reuses the Pyre wake.

## Runtime

The integrated project reads the models in Content/Models through the ArcShow component. Only successful casts, actual contacts, active storm, snare and summon hooks feed the pooled layer. The Field tick suspends effects behind screens. Destruction, reset, blocking casts, regeneration and controller feedback stay with the original game code. Use -NoArcShow to compare the original visuals. The procedural component pool creates at most 16 pieces with at most 10 visible and one world channel per school. The nearest, newest impact of a burst is represented by the last contact reported on that channel. Hand meshes remain at least 108 px left of center at 1920 px in the sampled range. Close or excessively distant world effects are suppressed. Existing damage telegraphs continue independently.

Use a disposable offscreen trial with -game -RenderOffscreen -FluxTrial -FluxArcShow -FluxShots -UseFixedTimeStep -FPS=60 on the development build. Check the log for FluxArcShow complete PASS and eight Fathom{Volt,Pyre,Rime,Pack}{Palm,World}.png captures. See [Unreal frames](../Previews/Fathom.md) for the integrated effects.

## Repeat checks

Run FathomProbe.cmd in Art to update FathomSamples.z via the exact C++ solver. Use python -B Fathom.py to refresh 16 triangle exports. Run python -B FathomQA.py for paired edges, winding, duplicate faces, swatches and angular limits. Use python -B FathomStudy.py to update the comparison with NumPy and Pillow. Use Blender 5.3 in background with -t 1 -P FathomStudio.py and reopen Fathom.blend with -t 1 -P FathomStudio.py -- --check for the 160 transform and topology checks. The source needs access to the Highline meshes under Content/Models.

The design uses the pooling and instance budget principles described in [Epic's effects guidance](https://dev.epicgames.com/documentation/unreal-engine/scalability-and-best-practices-for-niagara?lang=en-US) and [effect budgets](https://dev.epicgames.com/documentation/en-us/unreal-engine/performance-budgeting-using-effect-types-in-niagara-for-unreal-engine) for procedural meshes. See also [Blender F-curves](https://docs.blender.org/manual/en/4.0/editors/graph_editor/fcurves/properties.html) for refining the motion study.
