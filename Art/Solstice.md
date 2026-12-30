# Solstice • Kora and Vale

![Flight deck and action studies](SolsticeBoard.png)

Kora wears a segmented lacquer shell, ceremonial split horns, braided high knot and flared plates moving with the thigh. Her crescent guard, wrist badge and lamellar lacing share a curved silhouette. The [Met's armor catalogue](https://www.metmuseum.org/art/collection/search/25587) informed choices of contrasting finishes and crest placement. Vale's offset glass eye sits under a graduated surveying arc. His paired stone arches, ventilated shoulders and relief marks continue into his constructor stone. The [Science Museum Group theodolite](https://collection.sciencemuseumgroup.org.uk/objects/co2248/altazimuth-theodolite-1775-1785) informed the two-axis sight. All geometry is original. The shared chassis uses Afterimage's socket, armored torso, boot and menu stand construction conventions.

## Integration

Apply Solstice.patch to the project root once. The patch includes SolsticeMotion.inl, AfterimageRig.h and .cpp, the FlightDeckTest extension, and Field.cpp edits for two badge names and the exact lamps used by Shape. Source/Flux here is an alternative staging view. Copy all 45 Content/Models files and both Content/Portraits PNGs. Use with Accord and Helio. All six patch orders were tested against the frozen Solstice baseline. The 27 changed files had identical hashes for every order.

- Operator 14 uses deck_kora, kora_stand, 17 kora_* figure pieces, kora.tri receiver pin and Kora.png. Visible figure 18,664 triangles, deck 15,656.
- Operator 15 uses deck_vale, vale_stand, 17 vale_* figure pieces, vale.tri receiver pin and Vale.png. Visible figure 16,584 triangles, deck 14,120.
- Both heads mount on the shared Drive slot. Eleven parts plus a static pedestal form each deck preview. The glove palms, knuckle plates, thumb hinges and finger segments are part of the articulated wrists. During normal play the existing first-person hand poses continue to receive the selected Crew color, preserving all firearm contacts. The three combat pieces for Vale and two for Kora are driven independently in Helio.
- Operator lamp colors #FED05B and #62FFE0 are isolated from painted accessories. The props use the single #FF355C mask loaded by Carillon::Load. Kora's two combat meshes are sunsteel_shard and sunsteel_knot. Vale uses waystone_base, waystone_bloom and waystone_fin.
- Run the existing developer-only FlightDeckTest with -FluxTrial -FluxDeck -RenderOffscreen -FluxShots in the integrated build. Expect 16 operators and 18 views, including DeckKora, DeckVale, DeckDetail and DeckDeployed. It checks the loaded component count, index, pose motion and valid orientations, and the original cleanup path. Unreal was not launched for the offline checks.

## Rig and controls

Open Solstice.blend and select either character's Flight Deck, Pursuit or Discharge scene. The Hardware scene contains the receiver pins and combat props. Characters have named geometry groups, local pivots and editable keyframes, with one repeated frame following each 50 fps cycle. The stand is deliberately omitted in the run and cast scenes. The Blender studio light, bevel and material roughness variation are render treatments. Runtime appearance uses the native swatches and game materials.

Use Afterimage::Mesh(Pilot,Joint) and Afterimage::Pose(Pilot,Move,Seconds,Out) with 18 output transforms. Follow the existing joint enum exactly. Out transforms are composed in actor space, with +X forward, +Y right, +Z up, in centimeters. Transform through the owning root once. The cast and sprint use a floor reference with compensated ankle and two-link knee solve. The deck uses the collar as its origin. Echo and Ferris keep their original motion table. Kora's back panels carry the streamers and Vale's carry the linked pillars. The left wrist is the parent of the suspended device. Setting the presentation motion option to zero holds the initial pose.

|Clip|Duration|Packed keys per joint|Direction|
|---|---|---|---|
|Deck|4.80 s|48|Look toward left hand, open the back panels and elevate the device, return to neutral|
|Run|0.68 s|32|Opposite arm swing against each stride, weight shift, Kora streamers lifted|
|Cast|1.20 s|30|Compress at 30%, turn into guard or project a prism at 40%, ease into stance|

## Offline checks

The disk audit verified 39,568 triangles, 3,960 quantized joint keys, palette, winding and exact model names. The reopened Blender master agreed within 0.000048 cm on measured socket points. The 48-sample pass on each clip found no gaps between the linked joints or overlaps between the floating prop and body. It separately checks head, forearms and hands against six armor plates in menu mode. The projected bounds sweep covers 4:3, 16:9 and 21:9, 36 yaw angles, two pitches and 48 gesture samples per operator. The lowest boot corner over the cast sweep reached −0.125 cm at worst under sampled quaternion interpolation. At 1280 logical width the rendered menu pair remained between X661 and X1197 and between Y117 and Y520.

Badge BVH contact passed all 104 new operator-frame combinations, including Diadem where vertex-only containment misses both pins but edges do intersect. Sunsteel's conservative central half-width at 1280 pixels exceeds 111 px over 16,362 FOV and fold cases. Ground-stone tests covered 7,965 combinations of blade pitch, azimuth and bloom height. Pitches from −26° through −4° stay below radius 62.09 cm and avoid the raised bloom. The maximum includes all three fins. No measurement accounts for engine-only particles or scene occluders.

## Reproduction

Run at staging root or in a project with Highline support scripts and the original receiver and plate meshes. The Blender master and outputs will be regenerated. Preserve manual changes before running. Python requires SciPy, NumPy and Pillow. Use a single CPU thread for the renders.

~~~text
python -B Art/Solstice.py
python -B Art/SolsticeMotion.py
python -B Art/SolsticePacked.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/SolsticeContact.py -- --strict
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/SolsticeRig.py -- --full --strict
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/SolsticePins.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/SolsticeProps.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/SolsticeStudio.py -- --render
python -B Art/SolsticeBoard.py
python -B Art/SolsticeStudy.py
python -B Art/SolsticeQA.py --icons --pins
~~~

The optional staging scripts SolsticePatch.py and SolsticeMerge.py require the frozen baseline and both sibling patches. They are not required for model authoring or playback.

