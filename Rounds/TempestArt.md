# Tempest warden art

The eight meshes are deployed in Content/Models. Run the generator before validation. Rebuild the editable Blender scene with the last command.

~~~powershell
python Art/StormGuard.py
python Art/StormGuardQA.py --render
& 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe' --background --factory-startup -t 2 --python-exit-code 1 -P Art/StormGuard.py
~~~

[Pose sheet](../Art/StormGuard.png) shows front, three-quarter and full deployment. The software preview reads the eight serialized meshes directly and uses directional shading with brighter signal colors. The engine adds its own lighting. The Blender timeline is a four-second demonstration at 24 fps with the closing pose on frame 97. The blade and ring movements use opposite signs.

## Rig

Root at B.At(85), X forward, Y right, Z up, centimeters. No mesh collision. Spawn six procedural components in both cases. Body at identity. Core at (30,0,45), with existing X-axis spin and 1 to 1.29 scale. Use a separate animation branch before generic gaits and any later overrides. Refresh type bounds, boss tests, name tables, armor, flying, health, scale, encounter weights and test fixtures before enabling these IDs. Keep weapon and enemy IDs in separate namespaces.

| Type | Components | File in Content/Models | Pivot | Motion |
|---|---|---|---|---|
| 25 | Limb 0,1 | carapace_leg.tri | (0, ±42, −31) | Mirror Y on 0. Pitch by negative forward distance divided by 54 times inverse actor scale in radians. |
| 25 | Limb 2,3 | carapace_arm.tri | (−44, ±24, 31) | Mirror Y on 2. Yaw by side times 38° times opening fraction. |
| 25 | Body | carapace_body.tri | (0,0,0) | Horizontal axle. Turn with the actor. |
| 25 | Core | carapace_core.tri | (30,0,45) | Orange iris. |
| 26 | Limb 0,1,2 | nimbus_leg.tri | (0,0,45) | No mirroring. Roll by phase + 120° times index. |
| 26 | Limb 3 | nimbus_arm.tri | (0,0,45) | Roll opposite to orbiting vanes. |
| 26 | Body | nimbus_body.tri | (0,0,0) | Flying caster. |
| 26 | Core | nimbus_core.tri | (30,0,45) | Pink crystal. |

For Carapace, even slots use negative Y. Rotation signs assume the engine's pitch, yaw and roll convention. Use signed travel from movement projected on the forward vector. For turns, add differential wheel travel from local wheel offset. Suppress gait bob and actor tilt. The 54 cm tread reaches −85 cm. Closed bounds span ±80 cm across Y. Full spread reaches ±121.4 cm. Top reaches +116.2 cm. Start near 1.8 scale. Allow space around walls before opening. Keep doors closed during a straight charge, brake, then open on a 0.5 second tell. Only enable core damage when sufficiently exposed, for example above 0.35 opening. Leave a 1.4 second punish window after the attack. Gate damage explicitly because the parts have no collision.

For Nimbus, the caster stays upright and the center remains fixed even when the vanes accelerate. Reserve 130 cm radial clearance around the pivot and keep flying lift. Start near 1.6 scale. Stop each pod briefly before releasing a sequence of three bolts, then reverse the counter-ring as a tell for a radial pulse. The three cyan diamonds are aim cues. The pink central crystal is the weak point. Compute pod origins by transforming local (66.5,77,3) through each vane component.

## Materials and budgets

Material ID equals the sRGB byte triple, expressed here as hex. The opaque metal palette uses ink 0c1020, iron 344d5a, steel b7c4cc, ochre a6611a, sun ffad20, coal 6b1430, copper cd492b, crystal cdb8ff, plum 602c80, lapis 2252ce and violet 8c42df. Only hot ff3c0c, sky 4bcdf9 and pink ff20bc trigger the runtime signal predicate. Do not rely on section ordering. Triangles are clockwise under the game's cross product convention.

| Rig | Body | Leg per instance | Arm per instance | Core | Assembled triangles | RGB sections |
|---|---:|---:|---:|---:|---:|---:|
| Eclipse | 2360 | 172 | 1408 | 576 | 6096 | 34 |
| Citadel | 3348 | 596 | 1568 | 504 | 8180 | 47 |
| Carapace | 3216 | 2276 | 2132 | 548 | 12580 | 31 |
| Nimbus | 2772 | 1200 | 1632 | 684 | 8688 | 34 |

QA limits each new boss to 14,000 triangles and 40 sections. Nimbus instantiates the leg three times and the arm once. The figures are asset counts, with no GPU measurements. The game duplicates vertices for every triangle. A single Carapace has 37,740 visible vertex entries at full assembly.

## Review

The first shell test exposed coplanar bands inside the canopy and an open center seam. Hollow curved plates, kingpins, hydraulic ribs and a sealed blast door corrected both. The orbiting pods received cyan diamond inserts to separate them visually from the core. The final portable checks passed finite colors and coordinates, nondegenerate faces, duplicate rejection, balanced oriented edges, positive volume and part budgets. Pose checks cover center and four offset rays at five deployment fractions, four oblique sight rays per open pose, 48 wheel contact samples, orbital separation and 96 inner-ring samples. No gameplay or engine launch was used. The portable generator and validation ran under Python. Background Blender 5.3.1 then built StormGuard.blend using two threads with 6.45 GiB of available RAM.


Additional Blender validation passed after reopening the saved scene. StormGuardSceneQA.py compares deployed colors and triangle coordinates to the meshes linked to all twelve pivots and verifies location, scale and rotation across all 97 sampled frames. Run it in background Blender with the same two-thread options after generating the scene.
