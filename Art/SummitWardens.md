# The three Summit wardens

Each warden has a distinctive way of holding a pair of dangerous lights. Watch the silhouette as the signal changes from the local accent into amber and finally white. A successful interruption darkens that side and lowers its mechanism. On full break, two physically separate leaves uncover the heart. The actors carry no permanent floor marks or invisible damage proxies in the art files.

| Type | Character | Parts | Mesh files | Triangles per actor | Normal sections |
| --- | --- | ---: | ---: | ---: | ---: |
| 33 | The Nacre | 27 | 19 | 25,524 | 33 |
| 34 | The Anvil | 25 | 14 | 30,728 | 31 |
| 35 | The Weaver | 29 | 21 | 19,568 | 35 |

### The Nacre

Eight fluted ribs on each shell grow from a hinged brace behind the shoulders. The handles of two independently aimed mirrors extend out over the feet. Their pupil slits stay distinct against the white charging light. A traveling crest on the brow accompanies a planted gait. Each ankle follows a lift curve and the articulated knees solve for constant segment length. The greaves face out over the toes. A pair of hinged valves protects a domed pearl.

### The Anvil

The two wheel pairs roll around separate axles. Their motion uses traveled distance divided by the local 64 cm rolling radius. The copper hammers travel on independent linkages. During a warning the target rises 31 cm with its ram. At release the hammer falls, the bright trim turns red and the telescoping drive retracts. Twin jaws separate vertically to expose the striped kiln. The intake duct, brake lines and large rocker arms are visible at player eye height.

### The Weaver

The high lance, hooked main blade and swept hem of each wing fold with different amplitudes. Six connected ribbon sections trail beneath. A split eclipse opens around a faceted star, flanked by suspended spools. The sky clock turns more quickly in later phases. The smaller moons run through the plane of the clock without covering the vulnerable heart. The motion solver keeps the actor floor-based and supplies the visual hover.

## Authoring

Open `Art/SummitWardens.blend` in Blender 5.3. Each actor has its own collection and root. Root separation is for editorial viewing. The local mesh +X axis points toward the player, +Y points right and +Z points up. Distances are centimeters. Named vertex groups identify individual machined features. The first nine joint indices are identical on each rig.

| Joint | Function |
| --- | --- |
| 0 | Main body |
| 1 | Central target |
| 2 and 3 | Port and starboard counter targets |
| 4 and 5 | Paired core shutters |
| 6 and 7 | Compensating rotors at the counter pivots |
| 8 | Phase mechanism |

The front of the camera sees negative Y on its right. Firing points are on the local forward axes of the lights. The rig uses the exact gameplay solver sampled in a 360-frame, 30 fps demonstration. This timeline is a visual exercise. The runtime drives the same inputs from encounter logic.

- Frame 1 starts a walking or hovering study.
- Frames 21 through 72 charge port. Frame 73 starts the recoil.
- Frames 141 through 192 charge starboard.
- Frame 261 starts the bilateral phase attack. Frame 290 is the paired warning.
- Frame 294 interrupts port. Frame 313 exposes the center. Frame 332 is the stagger study.

The portable source of truth for geometry is `SummitForge.py`. Use its three construction functions and finishing pass to change proportions or detailing. Edit one part in its own local space and inspect its pivot in Blender. Changes made only in the .blend are not exported by this script. Keep both ends of every telescoping link on the local X axis. Update both the layout and the solver when changing joint indices. The two mask colors have specific uses. #FF355C becomes an independent animated section and #FFF0FF becomes a steady colored accent. Other finishes use an sRGB red channel below 255. Each mesh is limited to ten finishes. Blender materials model the ceramic clear coat, iridescence, brushed metal and rim lighting for the studies. Runtime triangles use the existing Galleria surface and signal material.

## Reproduction

In the source project, with NumPy available to Python and Blender 5.3 installed, check the shipped result from a writable working copy.

```powershell
python -B Art/SummitQA.py --blender "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe"
```

The default checks consume the included compressed native trace `SummitSamples.z`. Rebuild all authored files, the demonstration trace, camera sheets and six transparent Cycles renders with the following command on a Windows workstation with Visual Studio 2022 Build Tools installed in the default location. It overwrites the matching generated files. Keep personal edits in another copy.

```powershell
python -B Art/SummitQA.py --blender "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe" --native --author --studies
```

The C++17 standalone probe includes the same SummitAct.h that Unreal compiles. The three rates, discrete phases and attack mask combinations cover 56,808 solver states. SummitCheck tests the text format, coordinates, masks, winding, counts, ground clearance and sampled bounds. SummitPlanes tests differing coplanar finishes within a part. SummitClearance checks selected independent moving pairs at 21 animation frames. Articulated joints and overlapping jacket seams are intentional. SummitSight casts against actual exported triangles over two scales, five horizontal angles and four distances. Its closed tests require a shutter on the center line inside 12 degrees. Its open tests measure signal coverage with a 15 cm sample disc. SummitReopen compares keyed local matrices and light colors with the native trace after reloading the Blender file. SummitRead and SummitDistance are software views. Distance columns are 12.5, 21 and 34 meters at a 94 degree horizontal field of view, cropped from a simulated 1920-pixel viewport. Actual lighting, shadows, mounted materials and gameplay still require the Unreal integration test.
