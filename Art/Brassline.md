# Brassline Foundry

Four late-model tools from the workshops that supplied the district elites. The Bench scenes in Brassline.blend show their moving mechanisms. The Grip scenes show the same geometry at the eye, including support transfer, articulated trigger finger, detachable magazines, hand armor, sleeves, badge and changing camera angle. Each scene runs 156 frames at 30 fps. Use frames 1, 12, 17, 50, 52, 89, 103 and 147 for ready, release, cycle, aim, aimed fire, reload, exchange and reset.

## Design notes

* Bobbin originated as a filament inspection tool on Loom's lines. Two violet marks on its comb match the two-part burst, and an openwork braid winds through a gold guide. The tunnel sight has a cut ring of calibration ticks, knurled wheels and a winding-count window.
* Ratchet carries the oxidized metal, springs and heavy enamel of a foundry gate. A one-dot and three-dot cam separates two fire modes. Herringbone marks on the cheek pad and tall hooked sights help track the receiver as the pump slides.
* Accord reuses the cooling fins and insulated metalwork of Haven's field equipment. Three arrows on the ribbed pad point toward the mint reader. A folded range ladder and triangle of light frame the blade. Its belt, feed roller and top cover are separate.
* Shrike takes the profile of a courier bird. Gold vanes close over the muzzle. A pair of coral peeps sit above a single-round dial. The micro-rocket has a separate skin, tip, luminous band and stabilizers.

## Rig contract

Centimeters in Unreal axes. X points down the barrel, Y to the right, Z up. Keep every piece at its native frame origin except shrike_rocket. Each *_preview is a complete ready assembly for inventory. Avoid stacking the parts over a preview. Receiver mesh names end in _frame, _action, _mag and _trigger. Additional mechanisms are listed below. Active triangles and color sections count the gun alone.

| Model | Asset root | Muzzle X | Main enamel | Lamp | Action X at peak | Triangles / sections |
|---|---|---:|---|---|---:|---:|
| 43 | bobbin | 73 | #5D457D | #DB9BFF | −5.8 | 21,760 / 35 |
| 44 | ratchet | 66 | #AE4526 | #FFAD49 | −4.9 | 23,564 / 40 |
| 45 | accord | 76 | #146464 | #51F5B2 | −6.1 | 22,718 / 43 |
| 46 | shrike | 34 | #E7A52E | #FF705C | −3.7 | 14,812 / 43 |

Every muzzle is at Y 0, Z 2.5. Iron sight ray Y 0 Z 11. All badges use (0,−3.15,0). The right wrist is at (−6,4,−9), trigger finger (7,−.55,3.2) relative to wrist, yaw −10° times pull. Seat all the following hands with identity rotation.

| Family | Support hand and wrist | Grip on magazine |
|---|---|---|
| Bobbin | Cradle (32,−8.415,−4.86) | Load (8.42,−5.18,−11.98) |
| Ratchet | Cradle (32−6.4p,−8.51,−5.495) | Box (12,−14.38,−17.05) |
| Accord | Cradle (32,−8.415,−4.86) | Box (12,−14.38,−17.05) |
| Shrike | Pair (−5.88,−7.18,−7.93) | Load (−4.8,−5.8,−15.31) |

Use the latest Lodestar service motion with wrist lift (−1.6,−4,−16.5) following the detachment arc. The magazine Y path includes +14 × Drop³. The camera-space presentation study uses 94/76° horizontal FOV and the current raised service exchange, roll +65°, pitch −5°, yaw −14° and Z +3.2 cm times Dip, in addition to the common hip and X displacement. Use the actual model FOV set by gameplay. The study isolates mechanics without camera shake.

### Mechanisms

Use k for normalized kick, p for delayed secondary motion, c for cumulative number of shots eased between integer stops. For rotation around Q use a relative transform with quaternion R and translation Q − R(Q). All rotation channels below are Unreal degrees. Movement is independent of the action rails.

* All four _trigger parts pitch −12° × pull about (2.5,0,.5). The physical trigger is 116 triangles, 7,923–7,947 bytes, smaller than a service frame. Match an exact lamp color per family before routing through the finish shader. The older two-channel color threshold misses the new lamps. Trim stock includes bronze #C38140 and bright steel #CEDEE7.
* bobbin_spindle rolls 90° × c at (48,0,2.5), advancing once per burst round. bobbin_shuttle travels −4.8p in X. Peak secondary motion in two frames and settle by four.
* ratchet_pump travels −6.4p in X with the wrist. Rise over frames one through five, hold for one, ease down through twelve. ratchet_cam rolls 180° × c at (49,0,2.5). Preserve the current mode between shots.
* accord_belt shifts +2.2p in Z. Hide during magazine disappearance. accord_roller rolls 60° × c at (12.25,−5,1). accord_cover pitches −50° × Dip at (20.25,0,5). Negative pitch lifts the rear of the cover. The offset from the first study clears the coupler.
* shrike_fin_l and shrike_fin_r yaw −34° × p and +34° × p at (18,−3,2.5) and (18,3,2.5). shrike_rocket is in projectile coordinates with its center at (21,0,2.5) when loaded, unit scale. Its local X limits are −11..12, radius below 2.5 cm, 252 triangles. The #FF2951 lamp can be recolored independently. Hide the chambered round on flight handoff. The Blender firing study shows the round leaving the barrel and rearming.

### Seats

BrassSeats.patch against Lodestar/Runtime extends Art/PrismSeat.py and Source/Flux/PrismSeats.inl only. Rows 48..51 store these four sets, retaining 39..43 for the five original frames. The runtime owner must map model to row and increase the count separately. The fixed rail mounts at (11,0,11) over Z 7.28, side at (5,−4.7,2.55) over Y −4.081, unit scales. The generated table verifies actual support, bolt travel, translating mechanisms and 20 nonzero positions per hinged part. Blender additionally checks all eight module meshes, fourteen badges and hands/sleeves at 31 travel samples per weapon.

## Tests and reproduction

The scripts need the original Highline Python utilities and character, glove and Prismforge models. Use Python 3 with numpy and Pillow for CPU studies. Run the following in the project folder, substituting the installed Blender 5.3 CLI path.

~~~text
python -B Art/Brassline.py
python -B Art/PrismSeat.py
python -B Art/BrasslineQA.py
python -B Art/BrasslineStudy.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/BrasslineCheck.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/BrasslineStudio.py -- --render --proof
blender -b --factory-startup -t 1 Art/Brassline.blend --python-exit-code 1 -P Art/BrasslineStudio.py -- --verify --render --detail
python -B Art/BrasslineStudy.py --proof
python -B Art/BrasslineStudy.py --detail
~~~

Repeat BrasslineQA.py and BrasslineCheck.py with --medic, --arcane and --highline individually for alternative hands. Pass flags to Blender after --. The default is Gunner. The checks audit contact and grip exchange, rather than simulating compliant glove fabric. Minor compression at the grip is intentional. The geometry checks require closed, outward winding, one connected group per component, no overlapping dissimilar coplanar panels and preview parity. The iron ray has 0.445 cm minimum radial clearance. Each open muzzle passes 360 probes over the last 6.6 cm. Reopening the eight scenes verified every triangle against exported coordinates and sRGB, plus 8,112 motion transforms.

BrasslineBoard.png combines hero renders and sight crops. BrasslineDetails.png gives a closer view of the four actions. BrasslineCrops.png checks installed modules and BrasslineMotion.png shows hand transfer. These are Blender and offline projections. Unreal integration is separate.

