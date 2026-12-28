# Machined · six working receivers

These are original cover plates, instruments and mechanisms for family IDs 5–9 and 12. The original stock interiors, grip wells, magazines, trigger guards, ADS axes, optic masks, muzzle locations, Prism bridges and badge sockets stay in place. The new exteriors fit over them. The selector, inventory, finish bench and first-person parts use the same family numbers. No changes to gun ownership, rules, fire timing, ammo, save data or the controller layout.

## Integration

The 18 machined meshes extend the Rivet receiver set. Keep the original receivers and previews available as a fallback.

The first-person render path keeps at most two extra components, both children of Weapon. On equip it loads the jacket and moving mechanism with the equipped enamel and the matching family surface profile. The native pose update samples the Rivet cycle and the existing reload fraction. It moves one part, skips unchanged transforms, and adjusts emissive intensity on the same quantized feedback steps as the receiver. Swapping and resetting explicitly suppress both components even across recursive visibility changes. The title bench loads one complete static preview. The flat inventory uses the same preview through the existing face reader. No new model lookup on the firing path.

Use -ClassicMachined to compare with the original upper assemblies while retaining Rivet ejection and action. -ClassicAction disables both passes. Missing members of a family's three-file set restore legacy art for that family at load. Availability is cached until restart. Content files with damaged but nonempty geometry require the offline check below. No controller input or save preferences are required for these comparisons.

## Signature and cost

All dimensions are centimeters. Aperture values are the minimum free radius divided by camera distance for the added parts, then the required radius ratio across the five optic options. Exit X is the farthest original muzzle surface. No new part projects past it.

| Family | Distinct motion | Exit X | Aperture | Added triangles | Sections | Preview triangles |
|---|---|---:|---:|---:|---:|---:|
| 5 Sniper | Cobalt stock, folding supports, pressure needle | 90.055 | .0828 / .0816 | 8792 | 12 | 16544 |
| 6 AK | Sling handles, clay shrouds, axial piston | 65.055 | .0699 / .0434 | 5724 | 10 | 11744 |
| 7 Revolver | Honey enamel, indexed six-pocket crown | 36 | .0810 / .0463 | 5804 | 12 | 8804 |
| 8 Scatter | Side release, red twin guards, sliding choke | 59 | .0703 / .0464 | 7344 | 12 | 10716 |
| 9 Coil | Ivory conduit, three-leaf induction rotors | 88 | .0823 / .0816 | 10072 | 10 | 14504 |
| 12 Pulse | Orchid heat rails, five-blade radiator | 65 | .0819 / .0434 | 7488 | 11 | 11132 |

The two assembled views for each family in MachinedCompare.jpg are Cycles renders of the same frame. Left shows Rivet. Right adds Machined. The stock glass and sight furniture shown here are the original reference meshes prior to the first-person optic cut. The Blender renders demonstrate geometry and movement, with representative lighting and finishes.

## Authoring and testing

Keep the Aurora and Rivet helpers in Art, including RivetTrace.txt. The readback check uses NumPy and Pillow.

1. Run `Art\MachinedProbe.cmd` with the local Visual Studio 2022 Build Tools, or compile the probe under C++17 with Source/Flux on the include path and redirect stdout to Art/MachinedTrace.txt. The runtime header passed 17,472 motion samples at 20–240 Hz. The trace contains two impulses and one magazine exchange per family.
2. `python -B Art/MachinedFrames.py` exports 18 assets from the assembly descriptions. `python -B Art/MachinedRead.py` checks exact regeneration, assembly order, port clearance, muzzle limit, signal swatches, face area and bounds. Current total is 118,668 triangles across all files including six entire preview guns.
3. `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/MachinedQA.py` checks the shutter against both sets of sights, original stock, side mechanisms, Prism, all 18 receiver emblems, and grip meshes. This covers 90 simulated poses per family, support and magazine travel at 90 reload samples per family, and three trigger positions with seven glove variants including the three Argent distal joints. No additional contacts reported. Repeat with MachinedJoints.py to list disconnected construction islands at rest. Current output is empty.
4. `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/MachinedStage.py -- --render --before` writes and reopens six editable, animated scenes, checks 540 motor poses against native transforms and renders twelve views with one CPU worker. Use --existing to reopen an already saved project instead. Peak sampled point error was below 0.000004 cm. `python -B Art/MachinedSheet.py` assembles the image studies.

Run the nonshipping disposable trial with `-FluxTrial -FluxMachinedArt -RenderOffscreen -FluxShots`, then repeat with `-ClassicMachined`. It checks all 53 binds and requests 19 frames covering the six sights, firing responses and hip positions plus revolver exchange. Expect MachinedArt complete PASS. The earlier -FluxRivetArt still covers ejection. Offline probes model the local unmirrored gun rig and sampled motions. They do not simulate the camera depth pass or every possible transient grip.
