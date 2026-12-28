# Lens · specialization gauntlets

Each set contains 17 unique meshes. Prefix the existing 13 Highline names with lens_g_, lens_m_ or lens_a_ for Gunner, Medic or Arcanist. For example, lens_g_hand_trigger and lens_a_sleeve_left. Bind all parts of a complete set together, preserving old Highline meshes for fallback. The additional four names per set are meter, hand_cast_index, hand_cup_index and hand_point_index. No index mesh is required for hand_ready. All transforms use Unreal coordinates in cm. The legacy grip table, right wrist, trigger (7,−.55,3.2), mirrored Duet, sleeve guides and charm position remain unchanged.

* Attach each index to its corresponding cast hand at (7,.55,3.2), scale one. Hide the component with its parent. Local yaw 12p°, pitch 2p°, roll zero. Curl p from zero toward one during the rise and relax to zero on release. The smaller second pulse peaks near .42. Keep the neutral hand_ready during the transition. The original right-hand trigger stays separate.
* Attach meter to LeftSleeve at (−16,0,6.82), local yaw −60° + 120° × charge, inherited scale. A neutral zero rotation indicates 50%. Clamp charge to [0,1]. Hide with its parent. The forearm dial is most legible in hip fire with longer receivers. Compact and aimed framing can crop it. A separate four-bar signal on the forward wrist lock carries the same flash even if the dial is cropped.
* Broadcast existing Highline Trim to RGB (48,178,155) and Signal to RGB (90,226,255). The wrist stripe, needle and spell conductor use Signal. The three material palettes retain steel and orange, ceramic and marine blue, or chased gold and violet accents. Focus 1–4 still mount identically to LeftSleeve. None contacts the needle during the tested 120° travel.
* Normal poses use six components. Gunner has 20,404 triangles and 36 sections, Medic 20,404 and 39, Arcanist 17,680 and 38. Point adds one component and peaks at 21,148 triangles and 46 sections across the three sets. The right and left meshes share trim swatches but remain independent moving pieces.

Lens.blend includes a portrait set, three playable motion references at 30 fps with hip, trigger, aim, Ironwork magazine exchange and cast, plus a hidden collection of interchangeable poses. LensHero.png is a Cycles render. LensMotion.png uses horizontal FOV 94° and 76° in an offline projected study. The motion scenes illustrate timing, while the game controls live hand interpolation, pose selection and weapon motion.

## Rebuild

Use a scratch copy of the Fluxfall source tree with Ironwork helpers and Highline tests under Art. Include Ironwork, Duet, Focus and operator assets. Staged paths under Saved/Ironwork and Saved/Nightglass are also supported. Blender 5.3.1 and Python with NumPy and Pillow were used.

```powershell
python -B Art/Lens.py
python -B Art/LensQA.py
python -B Art/LensFit.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/LensCheck.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/LensStudio.py -- --render
```

The 51 mesh files passed winding, volume, swatch, duplicate face, connected assembly and cross-paint coplanar tests. The reopened scene matched all 51 meshes and 2,910 active transforms. All three sets seated on the Ironwork weapons and mirrored Duet. Small overlaps at soft pads and finger contact points remain intentional. Index roots stayed engaged on the three spell gestures. All four focus cases seated and cleared the meter through 31 angles per set. Twelve operator pins cleared the firing hands and triggers. Projected triangles at 101 reload samples per family per set passed the central 4 cm disk at 50 cm. The nearest sampled glove vertices were 4.97 cm for Reed, 5.63 for Ox and 5.69 for Kite. Spell hand endpoint vertices cleared 6.31 cm at 50 cm or more throughout each index curl. These are offline tests with no camera shake.
