# Foxfire and Peal

Rill is a courier in a red flight jacket. The short porcelain muzzle holds a pickup, three air filters and a small tracking lamp. Articulated ear housings frame a smoke glass visor. The dispatch reel and belt buckle carry the same split fox insignia. A two-section tail swings behind the shoulder to keep the silhouette readable from the front. A runner label, sprung shoes and independent counterweight arm complete the full figure.

Orris carries the tools of a bellmaker. The split prongs above the cowl frame a sympathetic gem. Tuned tubes, suspended brass chimes and the rank of pipes over the jaw echo the hand bell floating over the left palm. The collar, struck chain, hem and patinated violet apron use the same metalwork as the bell. The deck pose has a slower second lift and the running pose uses short grounded steps.

## Editing the characters

Start in Firefly.blend. Select either operator's Flight Deck, Pursuit or Discharge scene for the turn, run or cast. The weapon pins have a separate scene. Each object is grouped by moving joint. Vertex groups identify pieces such as the muzzle, yoke and crown bands. Frame 1 remains a useful static pose for reduced motion. Flight Deck uses the head, arms, rear equipment and prop above a separate display stand. Both action clips replace the stand with the waist, thighs, shins and feet.

The reusable authoring scripts in Art generate both the editable Blender project and the exports. Edit those sources to propagate a change into both. Running the scene generator replaces Firefly.blend. Save hand edits to a different file first. No external artwork, font, add-on, texture file or linked mesh is needed. The primitive helpers, glove construction and scene builder adapt our earlier Furnace tools.

From a project root containing Source/Flux, Art and Content/Models, run the following commands. Python 3.11 with NumPy and Pillow and Blender 5.3 with its bundled Python are sufficient.

```text
python -B Art/FireflyFigures.py
python -B Art/FireflyMotion.py
python -B Art/FireflyPacked.py
python -B Art/FireflyFrame.py
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/FireflyRig.py -- --full --strict
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/FireflyStudio.py -- --render
python -B Art/FireflyGallery.py
```

FireflyRig needs the six original plate meshes and checks the optional cuirass against both animated busts. FireflyStudio saves, reopens and compares joint transforms with the same quantized local keys used by the engine. Add --study for quick frames or --reuse to check a saved file before rendering. Omit --render to run the geometry and animation stages without making cards. The studio rendering uses procedural variation in roughness, bevel shading, colored rim lights and a transparent background. Runtime materials use sRGB swatches and geometric trim. The two 1008 × 1152 RGBA portraits belong in Content/Portraits. FireflyGallery is a source proof sheet only.

## Motion and mesh contracts

The coordinate system uses centimeters with +X forward and Z up. FireflyMotion.inl has 18 local tracks in Afterimage order. It stores a signed-short position in hundredths of a centimeter and a unit quaternion in signed normalized shorts. The pose evaluator uses shortest-path normalized interpolation, with a continuous loop from the final key to the first. The three clips have 60, 42 and 44 samples respectively and durations of 4.8, 0.84 and 1.32 seconds. Both legs use the boot's lowest tread point to solve the ankle height before knee flex. Rill has a deliberate airborne running interval. Both planted casts remain within 0.11 cm of the ground in the sampled sweep.

Each character uses one deck torso, 17 matching parts, a stand and a pin. The deck names are deck_rill and deck_orris. The stand and all moving names use the lowercase operator prefix. Plain rill and orris are the receiver pins. Rill's second ribbon segment follows the first tip at (-14,38,16) in local centimeters. Both panel tracks are still parented to the torso, with that secondary attachment baked into the second track. Orris uses the two tracks for separate chime banks. Device follows HandL and has its own counterrotation. Keep the body's origin and head and hand sockets stable if changing volumes. The two signal swatches are #FF7165 and #FFE09A. The associated hero accent colors are #FF5359 and #B28BFF.
