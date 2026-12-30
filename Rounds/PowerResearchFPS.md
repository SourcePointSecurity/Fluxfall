# Choosing an active operator power

## What the designers describe

- CD Projekt Red reduced the perk count in Cyberpunk 2077 2.0, moved new actions into its trees, kept passive rewards on skill milestones and let players refund individual perks for free. [Update 2.0, Perks & Skills](https://www.cyberpunk.net/en/news/49060/update-2-0)
- Bungie gave each Prismatic class a complete set of interacting abilities in the opening mission of Destiny 2's The Final Shape. Some powerful combinations have fewer slots for modifiers. [Prismatic deep dive](https://www.bungie.net/7/en/News/Article/prismatic_deep_dive?hidenav=true)
- In DOOM The Dark Ages, a single input switches between separately upgraded weapons in the same class. They draw from one ammo pool. [Getting stronger](https://slayersclub.bethesda.net/en-US/news/doom-the-dark-ages-progression-tips)
- Microsoft recommends letting players navigate by stick or D-pad, matching focus movement to the visible layout and keeping action prompts in predictable positions. [Xbox Accessibility Guideline 112](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/112)

## Proposal for Fluxfall

**Give every operator a second way to spend the same follow-up.** The [current path rules](../Source/Flux/PathRules.h) already have two openings, two styles and two finishes. Each operator gets one action between those steps. Add a choice of action right there. Keep the existing one selected on upgraded saves. Preserve the opening at level 2, style at 8 and finish at 18. Level 2 should expose both actions. Let players try the full pair in the Range from the start.

Open Crew and use **RT / P** for Paths. Show four rows of two cards. Move one card with the D-pad or left stick, preview with **LT / J**, choose with **A / Enter** and back out with **B / Esc**. Show the action's aim rule, cost, duration and one example opening above the bottom prompts. Keep each operator's last focus and let a player switch options for free. Show a locked row's level when highlighted. A single clear action should restore the default follow-up.

Keep **D-pad down / Z** for both the first cast and its follow-up. Reuse the current eight-second opening, four-second opportunity and five-second finish. Snapshot the selected action at cast time. Do not consume it on a bad target or a missed button release. Honor Rill's recall first. Leave class, melee and pet bindings intact. A ready prompt should name the chosen action and its time left.

## Candidate alternatives

These are design proposals. Pick the alternate **instead of** the existing action and spend the same opportunity once. Keep boss phase limits, sight checks, a target cap and clear effects at low flash settings.

| Operator | Current action | Alternate action |
| --- | --- | --- |
| Vega | Crossfire | Focus all three rounds into a single exposed point. |
| Moss | Canopy | Plant a brief healing field at the reticle to support a push. |
| Lux | Gravity lens | Lift the nearest pair out of a lane for an aimed shot. |
| Flint | Kiln door | Lay a narrow burning seam across a doorway. |
| Nyx | Slip veil | Leave a decoy where the phase step began. |
| Sol | Binary star | Send two crossing beams through a chosen point. |
| Rook | Breakwater | Turn one incoming bolt back at its shooter. |
| Iris | Undertow | Collapse the well into a wave toward the player. |
| Tern | Downwash | Glide briefly and line up a precision shot. |
| Briar | Root signal | Recall the kite in a bolt-clearing line. |
| Lyra | Star needle | Pass a mark to two visible neighbors. |
| Beryl | Carom | Release one stored bolt at the reticle. |
| Echo | Return address | Leave a short-lived guard field at the arrival point. |
| Ferris | Magnetic brake | Pull a small group toward the magnet. |
| Kora | Dawn cut | Sweep a wide defensive arc through incoming fire. |
| Vale | Fault line | Close the lane with a short-lived barrier. |
| Juno | Crosscut | Send a spinning blade down a narrow lane and back. |
| Cairn | Skyfall | Detonate a ring at the previous impact site. |
| Rill | Cinder trail | After recall, direct the fox to distract a second group. |
| Orris | Overtone | Spend the notes on a defensive pulse around the player. |
| Suri | Daymark | Split the next beam between two marked targets. |
| Kest | Breakout | Brake in place and send a shockwave forward. |

Start with Vega, Moss and Rill to test precise fire, placement and recall. Compare both versions from matched Range kits. Verify all 22 operator selections with save reload, two slots in the same mode, all three melee layouts, controller loss during choice, active-cast swaps, blocked aim, one target versus a crowd, low flash, and old saves with no action choice. Keep class training and currencies unchanged.
