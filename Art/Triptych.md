# Triptych, Expedition gauntlet marks

The left cuff carries a small mechanism for the currently worn Summit crest. Salt Cathedral uses an ivory scallop and a breathing pearl. Hollow Dynamo carries an indexed copper impeller. Celestial Loom uses a moving four-point compass with a lilac horizon. Their gold counterparts have a raised six-jewel crown, different metalwork and warm light. The lifted dial rotates steadily, ratchets or moves backwards with a casting sweep. Its hand animation is sampled directly from the field clock, reload fraction and spell timer.

## How the marks attach

The new runtime files are TandemGears.h, TandemMark.h/.cpp and TandemMarkTrial.cpp. The hooks are in HandRig.h, HandRig.cpp and Trial.cpp. The existing Carillon loader supplies the normal paint and one lamp material per component. The cyan RGB 84 239 255 swatch is a marker. It takes the zone color or the perfected gold glow. No additional materials or renderer changes are needed.

The display reads JourneyId 1, PeakCrest 1 to 3 and TandemRun::Clears for the matching zero-based zone. Best 12 selects the perfected set. It reads the same save values on restore. The Summit controls, rewards, input and save model are unchanged. Invalid data, missing armament and missing trophy pieces leave the mark hidden. The current combination is retained on the actor in two non-colliding, non-shadowing, lazily registered components. Changing a variant reuses both. The geometry stays static between changes. One displayed set uses 1,444 to 1,844 triangles in 10 or 11 sections. All 12 meshes together take 677,956 bytes on disk.

## Placement and deliberate omissions

The socket on LeftSleeve is (-3.6, -1.76, 7.95) cm with pitch 18 and roll 24 degrees. A substantial recessed ferrule reaches into the wrist. The axis stretch is canceled on the display geometry so the bezel stays circular. The ritual focus sits farther up the forearm. The technique dial and moving rack are unchanged. The base remains seated while the dial lifts over the spindle.

The crest follows the weapon and sleeve visibility and stays out of ADS, weapon swapping, armory preview, technique inspection, withdrawn hand moves and a central aim cone. Pair-style pistol support grips are omitted. Duet 35 shows it only at the plateau of a spell cast. Skipper 29's broad wings reserve its support grip. Courier 1 and Diadem 38 cassette rolls reserve their feed poses. Camera movement can also take the cuff below the viewport, especially at maximum magazine drop or a very wide aspect.

## Reproduction

Use a scratch copy containing complete game Content/Models, Art, Source/Flux and the provided scripts. Run one command at a time. Regeneration writes the named source project and meshes alongside the scripts. Install the Art directory as a unit. TriptychTrace.txt contains the recorded native animation for portable authoring.

- Run `Art\TriptychProbe.cmd` with MSVC 2022 Build Tools to refresh the motion trace. It checks 64,512 progression combinations and 129,600 poses against the actual C++ sampler. Local .exe and .obj files are disposable.
- Run `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/TriptychClock.py -- --author --sheet --reopen --examples` with Blender 5.3.1. Author builds the game meshes and TriptychClock.blend with six editable assemblies, named vertex groups, four seconds of keyframes and a Cycles CPU light rig. Reopen compares all 720 world transforms to the trace. Observed maximum error was 2.24e-7. To inspect the existing project use only --reopen. To render a single wrist example use --examples --one 3.
- Run `python -B Art/TriptychRead.py` to compare every exported triangle to source, including winding and exact swatch. Run `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/TriptychFit.py` for contact and projection checks.

Generate TriptychStudy.png to see the standard and perfected sets. The optional TriptychWrist0 to 2 renders show the three gestures. The last three show a magazine exchange. These are Blender camera studies at 94 degrees with representative Kestrel and Argent geometry and studio lighting. They approximate game materials and omit the HUD, effects, weapon mods and actual renderer.

## Validation boundary

The offline contact study checked seven sleeve profiles at five stretches, eight ritual focus shells, 24 rotor angles per design and sampled the 53 receiver families. In 8,435 modeled rest, feed and cast poses, 7,371 passed the display rules. Final clearance checks reported no flags. At 1280 by 720 the full-reach centers project near (302,530), (212,599), (297,524). Geometry probes use the staged preview shapes, moving feed proxies, sleeve BVHs and local glove envelopes. They approximate the pose logic. They cannot certify every subframe, alternate receiver, optic, accessory, live recoil or controller transition. A conservative cassette warning led to excluding Diadem feed poses.

The source-only nonshipping trial uses `-FluxTrial -FluxTandemMark -RenderOffscreen -FluxShots`. Expect nine screenshot requests in Saved/Screenshots named TandemMark0Cast through TandemMark5Cast and TandemMark3Feed through TandemMark5Feed. The script checks the journey and clear gates, all six variants, component reuse, pose repeatability, no collision, aim suppression and hidden equipment. It uses the isolated test profile and holds the existing Kestrel reload at the exchange pose. The expected terminal line contains `TandemMark complete PASS`.
