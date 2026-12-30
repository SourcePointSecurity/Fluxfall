# Afterstorm receivers

Four contemporary Fluxfall weapons share a glove, badge and attachment standard. Each uses its own machined front end, cartridge feed, barrel group and mechanical indicator. Thirty-two blueprints use the four bodies. Each family offers four mechanical trims, with a second set of higher-level stat curves reusing the same trims.

![Receiver studies](AfterstormReceivers.jpg)

| Family | Gun IDs | Model | Seat | Muzzle X (cm) | Assembly triangles | Sections |
| --- | --- | --- | --- | --- | --- | --- |
| Mainspring | 448–455 | 53 | 58 | 53.8 | 18,690 | 40 |
| Turnstile | 456–463 | 54 | 59 | 35.6 | 19,876 | 37 |
| Crosstie | 464–471 | 55 | 60 | 90.6 | 22,200 | 42 |
| Palisade | 472–479 | 56 | 61 | 68.2 | 20,340 | 39 |

Counts include the separate iron sights in each complete assembly. Hands, sight replacements, operator pins and cosmetic modules have their own costs. The four complete receivers and their assembled preview copies occupy 11,530,884 bytes of ASCII triangle data. The game creates no new procedural components per shot for the moving hardware.

## How to read the four actions

**Mainspring** carries a torquemeter behind a persimmon fairing. Move sideways relative to the camera to raise the needle. A pair of counter-sliding toothed bars spins the gear. Full charge improves the firing cycle. Freewheel holds the charge, Rateline changes the firing cadence, Clutch winds faster and Slipstream favors grouping. The fill responds to actual movement, so holding the stick against an immovable surface does not charge it by itself.

**Turnstile** has a six-station revolving magazine with a second indexing witness on the rear cover. A knurled hammer and a guided counterweight move in opposite directions. Fire from the hip for a fast fan or aim for controlled individual shots. A bright chamber signals the bonus round. The inserted magazine keeps the cylinder fed. Hot Six, Outdraw, Counterweight and Last Word specialize in the sixth shot, hip fan, focused damage and magazine finisher respectively.

**Crosstie** has two spring rails. One side starts to move before the other. The witness sweeps the three segments of the rear dial while a weighted side lever folds. Aligned shots can pass through up to three different enemies. Stable contacts are sampled before applying any damage, with a fresh visibility and panel test for every continuation. Full Rail reduces falloff, Line Drive shortens the cycle, Cold Bore favors a full magazine and Dead Straight rewards a full aim.

**Palisade** rotates the three physical bores through 90 degrees, synchronized with a three-light indicator on the butt. At the hip a nine-ray volley spreads horizontally. As the view centers, the fan turns into a vertical column. Barrage tightens the inner pairs, Keel concentrates the column, Flare emphasizes the hip blast and Fold rewards changing the fan orientation.

## Scene and coordinates

Open **AfterstormReceivers.blend** in Blender 5.3. Each model has a Bench scene with Quarter, Rear, Muzzle and Magazine cameras, plus a Field scene with the Player eye, two sleeves, a moving trigger finger, deployed optic and operator pin. View the action at 30 fps from frame 1 to 180. Useful marks include 12 for firing, 57 for steady aim, 65 for the aimed stroke, 121 for withdrawing the magazine and 142 for insertion. The studio render uses the default Gunner gauntlets and fixed softboxes. It does not simulate every game material, recoil filter or HUD overlay.

![Field studies](AfterstormField.jpg)

Lengths are centimeters. In the game +X is forward, +Y right and +Z up. The Blender root reflects Y for display. The exported local coordinates have no reflection baked into them. All parts except the trigger use the magazine or firing motion sampled from the C++ math. The trigger follows the right index finger. Reload anchor transforms are compared with their independent Python equivalents before use. The hand motion in the master previews a representative grip and recoil cycle.

