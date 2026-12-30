# Maelstrom | Bathysphere & Bronze Choir

Open Maelstrom.blend in Blender 5.3.1 and play frames 1–240 at 30 fps. The 74 rigid parts carry separate tracks from the same solver used in play. Start on the stride, then see paired Undertow and Trident at 39, peak charge at 82, release at 86, Lash and Crossfire at 112, recoil at 156, Ripples and Chorus at 189, counter breaks around 208 and exposure at 223. The red mask #FF355C marks moving lights in the mesh files. The scene and renderer recolor it for the encounter.

MaelContact.png pairs the original charge and counter studies. MaelRead.png compares the former six-piece construction with the new profiles. MaelDistance.png is an isolated legibility test at 13, 21 and 37.5 m, cropped from 1920 px horizontal at 94° with eye height 166 cm. These two raster checks display all signal regions in amber to assess geometry. Use the Cycles studies or the Unreal trial for animated colors.

## Runtime contract

Wardens.cpp and Encounter.cpp provided the gravity and branching-shot identities, windup and strike timing. Field.cpp and Wildhunt.cpp provided the torso and head targets. The new actor pivot is the floor at B.Pos, +X toward the player, +Y right, +Z up, centimeters. Keep B.Scale external. Riptide handles fitting in confined rooms. The visual rig does not own collision, HP, damage or saves. Yaw follows at up to 370°/s, locked for the final .42 s of windup and while Raise exceeds .25.

- Type 11 Kraken has four IK stances, two five-link articulated suction hoses, two trailing streamers, a mast, hinged fangs and a rotating chest turbine. Target slots 0 and 1 are the −Y and +Y siphons on parts 21 and 27. Slot 2 is the center pilot on part 1. Recessed mantle and forward eye preserve the frontal sightline.
- Type 21 Hydra has two IK legs, three four-link necks with independent jaws, hooked arms and an articulated tail. Slots 0, 1 and 2 map to −Y, center and +Y skulls on parts 12, 18 and 24. Trident uses the order of the live Lit bits, so the cue follows either attack direction.
- MaelVisual::Bind, Pose, Bound, Target and Muzzle use FHostile::Mael and Riptide's Surge state. B.Core and the four B.Limb references remain populated. Target and Muzzle return world coordinates. Do not derive hits from the head meshes. The pose solver uses 12 cubic samples per curve, length-based subdivision, two-bone leg poles and smoothed slot weights. Four independently changing lights include the chest. Windup brightens to amber, interrupted mechanisms darken, exposure lights the central eye and the rage turbine heats up.
- Apply MaelVisual.patch alongside Riptide and MaelAllow.patch over Railhead's RailArt.cpp. Include all 23 mael_*.tri. Galleria takes vertex colors in linear space with 150 cm UV tiling and #FFF0FF fixed lamps. -BasicRailArt uses more sections. -LegacyMael restores the old encounter. Unavailable geometry or missing required signal sections abort binding and leave the original spawn path available.
- The assembled Kraken uses 40 components, 23,168 triangles and 44 sections, or 254 with fallback colors. Hydra uses 34 components, 20,248 triangles and 38 sections, or 201 fallback. Link geometry is instantiated at bind. Only transforms and changed light states update. Keep frustum and occlusion culling, with no hard range cutoff on counter targets. Shadows are limited to torso, load-bearing legs and signal pieces.

## Reproduce from the project root

Use Python with NumPy and Pillow, Visual Studio 2022 Build Tools for the optional native resample, plus Blender. The included MaelSamples.z is sufficient to rebuild the scene. MaelRead also needs Art/HighlineReview.py and the original game meshes.

~~~powershell
python -B Art/Maelstrom.py
.\Art\MaelProbe.cmd
python -B Art/MaelRead.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/MaelstromCheck.py -- --strict
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/MaelVisibility.py -- --strict
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/MaelStudio.py
blender -b Art/Maelstrom.blend -t 1 --python-exit-code 1 -P Art/MaelQA.py
blender -b Art/Maelstrom.blend -t 2 --python-exit-code 1 -P Art/MaelCinema.py -- 078 178 0157 1225
python -B Art/MaelContact.py
~~~

Native stress sampled 50,240 poses per boss. Peak central offsets from the legacy 164 cm reference were 25.155 and 26.083 cm, inside its 28 cm radius. Joint errors stayed under .000023 cm with zero sole penetration. Reopening the Blender scene verified 17,760 transforms within .000025 cm after separating cloned action tracks. Geometry visibility checked 21 poses per creature, three sockets each, five angles up to ±27° and four ranges (550, 975, 1960 and 3220 cm). All 2,520 views showed at least 20 of 49 sampled points. These are self-occlusion checks in isolation. They exclude walls, other enemies, fog and combat effects. All four Cycles studies have a transparent border of at least 32 pixels.

Unreal verification remains a separate integration step. Run Flux.Maelstrom.Sockets and the developer trial -FluxTrial -FluxMaelVisual -RenderOffscreen -FluxShots, then again with -LegacyMael. Compare Rest, Stride, Charge, Cross, Chorus, Fire, Broken, Open and Far for both bosses.
