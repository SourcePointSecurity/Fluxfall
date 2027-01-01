# Fluxfall 1.0 art source guide

Start in the extracted source project, beside Flux.uproject. Open a .blend in Art to inspect a model, its material slots and any authored animation. The game reads the exported meshes in Content/Models. Editing a Blender scene alone does not update the game.

## Find an asset

The studio files below live beside this guide. For families with a matching Markdown guide, start there for part names, pivots and authoring commands. Some historic guides mention internal staging folders that are unnecessary for play.

| Subject | Blender scene | What to look for |
|---|---|---|
| First-person kit | [Argent](Argent.md), Lens.blend, Highline.blend | Gloves, wrist meter, charm socket and finger motions. Argent.blend has a portrait scene, three animated weapon studies and a hidden spare-pose collection. |
| Starter weapons | Receiver.blend, [Ironwork](Ironwork.md) | Kestrel rifle and Courier pistol, then Reed, Ox and Kite mechanisms. Earlier silhouettes remain in Arsenal.blend. |
| Later weapons | Breakline.blend, Vector.blend, Kiln.blend, Nightglass.blend, [Lodestar](Lodestar.md), [Brassline](Brassline.md) | Inspect frame, magazine, actions, projectile and preview separately. Several inventory entries use the same mesh family. |
| Equipment | [Prismforge](Prismforge.md), Regalia.blend, Tailor.blend | Sight and side adapters, armor, icons and fittings. |
| First-person reload | Courier.blend | Charge cassette, guide rails and pivot. Reopen with CourierReopen.py. |
| Operator motion | [Portraits](Portraits/README.md) | Twelve six-part rigs and the 60 actions shared by the selection and fitting previews. |
| Approach and interiors | [Horizon](Horizon.md), [Concourse](Concourse.md) | The four plaza sets, shop faces, door details and socket checks. |
| Campaign cache | [Heirloom](Heirloom.md) | Clasp travel, iris, raised seal and distance proxy. |
| Menu art | [Cover study](Showcase/Showcase.md) | The Echo rig, banner and opening splash. |
| Operator selection | FlightDeck.blend, Operators.blend, Outriders.blend, Starfall.blend | Display poses, portraits and operator badges. |
| Full characters | [Afterimage](Afterimage.md), [Solstice](Solstice.md) | Echo and Ferris, then Kora and Vale. Inspect head, arm, armor and prop pivots while scrubbing the timeline. |
| Enemies | Sightline.blend, Slipstream.blend, Battalion.blend, Wildhunt.blend | Ground, flying and specialist rigs with distance variants. |
| District elites | VanguardElites.blend | Loom, Kilnback, Haven and Zenith. Vanguard.blend is the earlier enemy set. |
| Wardens | Orrery.blend, Carillon.blend, Rootwake.blend, Maelstrom.blend | Multi-part bosses and mechanical tells. Also inspect the older single-boss files for legacy silhouettes. |
| Spells and summons | Arcanum.blend, Fathom.blend, Focus.blend, Moonwell.blend, Crown.blend | Hand projections, ritual charms, companions, wave and orbiting blades. |
| District architecture | Galleria.blend, Drift.blend, Undertow.blend, Longreach.blend, Whitecap.blend | Repeated building modules and landmarks. |
| Moving landmarks | Transit.blend, Railhead.blend, Skyvault.blend, [Cistern](Cistern.md) | Inspect assemblies from both floor and balcony height. Cistern.blend includes two linked lighting studies. |
| Range and guidance | Proofroom.blend, Breadcrumb.blend | Training mechanisms, entrances and direction markers. |

## Revise a model

1. Make a working copy of the source tree. Keep Art, Source and Content together. Use Blender 5.3.1 for the recorded authoring workflow. Standalone geometry and study tools use Python 3.10 or newer. Some checks also import Pillow and NumPy. Install SciPy to run the lacquer texture test in `Rounds/CheckStudio.py`. Scripts importing bpy or mathutils run inside Blender.
2. Identify the in-game family before editing. Look up the model name in [Finish.h](../Source/Flux/Finish.h), grip anchors in [HandRig.cpp](../Source/Flux/HandRig.cpp) and a corresponding part in Content/Models. A portrait in Content/Portraits or a weapon preview can be an independent export. Preserve spelling and case, including suffixes.
3. Scrub the original clip. Record the part origin, axes, scale and the contact with its parent. Most gameplay models use centimeters with +X forward and +Z up. Each moving part can have its own local coordinates. Check the family guide before applying transforms or mirroring. Test both first-person and inspection views.
4. For repeatable changes, edit the family geometry generator. Native .tri files contain one triangle per line. Three integer sRGB channels precede nine position coordinates. Winding and reserved colors matter. For example, Argent uses exact crew and signal colors while Cistern distinguishes a static lamp from a controllable lamp. The loader constructs material sections and UVs. Keep a backup of manual Blender changes before regenerating any scene.
5. Regenerate in the working copy, then compare the changed files. Check available LODs, fitted modules, reload seats, the sight axis, idle and attack poses, and the left-handed mirror. Update any standalone icon or preview, then recook the game assets. Inspect a fresh package before release.

### Example using the gloves

These commands run from the project root. The generator replaces the exported glove family. The studio command without --verify rebuilds Argent.blend from the generated design. Use the verification command alone to compare an existing scene with its exports.

~~~powershell
python -B Art/Argent.py
python -B Art/ArgentQA.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/ArgentCheck.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/ArgentContacts.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/ArgentStudio.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/ArgentStudio.py -- --verify
~~~

The animation in Blender is a study. Gameplay drives piece transforms through C++. Software projections and CPU renders do not show final in-game lighting, depth compression, controller input or atmospheric effects. Use the non-shipping trial described in [Argent.md](Argent.md) for those checks.

## Check a distribution

[AuditAssets.py](AuditAssets.py) is a read-only inventory check using the Python standard library. The first command checks the extracted source. The second compares source assets with the Windows staging manifest. Substitute the actual paths. Either the source tree or a source ZIP can be used. The package may be a Windows directory, ZIP or the Manifest_UFSFiles_Win64.txt file.

~~~powershell
python -B Art/AuditAssets.py . --launch
python -B Art/AuditAssets.py . --launch --package ../Windows
~~~

Use --full for every model row and a source ZIP CRC check. The default samples the first nonempty triangle per file. The 1.0 check requires selected reference scenes, portraits, material assets and complete Argent, Brassline and Cistern mesh families. It reports any staged path mismatch for the project's models, portraits, PCM effects and Finish assets, including case differences. It does not unpack the game archive, verify shader compilation, validate licensing, or establish that a material or asset is visible in play. A clean-machine launch and visual inspection remain necessary.

## Check the final models

Run `python -B Rounds/CheckStudio.py --blender` from the source folder. This rebuilds the socket table and a 120 Hz motion trace in a temporary folder. It reopens the portrait, Courier and Horizon scenes without running embedded scripts. An ear for timing helps too. Compare each latch, glowing tell and impact with the animation in the packaged game.

The 4K coating combines surface direction, microtexture and roughness in one shared linear map. The model exports still supply the paint colors. The game uses the fine weave on Argent gloves and lower-frequency detail on architectural surfaces. See [Studio](../Rounds/Studio.md) for the material comparisons.
