# Class design and integration for Fluxfall 1.2.1

## Roster

Add twenty classes to the existing Gunner, Medic and Arcanist. All 23 work with each of the 22 operators. Each class gets a dedicated active power and its own 33-node tree with three branches. The original 18 nodes are joined by five follow-ups per branch. The original three roles also act as foundations for training basic skills, Ascension, Doctrines, air movement, lens techniques and the specialization board. New classes inherit one foundation and keep their own signature training on top. Changing classes does not discard a build.

| ID | Class | Foundation | Class power | Play pattern |
|---|---|---|---|---|
| 0 | Gunner | Gunner | Feed belt | Sustain automatic fire to build heat, time a reload to vent a blast. |
| 1 | Medic | Medic | Lifeline | Drop a field hospital. Fight inside its radius to earn bands of shielding. |
| 2 | Arcanist | Arcanist | Spell echo | Alternate schools to echo casts and finish with a mana surge. |
| 3 | Paladin | Medic | Vow of steel | Hold the line. Absorb damage and turn guard into a directed smite. |
| 4 | Sorcerer | Arcanist | Element wheel | Cycle fire, frost and lightning with each spell, then cash out with gunfire. |
| 5 | Fighter | Gunner | Vanguard | Alternate melee with point-blank shots to stagger and riposte. |
| 6 | Rogue | Gunner | Blackout | Vanish briefly and ambush a marked foe for a critical opening. |
| 7 | Berserker | Medic | Blood rush | Sustain an attack chain in reach of the pack. Survive through takedowns. |
| 8 | Warlock | Arcanist | Binding curse | Link targets. Damage to one feeds the others, then the bond snaps. |
| 9 | Necromancer | Arcanist | Wake the fallen | Raise spectral gunners, grow the formation with kills, and detonate the spirits. |
| 10 | Ranger | Gunner | Trail mark | Hunt a marked quarry at distance. Pass the mark on a kill. |
| 11 | Engineer | Gunner | Field turret | Deploy a moving sentry. Use reloads to direct its salvos. |
| 12 | Gunslinger | Gunner | High noon | Paint multiple targets, then release a series of aimed shots. |
| 13 | Druid | Medic | Briar patch | Root enemies in a growing garden that heals while you fight within it. |
| 14 | Monk | Medic | Palm wave | Weave evasions and strikes to build a directional shock wave. |
| 15 | Bard | Medic | First beat | Match shots and skill use to a visible pulse, building a strong coda. |
| 16 | Chronomancer | Arcanist | Borrowed time | Bank damage in a slow field and release the echo as time resumes. |
| 17 | Beastmaster | Medic | Pack order | Coordinate the equipped pet, a temporary hunting companion and gunfire. |
| 18 | Duelist | Gunner | Challenge | Isolate a single target and parry a hit to earn a counterattack. |
| 19 | Stormcaller | Arcanist | Ground wire | Chain electricity through a pack and fire through charged links. |
| 20 | Pyromancer | Arcanist | Firebreak | Lay a fire lane, ignite enemies and spread burns on defeat. |
| 21 | Cryomancer | Arcanist | Winter glass | Lock a cluster in ice. Break chilled targets with a shot or strike. |
| 22 | Demolitionist | Gunner | Powder trail | Deploy three timed mines in a fan and detonate them in sequence. |

## Research notes

The popularity evidence covers different games and dates. These numbers are not a common ranking. [Larian's patch report](https://forums.larian.com/ubbthreads.php?Number=886523&ubb=showflat) put Paladin and Sorcerer first. [Blizzard's 2023 figures reported by Wowhead](https://www.wowhead.com/ptr/news/diablo-4-year-in-numbers-released-necromancer-sorcerer-most-popular-classes-336974) identified Necromancer and Sorcerer as popular picks. [Bungie's event retrospective](https://www.bungie.net/7/en/News/Article/48993) describes Hunters outnumbering the other classes. Fluxfall adapts these broad archetypes into its existing shooter movement, gunplay, spells and pets. The remaining roster fills gaps such as summoned allies, controller-friendly precision, weapon handling, melee, area denial and timing.

[Blizzard's class customization discussion](https://news.blizzard.com/en-us/article/23938756/make-sanctuary-yoursplay-your-way-in-diablo-iv) describes a mix of class-specific mechanics and customizable skills. [Bungie's class design discussion](https://www.bungie.net/7/en/News/article/51021) and [2K's design diary](https://www.playwonderlands.2k.com/news/dev-diary-3-multiclass-maps-missions/) give examples of combining shared tools with distinct class abilities. Here a hero's original power remains independent. All assets, branches, balance and combat rules are authored for Fluxfall.

## Internal interfaces

- The public class index remains stable. Use FluxClasses::EKind in VocationRules.h. The saved Spec field keeps the foundation, 0, 1 or 2. Never index those older boards with a 23-way value. New training lives in its own saved USTRUCT. Hero and class switches must preserve in-flight cooldown fractions. Old and missing data restores the appropriate original role and never grants extra ranks.
- LT + Y on the pad or 3 on the keyboard activates the class power. D-pad down or Z remains the operator power during all spell combos. Choose and train in Classes from the operator deck or Skills. Preview stats, draft and confirm separately. Preserve all previous campaign slots and existing three roles.
- Three branches with six main skills and five follow-ups each. Main ranks by tier 2, 2, 2, 2, 1, 1. One apex per active class. A cross-branch link is required at the fifth tier. Draft editing includes guarded refunds, saved choices per class, recommended paths, and practice access. Keep text legible at 720p and provide both controller and pointer routes.
- Every encounter effect uses bounded actors and combat-only state. Respect walls, ceilings, aiming, hit credit and boss rules. Clear phase objects on exit, death, travel and selection changes. Fresh loan profiles and staff simulations must leave the source save untouched.
