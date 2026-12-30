# Carillon • work 741–780

[Encounter gallery](../Previews/Carillon.md) · [Relic guide](../Relics.md) · [Clockwork model](../Art/Carillon.md) · [Previous release](Starfall.md)

## A timing challenge

The timekeeper has three bells and a swinging pendulum. Watch for the front bell to turn gold. Shoot it before the attack releases. You can also evade, and a missed bell leaves earlier successes intact. Silence all three for 3.42 seconds of vulnerability. Land the last counter with a powerful round to benefit from the damage bonus immediately.

The two hammer lanes track your motion briefly before release. Strafe across their aim. Toll adds delayed strikes on the floor. Leave the marked row. When the twin fans spread out, keep to the gap at the locked center. The windup shortens from 1.81 seconds to 1.63 seconds at half health and 1.51 seconds below 24%. A health transition preserves any opening you earned.

| Work | Changes |
| --- | --- |
| 741–744 | Fourteen-boss deck, encounter migration, repeat-sector rewards and Gauntlet selection. |
| 745–748 | Original Blender rig with three bronze bells, exposed baton mechanisms, twin clock faces, pipe organ and suspended pendulum. |
| 749–752 | Three attack patterns, three tempos, moving targets, lane traces and an inner safe path on the fan. |
| 753–756 | Fifteen body samples, timed counters, interrupt handling, temporary exposure and direct hits with a delayed fuse. |
| 757–760 | Headroom adjustment, articulated stride, sequential bell lights, venting, phase audio and collapse. |
| 761–764 | Fourteen illustrated boss relics with six ranks each, clear source names, upgrade costs and a permanent collection. |
| 765–768 | Guaranteed boss copies, extra warden drops, a directed fourth-win bonus and catch-up for duplicates at the rank cap. |
| 769–772 | Spell and weapon synergies, cast timing, once-per-shot credit, recovery retention and saved builds that keep earned ranks. |
| 773–776 | Armory collection, two-page controller navigation and repeatable Gauntlet boss practice with loaned relics. |
| 777–780 | Reward display, combat and controller playback, save migration checks, encounter simulations and Windows packaging. |

## Design and verification

A named source helps players plan their next drop. Blizzard discusses targeted boss loot in its [Diablo IV 2.0 test notes](https://news.blizzard.com/en-gb/article/24130178/the-2-0-ptr-what-you-need-to-know) and [2.2 lair boss changes](https://news.blizzard.com/en-us/article/24196854/diablo-iv-patch-notes-2-2). In Fluxfall, directing the extra copy leaves the source drop intact. A player can collect Final chime even before meeting Carillon.

Portable simulation exercised 8,000 boss decks, 41,472 phrase steps, 756 fights and 188,649 poses at seven frame rates from 20 through 144 Hz. The integrated editor run checks that a real divider stops shots from both sides, that the bell hit area follows the model under a low ceiling and that a saved sector keeps its old boss. Under steep ramps the feet can float slightly because the floor sample is at the body center.

The controller scenario aims at animated sockets and fires using simulated trigger input. It injects damage to test phase thresholds and death. The relic scenario uses a real Fireball cast followed by a controlled shot callback. No physical gamepad was used.


## Release validation

Unreal 5.9 Editor and x64 Shipping compiled. All 53 automation cases and 48 other Unreal scenarios passed. The 480-map survey covered 52 plans, 6,933 rooms, 521 atriums and 2,400 sites. Endurance reached sector 17 with 320 kills, four bosses and 79 guns. Mesh validation covered 496 files and 1,351,910 triangles. All 15 captures were repeated after moving the reward stack out of the combat warning area. The Windows launcher, game binary, prerequisites, pak and 661 required resources passed inspection. The standalone stayed closed and both original save files retained their hashes.

