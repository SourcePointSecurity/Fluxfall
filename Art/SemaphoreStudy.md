# Rehearsal brass semaphore

## What a player sees

Repair carries two linked diamond shackles. Crossfire carries crossing brass arrows and reverses the arrows when the second plate takes over. Seal carries two linked circular rings behind the split guard. Six amber scales around the figure run down clockwise over the same five seconds as the HUD. A successful cue snaps apart, flashes mint and settles during the existing 0.84 second glow. Each scale represents one sixth of the available time.

## Handoff

Apply Semaphore.patch to the LF Saved/Rehearsal/Runtime baseline and copy the seven Content/Models/semaphore_*.tri models. Make.py rebuilds the isolated patch. The existing Rehearsal text prompts, timer, tracer between bodies, counters, feedback sounds, rewards and inputs are unchanged. Use -ClassicSemaphore for an A/B check. Missing geometry, missing lamp materials or detached components return the original bracket cue on that target.

Parts are siblings of the original recoil rig. The dummy actor places them at a local height of 228 cm and faces them toward the range entrance by its own yaw. Each dummy owns all eight components. They are constructed once per arm, and each uses actor-owned materials. Six timer segments reuse one signal material. Hiding or animating the assembly does not rebuild geometry. Nothing adds collision, overlap, navigation or shadows. Only the current plate is shown. None is selected on a deadline, at a desk pause, in free practice or after success expires. The previous plate disappears when a direct Crossfire hit advances the cue. The standard proof range is untouched.

One active marker draws at most eight meshes, 16 sections using M_Galleria. Full geometry is 2,920 triangles for Repair, 3,520 for Crossfire and 3,464 for Seal. Positions are centimeters in +X forward, +Z up. Gold-colored brass is opaque. Exact sRGB FF355C identifies the animated section of each piece via RailArt. The basic material fallback uses more sections.

At 1280×720 and horizontal FOV 94 the measured clearance between marker and rotating head is at least 16.26 pixels when looking from 350 cm at eye height 166 cm along the normal. This is a geometric projection using independent head and chest rotations. It excludes bloom and HUD overlays. Peak dummy head reaches Z192.69. The semaphore reaches Z202.76–253.24 and up to 69.12 cm wide in the motion study.

## Reproduce

Copy Art/Semaphore*.py, SemaphoreProbe.cpp, SemaphoreProbe.cmd, SemaphoreSamples.z, SemaphoreStudy.blend and this document. PNGs are optional. Leave .obj, .exe, uncompressed samples and logs in staging. The included zlib file is sufficient to open and regenerate the authored scene without a compiler. The 60 fps study presents five seconds of countdown and a single success flourish slowed slightly to fill one second. The keyed studies share the exact transforms sampled from SemaphorePose.h. Individual engraved parts retain primitive vertex groups and linked mesh data. Modify SemaphoreForge.py to re-export.

From a source checkout with the existing Proofroom meshes, Python, NumPy, MSVC 2022 Build Tools and Blender 5.3. Set BLENDER to the executable path.

```powershell
python -B Art/SemaphoreForge.py
Art/SemaphoreProbe.cmd
python -B Art/SemaphorePlanes.py
python -B Art/SemaphoreCheck.py
python -B Art/SemaphoreRead.py
& $env:BLENDER -b -t 1 --factory-startup --python-exit-code 1 -P Art/SemaphoreContact.py -- --strict
& $env:BLENDER -b -t 1 --factory-startup --python-exit-code 1 -P Art/SemaphoreStudio.py
& $env:BLENDER -b Art/SemaphoreStudy.blend -t 1 --python-exit-code 1 -P Art/SemaphoreStudio.py -- --verify --photos
```

The native study passed 88,894 clock checks, including expired and inactive states, direct and spell hits, transfers and wins. Readback validates triangle precision, swatches, sizes and coverage against authored geometry. Blender BVH checks found no detached primitive groups or collisions among the eight moving pieces across 90 sampled frames per study. Reopening verified 432 transforms and lamp colors, maximum absolute error 0.0000061.

## Unreal checks for integration

Run Flux.Rehearsal.Semaphore and Flux.Rehearsal.Practice. The existing disposable-profile trial uses -FluxTrial -FluxRehearsal -FluxShots -RenderOffscreen. A second pass with -ClassicSemaphore tests the old cues. The 11 files in Screenshots use the prefix Rehearsal and suffixes Entry, Desk, Seal, SealSnap, Counter, Compare, Crossfire, Arrows, Repair, Chain and Loom. The new close views are SealSnap, Arrows and Chain. The trial spawns a temporary 50° camera at 350 cm. It never moves the player or dummy to take a picture and restores the previous pawn view after each still. The trial checks live display, transfer, success and pause. Staging did not launch Unreal or the game.
