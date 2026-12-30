# Rootwake • rounds 941–980

[Field guide](../Rootwake.md) · [Unreal captures](../Previews/Rootwake.md) · [Plant and movement studies](../Art/Rootwake.md) · [Flower model](../Art/Raincatcher.png)

Brambleheart adds a choice to the time you earn by breaking two pods. Keep the trigger down on the opened iris for criticals or run to one of the lit flowers for mana. If you are already full, that charge stays available. Every flower from one opening shares it.

## Development work

| Rounds | Changes |
| --- | --- |
| 941–944 | Segmented shell, iris, radial jaws, wound masks and walking rig. |
| 945–948 | Three attack tempos and distinct dodge, jump and cover responses. |
| 949–952 | Amber marks and shot-specific contact. A direct follow-up can finish the pair. Pellets on one trigger share credit. |
| 953–956 | Weaker attacks for a single cut, interruption and vulnerability for two. Support for classic and radial aim. |
| 957–960 | Permanent Amber seed relic, acquisition from the new 15-boss rotation, practice and migration guards. |
| 961–964 | Grafts across 210 ordered relic pairs, free removal, cooldowns and effect previews. |
| 965–968 | Seed and root effects, map clearance, new response sounds and a manual controller route. |
| 969–972 | Metallic flowers, floor sampling, line-of-sight pickup, shared mana cap and a readout of the actual amount recovered. |
| 973–976 | Regional clearance runs and isolated boss, aiming, graft, migration and timed pickup tests. |
| 977–980 | Camera review, dual reward paths, package validation and playable documentation. |

## Tests and limits

- The Windows native combat harness ran 2,520 encounters with 568,296 physical aim probes, 720 interrupts, 270 cover cases, 360 weakened attacks and 4,500 lanes. A separate proxy checked 480 approaches over 64 districts. Run `python -B Rounds/VerifyRootwake.py` and `python -B Rounds/VerifyRootwakeMaps.py` at the source root with a C++20 compiler.
- The development relic harness covered 6,300 rank combinations, 384,000 schedule samples and 1,680 activation fixtures. It used disposable profiles and synthetic state. The Blender sweep sampled 94 poses. The in-game tests cover individual phases and deliberately change health and place blockers to reach specific cases.
- In a second offscreen route, simulated left-stick input took the player from 8.73 m away to the first flower during exposure. The test lowered the player's mana before the walk, confirmed a 15-mana payout and checked that the opening could not be used twice. The other route tests full mana, cover and a partial 9-mana recovery.
- `Capture.ps1 -RootwakeOnly` records both combat routes and the relic menu. Use `Verify.ps1` for gameplay assertions. These round numbers group related changes that share test runs.

## Design notes

Attack poses, outlines, text and sound cues share the same timing. The design draws on [Santa Monica Studio’s discussion of attack readability](https://sms.playstation.com/stories/your-greatest-challenges-valkyries/media/541) and [Xbox’s guidance on multiple sensory channels](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/103). Separating a primary power and a modifying effect was informed by [Blizzard’s boss power design notes](https://news.blizzard.com/en-gb/article/24189530/combat-deception-in-season-8-belials-return). Grafts use the existing relic trigger, one support action and a shared recovery period.


The Blender visibility sweep reached every intended center and 377 of 378 off-center samples. One pod edge could be obstructed by the shell at an oblique angle. Aim at the amber center. Arena cover can also block a shot.


## Release validation

The full regression run passed 69 Unreal automation cases and 65 other editor scenarios. The map survey covered 480 sectors, 64 plans and 6,486 interiors. The endurance run reached wave 17 with 321 kills and four bosses defeated. Mesh validation covered 640 models and 1,630,894 triangles. The gallery includes 21 editor views. After an include-order cleanup the shipping binary matched the staged executable byte for byte. Another 69 automation cases and four targeted gameplay checks ran on the rebuilt editor. Package verification covered 864 resources, the launcher, prerequisites, executable and pak hashes. Both player saves remained byte-identical. Controller input was simulated. The standalone stayed closed.

