# Argent • articulated first-person gloves

The editable Blender 5.3.1 master contains a portrait scene, three 156-frame animation studies, and hidden spare grip meshes with the same pivots as the runtime. The poses reuse the Lens anatomy and Ironwork socket data. New work includes the folded wrist insulation, ferrules, slit-lit knuckles, split trigger pads, middle and ring flexion, grip ribs and animated rack behind the needle. No outside character assets were imported.

## Installation

Apply Argent.patch to the LF Cistern Base source. Copy 66 argent_*.tri files from Content/Models. Preserve the earlier Lens and original hands. The game uses the 17 existing HandParts plus six hidden-by-default articulated children in ArgentParts. No save or controller mapping changes. Missing equipment falls back per specialization. Use -ClassicArgent for Lens or -ClassicGloves for the original mesh family. The Courier, Revolver, Hailstone and Diadem use corrected presentation sockets on all tiers.

M_Argent at /Game/Finish/M_Argent accepts Color in linear values and scalar Metal, Weave, Roughness and Strength. One UV tile spans 25 cm. Default paint remains available without this material. Trim #30B29B and signal #5AE2FF stay on the shared crew and Lens lights.

## Checks

From the project root run Python with -B on Art/Argent.py for export, ArgentQA.py for readback and pose tests, and ArgentFit.py for Ironwork view studies. Use Blender in background mode with -t 2 --python-exit-code 1 -P Art/ArgentStudio.py -- --render to regenerate and verify the master. Use -- --verify to check an existing master. ArgentContacts.py and ArgentCheck.py run via Blender in background mode with the same thread limit. These rely on the project's existing Ironwork and Highline Python helpers. The staged checks use Crown and Brassline from Saved where needed and otherwise use deployed assets.

The contact probe checks grip, trigger and load positions on the 47 families at rest, including the paired pistol's distinct right-hand geometry. It records contact intersections and excludes the unrelated Vector station called vector_pump. At the refined wrist pass it found 417 seated grip/load contacts, 423 connected trigger poses, 63 charge slider and 189 finger poses. The Ironwork tests sampled 101 reload positions per family and specialization, three casting poses, mirrored Duet, meter attachment and six focus meshes. Minimum radial clearance sampled during those reloads was 4.96 cm at 50 cm. This is a probe of selected poses, not a guarantee against interpenetration during every transition. Subsequent ornamental wrist shroud and dial engraving changes were checked in the final Blender reopen against all 66 exported meshes and 3948 active keyed transforms. ArgentHero.png is a Cycles study. ArgentMotion.png is a software projection.

For the actual rendered trial use -FluxTrial -FluxArgent -RenderOffscreen -FluxShots in a disposable non-shipping test build. This runs the controller and visibility checks from the Lens trial, adds the six child parent and rack tests and sweeps all 47 families per style. Expect 21 captures. Repeat with -ClassicArgent or -ClassicGloves for comparisons. Build and in-engine testing are separate from these offline checks.
