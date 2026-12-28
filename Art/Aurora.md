# Aurora mechanical studies

Six receiver families use the same right palm, index and badge as Brassline. All dimensions below are in the model's local centimeters, with X increasing out of the muzzle, Y to the right and Z upward. The shared hand heel is at (−6,4,−9), trigger hand at (7,−.55,3.2) and operator pin at (0,−3.15,0). The visible metal trigger pivots at (2.5,0,.5) by up to −12°. Its movement is coupled to the firing finger.

| Model | Muzzle X | Sight | Main movement | Triangles / color sections with irons |
|---|---:|---|---|---|
| 47 Fanlight | 68 | Zenith | Split limbs close over the glass carrier, then unfold on release | 21800 / 42 |
| 48 Tapper | 64 | Quay | Fore-end and support glove slide together on dual rods. A pressure meter shows the follow-up window | 21616 / 37 |
| 49 Stoker | 61 | Quay | Fluted induction sleeve and twin heat baffles vent as the beam builds | 23104 / 37 |
| 50 Longspur | 79 | Zenith | Rifle lever drives a hammer and visible tray, with the round hidden when empty | 21152 / 36 |
| 51 Cicada | 74 | Beacon | Tape indexes through a rotary driver, hidden when the cassette leaves | 22680 / 36 |
| 52 Tine | 32 | Quay | Two independent fork rails answer the paired burst over a compact receiver | 16532 / 40 |

Every tip has Y=0 and Z=2.5. The normal support uses (32,−8.415,−4.86). Tapper starts at (32,−8.51,−5.495) and follows the pump up to 6.4 cm rearward. Tine cups the firing hand at (−5.88,−7.18,−7.93). The classic sight axis is at Y=0 Z=11. The side module sits at (5,−4.7,2.55). Retain its relief for the sliding parts. The classic and modern sights are mutually exclusive.

### Expedition variants

Sunspoke 407 adds a rotating celadon shutter to Fanlight (23560 triangles / 45 sections). Counterflow 423 adds a second reverse helix to Stoker (25488 / 40). Lockwing 439 opens a pair of enamel fins on Cicada (23912 / 44). Their dedicated previews retain the moving pieces in a readable resting pose. All totals exclude the hands, pin, attachments and replacement glass. Surface roles follow the base game finish swatches. Exposed bronze is #C48243. The receiver lamp colors in AuroraForge.py are functional masks, so avoid approximating or merging them.

### Rebuild in a working copy

Use Python 3 with Pillow, Blender 5.3 with bundled NumPy, and the other Fluxfall hand, optic, pin, Highline and Prism sources. Keep Art, Source/Flux and Content/Models as siblings. Run from the project folder. The procedural source generates the parts and previews. The Blender master is an editable animated reconstruction of that export. Blender edits alone do not feed back into the procedural source.

1. Run `python -B Art/AuroraForge.py` to regenerate 51 rigid meshes and 9 assembled previews. Run `python -B Art/AuroraQA.py --test` to check their serialized triangles.
2. After changes to AuroraMotion.h, run `Art\AuroraProbe.cmd` from a Windows machine with VS 2022 Build Tools and Python. The standalone solver writes AuroraSamples.z. Keep this compressed fixture for machines without MSVC. The raw text, object and executable are temporary.
3. In the following commands substitute the path to Blender for `blender`. Run `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/AuroraStage.py` to rebuild and reopen AuroraFoundry.blend. Append `-- --verify` to check an existing master without regenerating it. The twelve scenes pair a bench study with a first-person study, animated at 30 fps for six seconds. They show hip, aim, release, recoil, exchange and return to ready.
4. Substitute AuroraMotion.py, AuroraClear.py, AuroraReach.py and AuroraFraming.py for AuroraStage.py in separate Blender invocations. The first checks moving topology. The second compares real blade, palm, trigger, plate and optic surfaces. The third samples the exchange path. The fourth measures sight lines and projected visibility. Glove variants accept `-- --medic`, `-- --arcane`, the additional switch `--lens`, or `-- --highline`.
5. To render the hero views append `-- --render --Bench --Detail` to the AuroraStage.py invocation. For the game camera study append `-- --render --Hip --Aim --Load --small`. Restrict either set to one family with a switch such as `--fanlight`. Then run `python -B Art/AuroraReview.py` to assemble the contact sheets.

The Blender studies use studio lighting and glove approximations. They do not reproduce Unreal's live surface shaders, particles, shake or player-selected colors. A rigid overlap probe treats upholstered joints and the grasped handle as contact. It cannot prove every continuous pose or every view is free of clipping.
