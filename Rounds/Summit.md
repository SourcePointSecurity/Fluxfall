# Summit

[Player guide](../Summit.md) · [Unreal views](../Previews/Summit.md) · [Blender wardens](../Art/SummitWardens.md)

Three wardens have a small set of deliberate attack states. Their moving hit spheres and ports use the same pose as the rendered mesh. A break must precede the strike and a phase boundary caps burst damage. The site selects one of six courts independently of the district deck. An existing cache checkpoint preserves the previous encounter selection.

The Expedition ticket stays on one unsigned keep. A victory closes the ticket and settles the target, training, seals, crest and district meter together. The rest of the keep remains open. The isolated editor tests include route continuity, locked choices, inactivity of seals in regular play and the simulated trigger shot that breaks a port.

Run Verify.ps1 with SummitCheck, SummitBasicCheck, SummitKitCheck, SummitWorldCheck and AutomationCheck. Capture.ps1 -SummitOnly records 42 views. The fight sequence uses a seeded test fixture with a fixed weapon and scripted start positions. The art checks in Art/SummitQA.py take a path to Blender with --blender. Art/Sanctums.py recreates the architecture.

Audio cue 435 is unused. The Nacre omits that layer. All other cues in the 424–453 range are included.

## Combined release

This release includes the [Furnace operators and spell schools](Furnace.md). After adding two schools, the old 24-roll Gauntlet setup could miss a Legendary. The temporary practice profile now grants four Elite rolls per school. Checks cover each of the eight schools and verify that the loan gear stays off the permanent journey.


## Release validation

Unreal Editor completed 170 checklist entries, including 154 automation cases. A separate capture pass recorded 90 frames across ten sessions. The controller routes used simulated input. The survey covered 1,200 maps, 153 plans, 15,586 rooms and 9,600 caches. The test selector now skips sectors occupied by a Summit when it needs ordinary district geometry. The overpowered follow-up trial checks the first protected health threshold at 68% for the Weaver and 50% for a regular late warden.

The asset audit counted 1,785 meshes, 3,901,005 triangles, 452 sounds and 96 Blender masters. The desktop and source archives passed the delivery checks. The Windows Shipping executable stayed closed. The original campaign files matched their saved hashes.