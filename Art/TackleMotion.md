# Fluxfall 1.2.1 melee presentation

The first-person rig has 24 weapon silhouettes, each available in four finishes. The inventory ID divided by four selects the silhouette. Its remainder picks the palette and two matched pieces of wrist hardware. The four designs use chevrons, piston caps, striped laminate and square-cut bezels. The dorsal bearing sits on the back of the glove. A separate ball at the wrist keeps the cuff seated when the hand turns.

## Authoring

Use Blender 5.3, Python with NumPy, Pillow and SciPy, and the project root as the working directory.

```powershell
python -B Art/TackleForge.py --export --check
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/TackleForge.py -- --studio --portraits
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/TackleFit.py
python -B Art/TackleCheck.py
```

The generator saves 24 scenes in `Art/Tackle.blend`. The first scene contains hidden glove and cuff pairs for fitting. Their finishes match the four material sets. The portrait stage uses one transparent 720 × 360 render per inventory item. Scene turntables are intended for examining the artwork. In combat, the renderer solves the motion from the strike sockets and eight timing profiles in `Source/Flux/BladeView.cpp`.

Save the 24 `Content/Models/tackle00.tri` through `tackle23.tri` models, `tackle_fist.tri`, `tackle_cuff.tri`, their six numbered variants ending in `_1`, `_2` and `_3`, and all 96 `Content/Portraits/Tackle00.png` through `Tackle95.png` files. Preserve `Art/AuroraForge.py` with the four Tackle Python sources when making a source archive. Use `--span 0 0 --export --check` to update only the hand parts. Running the full studio command refreshes the editable project and all cards.

## Timing and accessibility

The Edge combat clock owns damage, controller buffering and combo decisions. The view samples a socket on the actual cutting edge, hammer face or tip at 42% of a light attack and 58% of a heavy one. A successful hit briefly slows only the visible follow-through. A miss continues through the target plane. Holding or buffering a chain keeps the receiver lowered. A new swing after recovery lowers the receiver again. The previous frame’s receiver offset is removed before the next gameplay update.

The motion setting scales the sweep, bracing, return and trail. At zero, extra recoil, the receiver transition and streaks are disabled while the core strike remains legible. The flash setting controls light pulses and trail intensity. The rig does not alter camera motion, FOV or aim.

## Verification

- `TackleFit.py` checks surface contacts between individual solids in the Blender source and physical overlap between each weapon and its four grips.
- `TackleCheck.py` reserializes each model, checks all portraits, then samples 349,056 poses across motion settings, both hit states, swings and combo positions. It uses the same socket and timing tables as the game. Keep the NumPy transform in `TackleMotion.py` aligned with the runtime solver after equation changes.
- Unreal automation `Flux.Arsenal.TacklePose` checks the compiled solver, contact socket, elbow and wrist alignment, and asset names.
- Development replays `-FluxEdgeTrial` and `-FluxWorkshopTrial` exercise controller input, hold and release, the transition between melee and a fitted gun, and restoration after combat. Use the established disposable trial harness.

