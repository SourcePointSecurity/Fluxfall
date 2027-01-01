# Class XP and equipment matches checks

[Player guide](../ClassGear.md) · [Screens](../Previews/ClassGear.md)

## Equipment matches

[Match logic](../Source/Flux/VocationGear.cpp) evaluates the highlighted class separately from the active one. Use the [class desk test](../Source/Flux/VocationTrial.cpp) to check class selection, a draft and applying the new specialization. Menu playback should preserve the equipment and all profile bytes.

The [planner probe](ClassTalentProbe.cpp) exports every matching melee family directly from the native match function. The [offline player test](../Art/ClassesCinemaTest.py) exercises all four category switches, every class rank and all 30 melee families and the four matches for each of the 120 classes. Run `Rounds\ClassPlanner.cmd --check` to verify the [gear list](../ClassGear.md).

Test saved and borrowed operators separately in the practice range. A loan should show the loaned inventory. A saved operator should carry the current equipment into practice but must not commit practice edits to the source slot.
