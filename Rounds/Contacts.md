# Enemy tactics checks

[Player guide](../Contacts.md) · [Screens](../Previews/Contacts.md)

## Encounter integration

[Arrival rules](../Source/Flux/FieldLife.cpp) keep species appointments separate from normal infantry. [Contact logic](../Source/Flux/FieldContacts.cpp) samples volatile rig positions so the visible lens, wings and bodies, including transitions, participate in combat. [Input trial](../Source/Flux/FieldContactsTrial.cpp) uses five actual spawns with live attacks, interrupts and defeats.

Run SpeciesCheck and SpeciesQuietCheck for full and reduced visual effects. WeakspotCheck tests aimed contact, assist, shapes, casts and projectiles. Verify the guide videos independently with python -B Rounds/StageReels.py --thorough --only foe. The [offline guide](../Previews/Contacts.html) is independent of game saves.
