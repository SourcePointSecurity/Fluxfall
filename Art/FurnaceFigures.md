# Furnace • Juno and Cairn

![Flight deck and action portraits](FurnaceBoard.png)

Juno salvages machinery on magnetic skates. An amber wraparound visor, exposed return-line reels, staggered race numbers and four illuminated wheel bearings repeat the five-bladed cutter's radial silhouette. Cairn carries a mobile siege battery. A stepped celadon shell, three-bar filter mask, raised periscope and shock-isolated range eye repeat the boxy field carriage. Both sets were modeled from original scripted solids. Their new silhouettes, pins and gear use the same local joint naming and socket convention as Afterimage and Solstice.

## Assembly

Use FurnaceFigures.patch at project root with the Furnace progression and abilities patch. The patch adds FurnaceMotion.inl and updates AfterimageRig.cpp, AfterimageRig.h, Field.cpp, NightglassRender.cpp and FlightDeckTest.cpp. The Launch snapshot contains 16 Field badge names and 14 Nightglass names. Keep all 18 in both arrays when merging newer revisions. In Content, install the 44 .tri files from Models and both RGBA portraits from Portraits. There are no new .uasset or save types. Operators use their unsuffixed juno.tri and cairn.tri on first-person weapons. Their original palette keys #FFD470 and #96FFE0 are explicitly lit on the deck and on the right-hand pins. Combat hardware uses RailArt's independent #FF355C lamp mask.

| Index | Deck | Full figure | Portrait | Pin |
|---|---|---|---|---|
|16 Juno|18,074 triangles|20,926 triangles|Juno.png|220 triangles|
|17 Cairn|15,864 triangles|18,176 triangles|Cairn.png|152 triangles|

The menu reuses twelve rigid pieces per character, including a fixed plinth. A full figure uses 18 meshes. The deck body goes on DisplayGun, and the shared Drive carries the head. Hand, arm, back panel and device transforms inherit the display transform once. The existing glove and sleeve system still handles gun fit. The table includes the miniature held device. The gameplay props below are separate.

| File | Pivot | Gameplay motion |
|---|---|---|
|furnace_disc.tri|Center, radius 34.98 cm, height ±6.93 cm|Roll around the local Z axis. The five tooth edges and asymmetric color course show rotation.|
|furnace_cart.tri|Floor center, +X forward, +Y right|Translate, yaw, keep on level ground. Track deck ends at Z52 cm.|
|furnace_turret.tri|Cart + (0,0,52)|Yaw around the vertical axis. The rotating bearing intersects its fixed hub by design.|
|furnace_barrel.tri|Turret + (2,0,26)|Elevate 0–68 degrees, retract 0–8 cm along the firing axis. The muzzle is at (71,0,0) in tube space.|

![Mechanical assembly](FurnaceBattery.png)

## Motion

All transforms are in centimeters. Afterimage::Pose writes actor-local transforms. Joint order is body, head, left upper arm, forearm and hand, right upper arm, forearm and hand, two back panels, hand device, waist, then left and right thigh, shin and boot. The upper chain is parented to the chest. In the full figures the waist counterrotates the lean, and the legs use a two-link solve against the lowest wheel or tread. The palm is the device's parent, with orientation compensated in world space for the spin or deployment. Preserve the same parent indices when editing packed clips. The generator encodes translation in hundredths of a centimeter and quaternion components in signed shorts.

| Move | Duration | Keys per joint | Detail |
|---|---|---|---|
| Deck | 4.80 s | 60 | Check the palm and deploy the remote in miniature. The arm rises at 32%, the device peaks at 39%, then settles. |
| Run | 0.84 s | 42 | Juno pushes off an edge and leans into a glide. Cairn rolls weight over a planted tread. |
| Cast | 1.32 s | 44 | Draw back at 27%, dispatch at 39% and follow through into recovery. |

The Blender scenes use 50 fps and a duplicated loop boundary. Each figure has three editable scenes with named parts and vertex groups. The payload scene shows the full-size barrel recoiling under the yawing turret, as well as the free disc. The floating miniature and the large deployable prop deliberately use different budgets. Cycles studio lighting and bevel highlights are authored display treatments. Only the geometry and palette are shipped with the meshes.

## Rebuild and QA

Use Python with NumPy, SciPy and Pillow for offline checks. Use Blender 5.3 in background mode on one CPU worker. Work from the source project root. Keep the existing plate meshes, weapon frames, AfterimageMotion.inl and HighlineReview.py available. The art scripts do not edit game data. Regenerating files replaces only this kit's artwork, profile clips and study outputs.

```
python -B Art/FurnaceFigures.py
python -B Art/FurnaceMotion.py
python -B Art/FurnacePacked.py
python -B Art/FurnaceQA.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/FurnaceRig.py -- --full --strict
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/FurnacePins.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/FurnacePayload.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/FurnaceStudio.py -- --render
python -B Art/FurnaceBoard.py
```

FurnacePacked checks wire-format coordinates, lamp keys, parent indices and 5,256 packed joint records. FurnaceQA checks component edges, nondegenerate faces, triangle orientation, the deck and fitting cameras, and planted sole height. FurnaceRig checks poses with Blender BVH contact tests, including arm and head separation from the optional plate and device. FurnacePins probes both new pins against every frame. FurnacePayload checks the actual exported files against RailArt's number and face limits and exercises the trunnions through 69 pitch angles, three recoil states and 36 turret angles. FurnaceStudio saves and reopens the editable master and checks local-to-world samples. Use --render --study for reduced previews.

The validation is sampled. It cannot rule out every subframe contact, video setting or future receiver. Test with -FluxTrial -FluxDeck -RenderOffscreen -FluxShots in a nonshipping build. Expect 18 operator selections and 20 views. Inspect DeckJuno, DeckCairn, the final dressed view and deployment. These offline Blender tests do not launch Unreal.

