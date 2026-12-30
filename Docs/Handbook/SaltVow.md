# Salt Vow

Four duelists hunt the third wave of reinforcements. The crest above a duelist tells you how to dodge. The orange markings show where the attack will land. Watch their hands, listen for the windup and decide whether to break the attack or move clear.

## Where to meet them

Play an ordinary campaign sector from **sector 3**, or sign an Expedition route from **room 5**. On the third wave, the captain gets first choice of the infantry. A duelist can take one later opening. If the wave has no suitable space in its roster, the duelist waits for another sector.

Each campaign seed chooses the order. Four successive regular Expedition rooms offer all four opponents, skipping each fourth-room Keep. Wardens, Swarm, training and special excursions keep their own encounters. Older signed routes retain their original schedule until you sign at a fresh fork.

## Read the attack

| Opponent | What to watch | How to dodge |
| --- | --- | --- |
| **Tide Lancer** | A turquoise spear rises beside a kite shield. Ratchets click faster as a long lane forms. | Step across the narrow side. The lance reaches farther along the lane than a backward dodge. |
| **Ember Vane** | Two red fans spread with a double scrape. Two fire lanes cross. | Enter the open wedge between the lines. Running along a blade keeps you in danger. |
| **Halo Cantor** | Gold wheels lift above the shoulders. The center of the large ring is clear. | Move into the empty center or out past the outer edge. Only the band between the two circles hits. |
| **Quay Mason** | A pair of pressure hammers rises with two heavy clacks. Three seals appear across your path. | Move toward or away from the Mason. A sideways roll can carry you straight into the next seal. |

Each warning lasts at least 1.34 seconds. Once the marking appears it stays in place, even if you move. Wounded duelists can twist their pattern or widen a lane. On cramped ground, any of them can use one small circle instead. **Leave the small circle** whenever you see it.

Cover blocks the strike. Dashing through with a well-timed evade also works. Even at the center of crossed blades, one cast can deal only one hit. A spent marking leaves no damaging residue.

## Break the attack

During the windup, fire at the visor for an immediate interruption. A short burst of ordinary damage can also break the guard. Pet marks, elemental effects and direct melee hits make this easier. An interrupted duelist takes **35% extra damage for 1.48 seconds**. Use the opening to follow up with your strongest shot or a [melee technique](EdgeArts.md).

A stun can cancel the attack. It takes a visor hit or enough damage during the warning to earn the break bonus. A single lethal hit alone does not award that bonus.

## Clear the sector

The **Salt Vow** line in the sector report shows what you earned. Defeat the duelist and finish the sector to collect **7 Alloy and 3 melee XP**. Interrupt the duelist at least once before the kill to raise that to **12 Alloy and 8 melee XP**.

Training goes to the melee family you wore when the duelist arrived. Changing weapons later keeps that original choice. The report names the family and shows the actual gain when an inventory limit applies. The bonus pays once, even after several interruptions. If you fall before clearing the sector, earn the bonus again on the retry.

## Development

The four suits share the gameplay rig in `SaltVowPose.h`. The Blender timeline covers walking, planting, attack anticipation, release and recovery. The high-contrast floor outline and hatch pattern stay visible with motion or flashes reduced.

Run `python -B Art/CheckSaltVow.py` for asset checks. Compile `Art/SaltVowStudy.cpp` as C++20 with `Source/Flux` on the include path to check the encounter rules and export an optional joint stream. Use `--poses` and the stream path to verify the baked cycle. Open the source through the checker in Blender background mode with `--disable-autoexec` and `-- --scene` to compare the saved rig to the same cycle.