- Each lower-case model name has a `_frame`, `_mag`, `_action`, `_rotor`, `_pawl_l`, `_pawl_r`, `_trigger`, `_cam` and `_iron` export. The `_preview` export is their ordered concatenation in the at-rest pose. Each file has extension `.tri`. If required components fail to bind, the view falls back to that assembled model.
- The six vector slots map to rotor, left pawl, right pawl, trigger, cam and iron in that order. Some names describe their role in the common socket table. For example the Turnstile hammer uses the right pawl slot.
- The shared pin uses (0, −3.15, 0). Classic sight axis Y=0, Z=11. Muzzle Y=0, Z=2.5. Palisade adds Y=±3.117 and rolls the offset with the barrel. Native optic center heights are 15.10, 13.85, 16.90 and 15.10, corrected in the first-person transform. The center aim ray remains camera-based.
- Existing rail accessories use the actual optic table. Family indices differ from the seat indices because seats 39–43 still hold the original service receivers. Do not renumber prior entries.
- The common right palm pivot is (−6, 4, −9). The default support anchor is (32, −8.415, −4.86) with (8.42, −5.18, −11.98) for magazine contact. Turnstile uses a paired grip at (−5.88, −7.18, −7.93) and loads at (−4.8, −5.68, −15.31).
- Native poses live in `Source/Flux/AfterstormCycle.h`. The frame solver guarantees one stroke sample on a shot even at low frame rate. Long frames may cover multiple rounds, represented by one visible action stroke.

## Authoring and regeneration

Use a writable source checkout with the existing Aurora, Highline, Oculus and related scripts and game meshes. Work on a copy when trying alternatives. The generator rewrites these forty models and the Blender builder replaces this single project. Manual edits in the Blender file are not automatically synchronized into the generator. Preserve edits in a separately named file or fold them back into AfterstormStudio.py.

Run from the project root with Python 3.10+, NumPy, Pillow and Blender 5.3. The motion probe uses MSVC 2022 Build Tools and writes only temporary native files below Saved/AfterstormProbe plus the compressed replay in Art. Replaying the supplied samples requires no compiler. The raycast test requires a C++17 compiler.

```powershell
$blender = "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"
python -B Art/AfterstormStudio.py
.\Art\AfterstormProbe.cmd
python -B Art/AfterstormQA.py
python -B Art/AfterstormProjection.py
python -B Art/AfterstormRaycast.py
& $blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/AfterstormClear.py -- --cosmetic
& $blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/AfterstormGallery.py
& $blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/AfterstormGallery.py -- --verify
& $blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/AfterstormGallery.py -- --render --sheet --Quarter --Rear --Muzzle --Hip --Aim --Load
python -B Art/AfterstormPlates.py
```

Pass `--swift` to AfterstormClear for a smaller control set. Add one of `--medic`, `--arcane`, `--lens` or `--highline` to check a different glove set. Full contact tests use the serialized receiver facets, separate trigger and actor pin meshes. Soft glove contact at the fixed grip, trigger, support, or magazine is expected. They use triangle intersections, so they cannot detect total containment of one closed solid inside another. Projection tests sample vertices in weapon space at seven viewport ratios and both powers. The UI study checks the ammo-card location, while the actual canvas and FOV are checked in engine.

If a silhouette changes, regenerate pickup reliefs with `python -B Art/Intaglio.py --write` and review the diff before rebuilding. Recheck Assay's texture atlas with the normal project material workflow. Magnification, sight alignment, holster seats, couplers, plate positions and contact probes are independent. Aligning a single lens does not guarantee the rest of the attachment set is clear.

## Unreal checks

Use the non-shipping `Flux.Afterstorm.Receivers` automation test for the four bodies. To check presentation, use the project trial harness with `-FluxTrial -FluxAfterstormGuns -RenderOffscreen -FluxShots`. Repeat with `-ClassicSights` for the iron-sight path. The suffixes are Ready, Aim, Boost, Cycle, Exchange and Seat on each family name. The prefix is Storm or StormIron. Expect 24 shots per run. The fixture operates on the disposable Proofroom loaner. It checks physical sight alignment, both zoom settings, trigger travel, the three-target rail lane, magazine contact, stock loading and clean release of the attachments on switching away.
