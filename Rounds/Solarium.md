# Solarium • Runtime and test guide

[Field instructions](../Solarium.md) · [Fight gallery](../Previews/Solarium.md)

Kora and Vale extend the existing operator registry. Their emblem, preview body, first-person equipment, ability and path selections use the same saved operator ID. Kora's guard consumes an incoming hit. Vale's beacon rewards crossing a lane at the right moment. Both use the common damage and recovery paths.

## Unlocks and combat

The fifth and sixth spell records are appended when an older profile loads. Unspent points, tome grades, tracked focus, equipped focus, catalysts, sigils and saved spell pairs retain their existing indices. A forged catalyst flag cannot bypass the legendary tome check. A hunt can advance on a natural target or the first eligible boss. The equipped focus stays active while another is tracked.

Undertide and Moon Gate tie hit credit to the cast that launched the effect. Ending a sector releases the moving pieces and invalidates the previous cast. A projectile already in flight cannot spend a later cast's blades. Paired attacks share the same mark and reaction rules as the older schools.

## Repeat the checks

Run `Verify.ps1` with the selection `AutomationCheck,SolariumCheck,SolKitCheck,CrownCheck,CrownBookCheck,DeckCheck,ArcShowCheck`. Run `Capture.ps1 -SolariumOnly` for the staged gallery, including the deck and the spell hands.

- `python -B Art/SolsticeQA.py` checks poses and distances.
- `python -B Rounds/TestRibbons.py` checks bounded spell effects, including waves, spires and orbiting attachments.
- `node Art/crew_test.cjs` and `node Art/spellbook_test.cjs` compare the offline planners with the native rules.

The source project includes the editable Blender scenes. The player package includes the rendered portraits and game meshes. Test screenshots use the editor and disposable profiles.

