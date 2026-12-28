# Rivet action workshop

## Apply and compare

The 22 articulated parts and three case sounds serve the 53 weapon families. Editable meshes, timing traces and nine studio studies are in Art.

Use `-FluxTrial -FluxRivetArt -RenderOffscreen -FluxShots` in the isolated nonshipping harness. Repeat with `-ClassicAction` for the original sprites and handling. The trial equips each of the 53 receivers, checks local coordinates, simulates controller input on 18 of them and requests 20 frames, including two floor views. Check the log for RivetArt complete PASS. The standalone UE automation test is Flux.Rivet.ReceiverMotion.

## What moves

All receiver IDs have a calibrated local outlet and direction in RivetPorts.inl. FRivetAction::Port converts the current one into world coordinates, including Duet's reflected left weapon. Ports measure a surface envelope, so a point stays stable even as a bolt moves. The simulation avoids substituting a cosmetic transform for a real muzzle. Beacon's three fitted bodies share the original measurement at each outlet.

* Families 5 through 12 lacked moving receiver meshes. The left mechanisms now include a lifting bolt, straight action, indexing wheel, returning breech, cooling vanes, belt drive and short carriages. The original Action slot stays untouched for older tests. Models 13 through 25 except the rotating Cyclone keep their existing stroke limits and visibly hold the rear stop before closing.
* Short cases, tapered brass, fluted-rim shells and belt links use true three-dimensional meshes. The wheel retains cases until the reload tips the receiver. Reed hands off its authored shell to world-space motion after the last rack frame. Chasm can release two, and the paired Cleaver releases both. When the world blocks the outlet, the case stays hidden.
* Pressure valves pulse with firing heat. Vapor, ion threads, pollen, frost and fire differ in color and the length, width, lift and rotation of their contraction. Flash reduction suppresses the jets at minimum and scales signal brightness. No additional camera, recoil, audio on firing, ammo adjustment or aiming correction is applied.
* To keep existing particle budget branches and randomness unchanged, the three original sprite paths still reserve their slots, advance the same draws and hide only the replacement sprite. Cosmetic variation uses independent integer samples.
* The action owns at most 16 world components, two rail components and two pressure components. World cases have at most three contacts, one static sweep per moving case per frame, no physics bodies, no shadows or navigation, and lifetimes below 1.94 seconds. The oldest cases may be recycled sooner at sustained high speed. The first audible impact is rate-limited to once per .23 seconds and within 4.2 m. Pauses, sector changes and death clear pending effects. Fitting another receiver reuses the components.
* The visible ballistics approximate each object with a sphere and settle the long axis parallel to the floor. Dynamic objects and moving floors are outside this cosmetic contact model. Effects near the eye or directly over the reticle are suppressed. Sound 570 covers brass, 571 covers hollow shells and 572 covers steel links.

## Rebuild

From the project root with Aurora art scripts, Prism, Highline, Argent and all original weapon files available, run these in order.

1. `python -B Art/RivetFit.py` measures the frame and moving-action envelope. It writes Source/Flux/RivetPorts.inl and optionally checks Beacon compatibility. Use Python with NumPy.
2. `Art\RivetProbe.cmd` builds a small MSVC probe for the actual runtime timeline. It verified 33,920 firing intervals, 744,544 poses and 38,160 ballistic lifetimes over eight frame rates. The flat-floor probe checks analytic gravity, contact bounds and settling. It exports 720 carriage poses.
3. `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/RivetStage.py -- --render` authors and reads back 22 game meshes and nine scenes. The Blender master reopens and compares two points on each drive at each frame. Maximum error was below 0.000002 cm.
4. `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/RivetSurvey.py` checks 720 carriage poses against static stock, rails, Prism components, operator pins, nominal grip and optic fixtures, plus 138 pressure valve poses against stock and the sight cone. This is a fit check for the nominal grip. Gameplay sleeves, extreme movement and actual lighting require the offscreen gallery.

The studio cards use a cool light marker to show mask placement. The game sets each signal hue on its existing material.
