# Proofroom • Kestrel K07 and Courier P9

Two original first-person receiver kits, additive to the original Highline assets. Both keep the same trigger/grip geometry, crew pin, muzzle position and ADS axis at local Y=0, Z=11. Coordinates use centimeters, X forward and Z up. Blender mirrors Y for its camera convention, with corresponding polygon reversal. The gameplay export uses native UE coordinates and winding.

|Model|Frame triangles / colors|Action|Magazine|Combined|Motion along local X|Muzzle|
|---|---:|---:|---:|---:|---:|---|
|0 kestrel|14,540 / 10|820 / 8|1,388 / 7|16,748|−3.80 cm|61,0,2.5|
|1 courier|7,204 / 11|3,296 / 10|integrated grip|10,500|−3.16 cm|24,0,2.5|

Original Highline frames contained 5,116 and 2,416 triangles. Only the active firearm or the armory's assembled preview requires this geometry. The Kestrel uses an open sight hood, offset focus dial, independent thumb spur, two sliding carriages and a reworked box magazine. The Courier has a separate moving upper with rear sight dots, illuminated front sight, plate stamp and ejector. Mechanical stops keep the slide above the badge. The pistol retains the existing hand-only reload. Its slide stays open when empty, easing shut at 73–90% of reload. Tactical reloads on both use a sinusoidal stroke from 65–90%. Shot motion uses clamped Kick. Model selection, input, reload pose, gun stats, progression and saved IDs remain unchanged.

## Staging and integration

Copy all seven new files under Content/Models into the project at the same relative location and apply Receiver.patch against the Drift runtime or its descendants. ReceiverPatch.py only emits the diff under staging. Run git apply --check first. The older 26-family baseline predates VectorRig and needs the intervening runtime integration. No existing model names are replaced.

Enamel::Model drives active asset selection through VectorRig::Asset, the armory preview and the SurfaceFinish family lookup. The existing action component takes the same finish. HeroReady performs a one-time size check for each kit and requires preview bytes equal the sum of visible parts. An incomplete family falls back independently. This check catches missing and truncated parts, but cannot detect same-length corruption. Use -ClassicReceivers at launch to compare the prior models. No extra material assets, dynamic lights, mesh builds per tick or position updates for other weapon families.

## Editing and verification

Receiver.blend includes two animated cameras with editable material slots, named vertex groups, decomposed moving parts and the Highline glove/crew pin fixtures. Kestrel uses frames 1–102 and Courier 103–204. Relative frame 1 shows hip, 13 ADS, 17 recoil, 41 reload, 79 sprint, 90 casting, 100–102 inspection. Scrub in camera view. The scripted demo uses a representative tactical reload and casting pose, the current live Highline reload lift/rotation and magazine path, and zero bank/strafe noise.

From this Art folder with the base project assets and Art/HighlineCheck.py present, regenerate with the following commands. The procedural source is authoritative for the gameplay triangles and the editable study scene. Save manual Blender edits separately before rebuilding.

```
python -B Receiver.py
python -B ReceiverQA.py
python -B ReceiverFinish.py
python -B ReceiverStudy.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P ReceiverStudio.py
blender -b Receiver.blend -t 1 --python-exit-code 1 -P ReceiverSceneQA.py
```

- Reimport passed paired directed edges, nonzero face area, duplicate detection, positive aggregate volume, muzzle X bound and byte-exact preview recombination. Sampled moving action vertices at 21 positions, with zero detected interior beyond the 0.1 cm signed X-ray tolerance, including the adjusted Kestrel bolt guides. Hand geometry allows slight overlap at contact. Kestrel vertical glove changed from 3.2% to 3.3% interior points. Pistol support remains at 1.0%. Trigger 1.5% and right hand 0.1% unchanged. Across 101 reload samples the maximum sparse load-glove interior rate was 1.8% for rifle and 0% for pistol. These samples do not prove universal clearance.
- The centered ADS ray and 60 rays around a 1 cm ring were clear in each frame and action mesh. Blender 5.3.1 background reopen passed 1,193 and 1,098 camera/part checks across all 204 frames. Max normalized projection error scaled to 1,920 px was under 0.0005 px. Reference guidance on [horizontal camera framing](https://docs.blender.org/manual/en/latest/render/cameras.html) and [highlight-catching bevels](https://docs.blender.org/manual/en/4.0/modeling/meshes/editing/edge/bevel.html) informed the camera study and support edges.
- Compare PNGs show the prior kit on the left and revision on the right. Rows show 94° hip, 68° ADS and 80° armory camera. Motion PNGs show recoil, two reload phases and casting. ReceiverFinishes.png shows factory, Alpine digital, Redline and Tidal glass in order with base tint only. The masks were tested for all twelve swatches. The PNGs are CPU projections of the exported triangles with simple study lighting. They omit Unreal's surface texture, skin patterns, post-processing, HUD and actual environment lighting.
- The patch passed a dry run against Saved/Drift/Runtime. No Unreal build, game launch or live project edits were performed for this kit. Verify both kits in Unreal including empty pistol slide lock, skinned inspection and the classic fallback during integration.
