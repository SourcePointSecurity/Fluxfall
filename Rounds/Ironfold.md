# Ironfold mechanical contacts

The two enemy rigs each use 24 movable components, four paint finishes and a lighter set of meshes for distant spawns. The Blender file includes a staged eight-second demonstration of both rigs. Gameplay drives the same transforms continuously from the field's motion and attack state.

## Silhouettes

**Brass Strider, chassis 4.** The front tread sections become feet. The back bogies lift behind the cab, the knees extend and a pair of four-tube rocket pods unfold on yokes. The shutters swing clear before firing. The cannon has a separate pitch and recoil pivot. All four exposed sprockets turn with travel, including when parked at different angles.

**Rimclaw, chassis 5.** The paired wheels brake and line up at their closest split. The claws contact the ground before the four rim halves leave it. The rims spread over the shoulders and hips. Two sickles and two opposing jaws open on exposed wrist rams before a crossing strike. The rear turbine turns separately.

| Unscaled reference | Brass Strider | Rimclaw |
| --- | --- | --- |
| Folded envelope, length × width × height | 243 × 170 × 139 cm | 145 × 142 × 145 cm |
| Standing envelope | 221 × 216 × 312 cm | 175 × 171 × 199 cm |
| Deployment time | 1.45 s | 0.95 s |
| Lens pivot, folded to standing, x and z | (45, 96) to (41, 250) | (38, 81) to (30, 163) |
| Projectile origin, x and z | (119, 120) to (123, 282) | (63, 81) to (55, 163) |
| Near triangle ceiling | 21,120 | 17,858 |
| Far triangle ceiling | 6,272 | 5,816 |

Envelopes measure the first finish at frames 1 and 82. Socket examples use the neutral stance, level floor and no recoil. The collision point lies 23 cm or 21 cm ahead of the lens pivot on its own forward axis. Treads, hands, blade tips and antennas can extend beyond neutral bounds. Leave room at both flanks.

## Source and runtime

- `Source/Flux/IronfoldCatalog.h` maps each joint and finish to a part. `IronfoldParts.h` builds exact accepted names for the runtime loader. Near and distant art total 76 unique files under `Content/Models`.
- `IronfoldDrive.h` evaluates the poses in floor coordinates. The positive X axis points forward and positive Y points right. Z measures centimeters above the ground. The runtime subtracts 85 cm before applying the field actor's world transform.
- `IronfoldRig.cpp` binds all parts before publishing the rig. It samples the two supporting surfaces, smooths small floor differences and rejects ledges. Travel is proportional to speed and inversely proportional to radius and body scale. The critical point and muzzle follow the same joints as the render mesh. Flash settings attenuate lamp impulses and camera shake off suppresses optional spinning and debris.
- `Art/Ironfold.py` builds closed parts through the Zephyr tools and checks the saved scene by reopening it. The hidden model library retains all paints and distance variants. Each visible part uses original pivot-local vertices and its own action. The keyframes take their location, rotation and extension from the C++ motion output.
- The timeline runs at **30 fps**. Frame **1** shows rolling, **29** releases the locks, **76** settles the legs, **102** strides, **145** charges, **166** attacks, **178** reacts to a hit, **187** stows and **234** returns to travel.

## Rebuild and verify

Run these commands at project root in an x64 Developer PowerShell with MSVC, Blender 5.3 and Python with NumPy installed. The Blender command replaces generated Ironfold art. The probe alone runs without the game.

```powershell
New-Item -ItemType Directory -Force -Path Saved/Release13/Classcraft | Out-Null
cl.exe /std:c++17 /EHsc /W4 /WX /O2 /I Source\Flux /FoSaved\Release13\Classcraft\IronfoldProbe.obj /FeSaved\Release13\Classcraft\IronfoldProbe.exe Rounds\IronfoldProbe.cpp
& .\Saved\Release13\Classcraft\IronfoldProbe.exe Saved\Release13\Classcraft\IronfoldMotion.csv
$Blender = 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe'
& $Blender --background --factory-startup --threads 2 --python-exit-code 1 --python Art/Ironfold.py -- --proof
python Art/IronfoldCheck.py
```

The portable motion probe covers 24,240 mixed cases, follows knee, axle, wrist and piston endpoints, checks continuity through deployment and exports 11,520 joint transforms. The geometry check tests all 16 combinations of chassis, finish and distance at 240 poses. It catches malformed or duplicate files, winding, missing lamp colors, floor contact and mismatched LOD bounds. The Unreal test `Flux.Field.IronfoldRig` independently loads every part and compares live rotator math against the exporter.

For the offline enemy guide, `Art/IronfoldCards.py` reads the saved Blender scene in the background and renders frames 29 through 239 at 15 fps. `Art/ContactPosts.py` creates the two foot troop illustrations from Signal Works. None of the studio lights or floor geometry ships as combat geometry.
