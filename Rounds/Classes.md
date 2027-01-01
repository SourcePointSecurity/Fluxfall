# Classes checks

[Player guide](../Classes.md) · [Gear matches](../ClassGear.md) · [Planner](../Previews/Classes.html) · [Screens](../Previews/Classes.md)

## Content

All 60 operators can train all 120 classes. The [original roster](Classes121.md) retains IDs 0–22. Corsair starts the next 73 entries. [High Seas](../HighSeas.md) adds IDs 96–119. These 97 entries each have a two-action signature. Each [skill tree](../Source/Flux/VocationRules.h) has three branches. The first six rows cost normal points. The remaining [five follow-ups](../Source/Flux/VocationEchoes.inl) per branch use mastery. Removing a bridge or the last apex removes dependent mastery ranks. The web planner displays the 360 branch casts, 720 alternate forms, 2,160 focus effects and 1,800 mastery follow-ups exported by the native probes. The 72 High Seas paths add two manual moves each, independent of mastery.

## Rebuild the offline planner

Use a Visual Studio 2022 developer prompt with C++20 support and Python 3.10 or newer. From the project root, run the following commands.

```cmd
Rounds\ClassPlanner.cmd --check
python -B Art\ClassesCinema.py --check
python -B Rounds\HighSeasCheck.py
python -B Art\classes_test.py --media
python -B Art\ClassesCinemaTest.py
python -B Rounds\ClassFilms.py --check
python -B Rounds\PreviewParity.py
```

The first command builds and runs the [talent](ClassTalentProbe.cpp) and [art](ClassArtProbe.cpp) probes, compiles the [native frame sampler](ClassScreenProbe.cpp) and checks both generated documents. Omit `--check` to regenerate Classes.html and ClassGear.md. The planner reads the actual role colors, trigger order, gifts, path timing, mastery routes, gear families and rank bonuses. No command opens a player profile.

The browser checks require Python Playwright and a local Chromium browser. Set `BROWSER_BIN` to choose an executable or use Chrome, Edge or Playwright Chromium. Add `--views DIR` to record screenshots. Use `--page "path\to\Handbook\Classes.html"` to test an extracted Windows guide. The [browser suite](../Art/classes_test.py) checks 5,160 links and simulates a standard controller. The [rehearsal suite](../Art/ClassesCinemaTest.py) also compares native and browser image output, tests all 3,960 skill searches and checks 172,800 class, branch, rank and equipment combinations. It supports `--controls-only` or `--pixels-only`.

## Two playback sources

The original 23 classes use 989 recorded clips. [StageReels.py](StageReels.py) checks frame tables, timestamps and image data. [ClassFilms.py](ClassFilms.py) produces MP4s and a local cue index. Keep the ClassesMedia directory beside the planner. [PreviewParity.py](PreviewParity.py) requires OpenCV and NumPy. It decodes every movie and compares three frames per take to the game library.

The remaining 4,171 class actions use the [native renderer](../Source/Flux/VocationCinema.cpp), compiled with [the browser binding](../Art/ClassesCinema.cpp). The planner embeds this WebAssembly module. A browser with WebAssembly SIMD can run it locally. Only sine and cosine are imported. An 8 MiB fixed memory holds the scene and its frame buffers. Each action spans 84 frames at 18 fps, with the gold marker on zero-based frame 45. The player uses 640 × 360 or 1280 × 720 according to display size and performance. Reduced motion starts paused.

The checked module in `Art/ClassesCinema.z` includes digests of the WebAssembly and its project source dependencies. If the renderer or those dependencies change, regenerate it with Zig 0.14.1. Pass the executable next to its bundled lib directory, then rebuild both documents and repeat the checks.

```cmd
python -B Art\ClassesCinema.py --zig "path\to\zig.exe"
Rounds\ClassPlanner.cmd
```

The [game input trial](../Source/Flux/VocationTrial.cpp) covers controller chords, single-frame steps, seeking and reconnects. The [library trial](../Source/Flux/ReelTrial.cpp) verifies the player, while Classes96 checks the extended catalog, training flow, signature deployment and blocked impacts in Unreal. The historical **Classes96** argument now walks all five sheets. A successful developer replay covers 97 two-action signatures, 873 suggested plans, 4,171 rendered actions and 72 High Seas chains. Each chain must reject a fourth press.

Run `python -B Rounds\HighSeasCheck.py --log path\to\Classes96Check.log --automation path\to\AutomationCheck.log` to check the optional engine logs. The read-only checker uses NumPy, Pillow and Shapely. It validates the authored labels, paired inputs, both preview paths, 96 meshes, two symbol sheets, 24 animated signs, sounds and source digest.
