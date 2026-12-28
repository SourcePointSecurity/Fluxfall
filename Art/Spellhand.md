# Casting shuttles

The first operator pulls an orange vented brake open into a low bar. The medic cups a porcelain bud around the crossed seal. The arcanist flicks an oblique fork of crystal tines into place. Each still reads with camera motion reduced. The lamp echoes the active spell, common action or operator. The hand gathers, pitches the device out and recovers without changing the aim point. The paired current joins the lower edge of a projected spell or returns to the index finger on a common call.

## Recreate the art

Run commands from a complete source project containing Source/Flux and Content/Models. The generator uses centimeters and authored positive-scale left and right parts. Its ten ASCII meshes use a single lamp swatch #FF355C. Each of the three sets has a core and two leaves and shares one link. Keep swatches, hinge offsets and names synchronized with Spellhand.cpp.

1. Run `python -B Art/Spellhand.py` to regenerate the game meshes.
2. On an MSVC Build Tools 2022 machine run `Art\SpellhandTiming.cmd`. This compiles the portable motion sampler with ArcShowMotion.h and replaces Art/SpellhandTiming.z. The compressed pose table is supplied for artists without MSVC. The native helper uses QA as scratch.
3. With Python, NumPy and Pillow, run `python -B Art/SpellhandSweep.py` and `python -B Art/SpellhandStudy.py`. The board is a painter projection, useful for silhouette comparison. The row order is common, aimed and quiet. See the trial for game lighting.
4. Run `blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/SpellhandFit.py`. This needs the original source models, including Beacon transformed previews and Argent gloves. It checks normals, closed topology, color, output precision, offsets, moving clearance and weapon contact. 
5. Run `blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/SpellhandStudio.py -- --render`. Blender 5.3 builds three labelled collections, editable leaf assemblies with named vertex groups, a camera per class, 28 retimed animation keys sampled 5 ms apart, and an embedded studio. The saved file is reopened and verified before three CPU renders. Omit --render for build-only or add --reuse to check a saved scene without rebuilding. Edit the procedural source to change exported geometry.

## Runtime

This ornament belongs only to the Expedition profile, including manual operator gestures. It requires the full Argent glove, a free hand, a valid style and successful cast, and a horizontal FOV of 47 to 120 degrees. It takes no ownership of charge, ability costs or camera updates. Roll and hand translation are disabled at motion levels <=0.5. The operator, healing and pulse colors remain distinct. The shoulder button behavior stays with Field.cpp. The display never asks for input. It hides for menu, practice, death, reload, weapon swap, inspection, invalid geometry or a narrow scope. It is absent under -ClassicGloves, -ClassicArgent, -ClassicSpellhand and -NoArcShow. No settings or data migrations.

The existing cast is 400 ms. Single-gun ornaments fit inside elapsed 92–240 ms. The paired weapon window is 104–267 ms, when the offhand pistol has already moved away. Existing ArcShow glyphs have their own elapsed timer. The decorative thread uses the nominal cast-time orbit, so a frame or a small focus-dependent offset from the glyph is possible. No rays, actor collisions or emitters are tied to this pose.
