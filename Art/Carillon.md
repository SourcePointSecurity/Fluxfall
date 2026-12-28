# Carillon

All geometry is original. The cathedral carries bronze bells, a pipe gallery, dual clock faces, paired ivory conductor batons and a pendulum on a gilded lyre. The three bells share a casting. The front dial detaches as a single object so the luminous pendulum remains readable after the break. The crown and central organ use independent pivots.

## Rig contract

Positions are cm from the floor under the central axis unless otherwise stated. +X points forward, +Y right, Z up. Use positive scales. Add hull displacement to all floor-relative Z positions during locomotion.

| carillon_ suffix | neutral pivot or linkage | triangles per part | colors | copies |
| --- | --- | ---: | ---: | ---: |
| hull | (0,0,200) | 3880 | 7 | 1 |
| spire | (0,0,334) | 3972 | 6 | 1 |
| crown | (0,0,334), rotating around Z | 1428 | 5 | 1 |
| bell | crown local (123,0,51) rotated at 0/120/240° | 1640 | 4 | 3 |
| pendulum | (130,0,215), roll around X | 992 | 4 | 1 |
| plate | (130,0,215) | 992 | 6 | 1 |
| arm_l, arm_r | (20,−109,224) and (20,109,224) | 952 | 6 | 2 |
| leg | (±56,±56,170), yaw ±45/135° | 672 | 4 | 4 |
| foot | leg local (94,0,−58), world pitch 0 | 568 | 4 | 4 |

18 pieces, 23,048 triangles, 84 sections. Clock peak 498. Bell scripted hit center local (0,0,−51), mouth radius 47. Pendulum hit center (0,0,−121), visible radius 37, rear face x−5. Baton tip x172. Foot sole center (32,0,−112), toe projects x69. Surface colors encoded sRGB, red 255 emissive. Bell #ffbc52 maps to charge yellow and feedback cyan, pendulum #ffda6b to vulnerability, other #ffecd1 lamps static.

Shoulder pitch −20 to +14°, yaw magnitude 44 to 34° linearly coupled across that range. Allow shoulders to flare when dropping into a slam. Use diagonal gait pairs with opposing knee lift. Keep ankle pitch zero and drive knee height by hip rotation. Frame the next bell directly above the dial for its charge. Brighten the lower seam and clapper first. During exposure throw the front dial clear, briefly arrest the crown then reverse, dim the body glass. Pitch bells away from their sockets on defeat.

## Checks

Blender 5.3.1 source scene has an eight-second looping rig (30 fps plus a repeat frame) and a lit hero camera. The example uses fixed hip yaw and ±26° pendulum roll. With 4° of yaw travel on the hips, reduce pendulum amplitude to ±23° to keep the rim clear of the knee ornament. The QA sweep samples 73 leg configurations including startup crouch, 47 swing positions, 35 arm pitch values and 72 angular samples of the rotor. It checks the near-side representative limb and bell. It excludes attached bearing contacts, debris and plate release, where movement is controlled by runtime code. All ten meshes pass connected-component and cross-color coplanar tests. The re-open check compares serialized winding, materials and positions and checks sole lift (0…18 cm) and bell radius for all 241 keyed frames. No game or save is used.

Run the following from the Art folder. System Python uses NumPy and Pillow for the raster study and relic icons.

```
blender -b --factory-startup -t 2 --python-exit-code 1 -P CarillonStudio.py -- --render
blender -b --factory-startup -t 1 --python-exit-code 1 -P CarillonStudio.py -- --verify
blender -b --factory-startup -t 1 --python-exit-code 1 -P CarillonCheck.py
python -B CarillonStudy.py
python -B RelicStudio.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P RelicGallery.py
```

CarillonHero.png is the lit Cycles view. CarillonStudy.png shows the clock face, the exposed pendulum and the rear winding dial. RelicGallery.blend contains the 14 named trophy meshes. Their transparent inventory icons come from the same geometry through a CPU raster study with hand-tuned color, soft emission and edge highlights. RelicStudy.png compares each icon at 140 and 50 pixels. Only the 10 triangle files and 14 transparent 512×512 relic icons under Content are needed at runtime.
