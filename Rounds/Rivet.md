# Rivet

[Spell Loom](../Rivet.md) · [In-game frames](../Previews/Rivet.md) · [Receivers](../Art/MachinedFrames.md) · [Ejection and fit](../Art/Rivet.md)

The 27 configurations use one short-lived line per spell activation. A shot ID and the set's cooldown prevent a single pellet burst or secondary effect from issuing extra releases. Three full sets trade flexibility for stronger area denial, mana recovery or an additional cut.

The design combines flexible pieces with a benefit for completing a set. A useful reference was Bungie's discussion of how interacting abilities and armor can become too strong when stacked. [Bungie abilities and armor preview](https://www.bungie.net/7/en/News/Article/dev_insights_abilities_armor_preview) Players also described the value of mixing sets in a [build discussion](https://www.reddit.com/r/DestinyTheGame/comments/1qks4bt).

## Checks

RivetCheck tests controller navigation, eligibility, saving, priming and releasing a line. The automation checks cover the Loom and receiver motion. RivetActionCheck and RivetOldCheck inspect 53 families and sample 18 firing sequences with the new cycling parts and their comparison. MachinedCheck and MachinedOldCheck examine six rebuilt receivers through the sights, during a cycle, at the hip and during one magazine exchange. Capture.ps1 -RivetOnly requests 84 frames.

The art checks read the actual mesh files, compare source and exported geometry and sweep moving parts against sight lines and grips in Blender. The new source includes 40 meshes, three interface images, six sound cues and two editable Blender files.
