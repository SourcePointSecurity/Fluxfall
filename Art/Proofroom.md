# Proofroom · turbine hall

The target's orange critical bullseye, smaller cyan body center and ivory rings distinguish shot placement in a dark hall. The pedestal rides on skids. Its upper gimbal carries the chest, independently hinged head and two moving arms. The water wheel uses sixteen scoops, eight forged spokes, copper lips, structural diagonal braces and a backlit central droplet. The gauge uses the same droplet symbol and an elevated red pointer.

## Model contract

| File | Pivot and intended use | Triangles | Sections |
| --- | --- | ---: | ---: |
| proof_base.tri | Floor, fixed to actor root | 748 | 3 |
| proof_chest.tri | Relative to root at Z67 | 876 | 4 |
| proof_head.tri | Relative to chest at Z97 | 1064 | 5 |
| proof_arm.tri × 2 | Relative to chest at (−3, ±40, 56), each | 232 | 4 |
| proof_wheel.tri | Axle through origin, +Y facing, 623.258 cm radius, 122 cm half width | 5616 | 8 |
| proof_gauge.tri | Mount at X0, face +X, 96 cm radius, 48 cm total depth | 1440 | 7 |

The wheel spins with UE pitch. Its front has extra lighting and registry marks. The wheel and gauge each have a single emissive color with red exactly 255. The target uses the first-person game's cyan and red signal rule. The two arm instances share materials.

## Binding

Include ProofDummy.h and call ProofDummy::Create(F,B) on a fresh type 0 FHostile with Scale=1, Lift=0 and floor position in Pos. It spawns a root actor at yaw 180 so the local +X face points −X. Limb[0] is the spring platform, Limb[1] is the head and Limb[2] and [3] are the arms. Core stays null. Call ProofDummy::Pose(B,Dt) after updating Pos and Flash. Gameplay supplies Flash=0.13 on hit and decays it. The driver only changes the display transforms, with a damped return. The caller owns actor destruction. No target part provides physical collision or navigation.

## Rebuild and checks

From Art, Blender 5.3.1 and Python with NumPy and Pillow were used for the following steps.

```powershell
$Blender = 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe'
& $Blender -b --factory-startup -t 1 --python-exit-code 1 -P Proofroom.py
& $Blender -b Proofroom.blend -t 1 --python-exit-code 1 -P ProofroomQA.py
python -B ProofroomQA.py
python -B ProofroomStudy.py
```

The editable scene includes cameras named Target, Gauge and Wheel. Reopen verification covered the parent hierarchy, per-material triangles and keyed rotation at eleven frames. Blender's triangle exports matched the standalone Python output byte for byte. Portable checks covered palette, finite vertices, duplicate faces, orientation, directed edges, wheel and gauge clearances, frontmost bullseye colors and 131 stages of the authored recoil curve. Both aim points remain inside the standard spherical samples. Proofroom.png is the software study of the meshes. No Unreal compilation, scene loading or collision tests were performed during art staging.
