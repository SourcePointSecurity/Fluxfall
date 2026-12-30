# Outrider optical sights

## Gunsmith lenses in 1.2.1

Eight optional housings fit the standard saddle on all 62 receiver variants. Powered Prism rails keep their physical body and lamp with the selected magnification and reticle. Sight, reticle and tint save independently on each owned gun. Choosing Factory on one entry restores that property. The controls are **L3 / T** while aiming or mouse wheel after the sight has risen.

| Housing | Low | High | Default mark | Meter |
| --- | --- | --- | --- | --- |
| Open iron | 1.05× | 1.45× | Post | |
| Reflex | 1.25× | 1.85× | Arc | |
| Dot | 1.4× | 2.3× | Pin | |
| Scout | 1.8× | 3.4× | Chevron | |
| Rangefinder | 2.1× | 4.5× | Ladder | Yes |
| Night prism | 1.6× | 3.2× | Diamond | |
| Marksman | 2.6× | 5.5× | Cross | Yes |
| Sniper | 3.5× | 8× | Mil grid | Yes |

The mil grid measures its spacing from the live camera projection. The range readout traces to the first solid object along the shot line out to 120 meters. A closed panel or wall cuts the reading short. The distance display skips cloaked enemies. The Night prism cools the periphery and leaves the center clear.

LensMill.py owns the profiles, LensGallery.py the Blender 5.3 turntables and LensQA.py the clearance checks. Open LensGallery.blend at frame 1 to inspect the aperture, 46 and 136 for oblique views. The gallery uses a separate saddle, named materials, lit index bars and keyed rotations. Rebuild and check with these commands from the project root.

```
python -B Art/LensMill.py
python -B Art/LensQA.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/LensGallery.py
```

Each of the eight optional sights carries an illuminated power indicator. Open iron, Reflex and Scout have a sliding gauge. The five other housings use a 20° rotary scale. Changing power moves the needle and shifts the meter toward the edge of the view. The reduced motion setting switches the gauge directly between positions. Powered Prism rails retain their existing indicators.

The 992 fit checks cover eight bodies, 62 receiver fits and two slide positions. They compare shipped triangles to the authored panels and check the reserved circular opening, nearest point, saddle plane and finite nonzero face area. The closest point is 17.07 cm away. A further 8,928 checks test nine positions on each moving gauge. The Unreal automation test `Flux.Journey.Glass` checks camera gain, power at eight refresh rates, all 729 combinations including factory choices, reticle strokes and the range label. The `-FluxGlass` trial covers actual meshes, controller and keyboard zoom, moving gauges, range occlusion and a fired shot.

`LensMill.py` writes the triangle split and motion in `Source/Flux/LensParts.inl`. Rebuild Unreal after changing the meshes or the table. Frame 91 of the Blender gallery shows high power. Add `-- --proof` to the Blender command for a front view of each low and high stop.

## Factory geometry

The player sees the level through open geometry. Quay has a squared close-range window. Beacon has a stepped steel ring. Zenith uses an extended indigo tube with a gold index scale. The reticle, focal length, power control and input gain live in the separate OpticZoom and HUD implementation. No camera feeds or glass planes are used.

## Integration

Use the four OpticMount, OpticFits and OpticCuts files in Source/Flux, the four optic_ meshes in Content/Models and the existing /Game/Finish/M_Galleria.M_Galleria material. The material uses sRGB-to-linear vertex color with emissive strength in the alpha channel. The metal adapter and replacement bolt-on optic are one section per hand. The existing powered Prism rail replaces the standard housing and retains its lamp, foil, attachment and inspection logic.

Include OpticMount.h in Field.h. Give AField a non-reflected FOpticMount Sights. Call Sights.Equip(*this,Model) once after Hardware.Equip(*this) in RefreshSkin, while the original full sections are newly loaded. Call Sights.Pose(*this,Aim) immediately after Hardware.Move and before Hands.Move at the end of the weapon update. Query Ready before using Center and Rim. These are world points in the same space as the parent weapon. Project their separation using the eye transform and the active FOV. The correction operates on visual Y and Z only after shot sampling. Camera, stock roll, recoil, muzzle sockets, ray origin and gun data are unchanged. A fresh receiver transform is written by Field the next frame. Use -ClassicSights to bypass the system.

The original meshes stay unchanged on disk, in the Shape cache and on the turntable. On 38 receivers a small index list retires complete superseded islands on the equipped frame or slide. Both hands pass a preflight before mutation. The check expects the Shape loader's material order, vertex counts, position bits rounded to float32 and original sequential indices. It rejects a changed layout and leaves the base view and original Prism attachments available. Full color groups are hidden. Partial groups lose only the retired indices. Every receiver refresh reloads its intact sections before another fit. A missing replacement or invalid casting falls back to the original display. Source count edits require updating the expected casting lengths in OpticMount.cpp.

## Rebuild

Use Python with NumPy and Blender 5.3. Work from the project root with all original game .tri files, PrismSeats.inl and the supplied OpticFits.inl socket order in place. Keep the generated tables with the source. Run OculusGlass only when replacing the authored geometry. OculusTrim and OculusFit without --emit check rather than replace the tables.

```
python -B Art/OculusGlass.py
python -B Art/OculusTrim.py --emit
python -B Art/OculusFit.py --emit
python -B Art/OculusQA.py
python -B Art/OculusMotion.py
python -B Art/OculusStudy.py --extended
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/OculusStudio.py
```

OculusGlass owns the master profiles and exports in centimeters, with +X forward, +Y right and +Z up. OculusStudio makes polygonal source meshes from those profiles, reopens the .blend and checks every panel. The camera tracks at frames 1, 73 and 145 illustrate three distinct carry, aim and magnifier moves. Each includes a static receiver reference for seating. The studio omits the arms and guns' traveling parts. Revise the script to preserve edits when regenerating.

The three PNG studies are one-worker software projections. OculusStudy shows Courier, Kestrel, sniper and Bobbin. OculusPrism shows Duet and the four equipped Prism options. Columns go from carry to ordinary aim to boosted aim. The inspection target is behind the mesh and is not the HUD. Signal masks use authored false color in this diagnostic. OculusClose shows the three bare bores at high magnification.

## Original factory geometry verification

The 52 receiver entries cover 47 active families plus the five classic frame options. Indices 39–43 refer to the original five variants. Indices 44–51 refer to families 39–46. Across 260 fits and 2,600 aspect and zoom checks the projected clear diameters occupy 6.15–87.68% of viewport height. The outer Zenith housing can extend offscreen at maximum magnification. The narrowest reserved opening exceeds the projected radius by 1.1% at rest, and 0.34% for sampled slide travel. Center height corrections span −2.60 to +5.95 cm. Sampled near depth is at least 16.08 cm before the renderer's depth scale. The retained-island audit uses connected vertices and 0.09 cm contact-box tolerances. These diagnostics are geometric checks. They do not simulate every possible kick, cast, obstruction, input or material. Verify the in-engine optics trial, baseline Prism tests, equipped skins and ClassicSights comparison separately.

Quay, Beacon and Zenith cost 1,778, 4,546 and 6,732 triangles before the 728-triangle shoe. Duet mirrors the close sight only. The current tests found 44,191 retired triangles summed across the 38 independent cut plans, with no newly unsupported ornament candidates.

