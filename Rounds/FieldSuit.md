# Fitting room rig and asset checks

![Eight fitted armor families shown on different operators in Blender](../Previews/FieldSuitLineup.png)

The armor shop uses the current operator and the selected wardrobe draft. The figure owns its own presenter, lights and pose. It never writes a save, spawns a combat actor or borrows the flight deck's weapon display. Leaving the room destroys the presenter and all three lights.

## Artist workflow

Open `Art/FieldSuit.blend` in Blender 5.3. Play frames 1 through 240 to see the eight-second breathing and weight-shift loop. Frame 241 repeats frame 1 for checking the seam. The shipyard stage uses centimeters, local +X forward, +Y right and +Z up. The studio uses the project’s `T_Galleria.tga` via a relative link. Keep that image alongside the blend file.

The first collection contains the pilot foundation and a named armature with 39 bones. The second collection holds 22 original helmeted heads and their identity patches. Switch the face and patch together. Collections 03 through 10 hold each family’s 14 cuts, including the six pairs. Collection 11 holds the sixteen bands. Collection 12 holds the plinth, camera and studio lights. The saved scene shows a complete 24-slot kit on Vega.

An equipped plate binds to a single bone with a vertex group of weight one and an Armature modifier. This keeps rigid enamel plates from flexing through their edges. The mannequin animates the pelvis, spine, chest, neck, head, both shoulders, elbows and wrists, both legs and boots, cape, chain and two joints per finger. The native pose solver computes both knees from the pelvis and the planted soles. It keeps boot contact through all 22 idle variations. Reduced motion holds a fixed stance. Inspecting a band in the game extends that finger and relaxes its tip while its neighbors stay in their original pose.

`Art/FieldSuitGeometry.py` is the parametric source of the runtime armor. It generates the small, bone-local `.tri` files directly. `Art/FieldSuit.py` imports those same surfaces, adds the fully bound Blender armature and keys its transforms from the native motion cache. Saving changes to the Blender scene alone does not export new game meshes.

## Attachments and material channels

| Socket | Binding |
| --- | --- |
| 0 to 2 | Helmet and visor on the head, gorget on the neck |
| 3 to 5 | Paired pauldrons, mail at the spine, cuirass at the chest |
| 6 to 8 | Paired bracers and gauntlets, belt at the pelvis |
| 9 to 11 | Paired legplates, greaves and boots |
| 12 and 13 | Cloak and amulet with distinct secondary pivots |
| 14 to 18 | Left thumb through little finger |
| 19 to 23 | Right thumb through little finger |

For a body piece the geometry ID is `8 * slot + cut`. For every band it is `112 + cut`. A single band can move between all ten fingers. The mirrored pieces invert local Y, then thumb seals yaw outward 54 degrees. The badge and pendant sit closer to the torso when no cuirass is present. The three skill ranks are independently readable on the raised bars. Tier affects the separate lens. Painting the shell preserves fixed metal, leather, edge details, the bars and the lens.

| Source sRGB | Use |
| --- | --- |
| `1655dd` | Family enamel or custom dye |
| `e61933` | Guard level |
| `21ef4a` | Arcana level |
| `bd25eb` | Arsenal level |
| `ff355c` | Moving rarity lens |

The armor bank contains 163 unique meshes, including 128 styles, 22 patches and 13 foundation pieces. A fully equipped figure displays at most 69 mesh components and 75,564 triangles, including an existing operator head and a plinth. Normal play has no fitted mannequin or extra lights. Only a swapped or repainted item and its paired side need new sections. The pose updates scene transforms rather than rebuilding triangles every frame.

## Reproduction and verification

Run from the project root. The portable checks use Python 3 and the standard library.

1. Run `python -B Art/FieldSuitCheck.py` to check the mesh inventory against the allowlist, unique geometry, winding, degenerate triangles, section and vertex limits, lamp and rank masks, color separation under baked wear, component budget, pose graph, foot contact and loop seam.
2. Run `python -B Art/FieldSuitFrame.py` to check conservative perspective bounds at 4:3, 16:9 and 21:9 over a full spin and the permitted tilt range. It checks the regular view against the camera clip planes, the window bounds and the spin controls. Inspect actual captures for highlights, text and silhouette in close view.
3. To confirm the source animation, build `Rounds/FieldSuitProbe.cpp` as a standalone C++20 program and run from the project root. This checks 22 operators at 120 Hz and all ten finger poses at 30 Hz. It writes `Saved/Release13/FieldSuitRig.txt`. Run `python -B Art/FieldSuitCheck.py --compare-motion` to compare the exported loop against the checked-in cache.
4. Run `blender --background --factory-startup --python-exit-code 4 Art/FieldSuit.blend --python Art/FieldSuitReopen.py`. It reopens the saved studio, checks object counts, UVs, bones, vertex groups and modifiers, and compares 16 authored poses plus deformed surface samples against the native animation. Append `-- --samples` for optional local renders in `Saved/Release13`. Run `Art/FieldSuitLineup.py` in the same Blender invocation in place of the reopen script to compare eight different operators and their family silhouettes in one render.
5. The non-shipping in-engine replay is `ArmorShopCheck` in `Verify.ps1`. Its `-FluxArmorShop` trial goes through actual item swaps, the ten ring mounts, gear removal, compare state, all 128 styles and all 22 operators. `FFieldSuit::Inspect` checks the loaded source identity, physical attachments, draw visibility, lens material, transform chain and empty sockets.

To regenerate after editing the geometry, run `python -B Art/FieldSuitGeometry.py` followed by `blender --background --factory-startup --python-exit-code 4 --python Art/FieldSuit.py`. If the native animation changed, first rerun the C++ probe and append `-- --refresh` to the Blender command. Append `--render` after the argument separator to save a local studio portrait. Run all checks after regeneration.
