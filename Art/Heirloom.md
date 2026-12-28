# House of the Falling Star

The violet transit valise is an animated replacement for the original indoor equipment case. It uses the same 1.5 scale, beacon, point light and collection radius. The exterior has a gilded compass, beveled corner rails, offset buckles and the original inset chevron. The matching inner rose opens to reveal a suspended seal. Its glow follows the actual awarded gun.

## Source

Heirloom.blend is an editable 96-frame study, with one object per rigid body and linked spring levers. The low-detail proxy is hidden in the scene. The studio floor, camera and lights are for rendering only. Frames 1, 42 and 73 show idle, release tension and a Legendary example. The renderer uses two CPU threads. Authoring units are cm with +X forward, +Y right and +Z up.

Run these commands in the project root with Blender 5.3 and Python with NumPy. HeirloomStudio.py rebuilds the named scene and the six game files. Back up hand edits before regenerating. Editing the .blend alone does not change the text meshes. The parametric art source is Heirloom.py, with the shared solid and winding helpers in VaultSource.py. The Blender display and game exporter both read the same face descriptions. The Unreal triangle order is reversed from Blender. The mask #FF355C denotes dynamic signal, colored by the rig.

```
blender -b --factory-startup -t 2 --python-exit-code 1 --python Art/HeirloomStudio.py -- --proof
blender -b Art/Heirloom.blend -t 1 --python-exit-code 1 --python Art/HeirloomCheck.py
python -B Art/HeirloomCheck.py
```

## Mechanics

The front buckles pivot at (31,Â±23,21), the lid at (âˆ’29,0,34), and the compass at (29,0,15) relative to the lid with a captive moving spindle. The seed rises at X7 from the tray. Positive Unreal pitch maps to negative Blender Y. HeirloomMotion.h is the runtime envelope and HeirloomPose.py mirrors it for the study. Rewards activate immediately. The lid peaks at about 76Â°, the sigil lifts from 0.235 to 0.54 s, and both retire by 0.96 s. The actor's lifespan is a secondary safety limit at 1.41 s.

The near model uses 6,832 triangles closed and adds 464 while the seal is visible. One 596-triangle proxy stands in at distance. With the standard vertex material this is eight open-world sections at rest, ten at collection or two at distance. Signal color is separate from the metalwork. At 1920 pixels wide, horizontal FOV 94Â° and a 162 cm eye height, the largest tested outer-bound change between LODs was 2.71 px at 15.1 m or 2.21 px at 18.4 m. These are sampled bounding edges, not full image differences. The test samples all 16 azimuths. No actor or component adds collision. The second light color and chimes are disabled by -ClassicChest.

