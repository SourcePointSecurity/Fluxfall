# Armory expansion

## Design references

Blizzard's [Loot Reborn](https://news.blizzard.com/en-us/article/24077223/galvanize-your-legend-in-season-4-loot-reborn) separates the initial find from longer-term investment in an item. Its [item progression follow-up](https://news.blizzard.com/en-us/article/24244465/vanquish-the-lesser-evils-in-season-of-divine-intervention) describes retaining quality when refining individual bonuses. Bungie's [weapon crafting guide](https://help.bungie.net/hc/en-us/articles/4415502983188-Weapon-Crafting-Guide) ties improved traits to weapon experience. Fluxfall adapts those ideas by keeping one permanent copy of each gun, merging beneficial rolls in place and building signature abilities through use.

## Round 10 — Catalog

Plan: preserve IDs 0–19, add new models 7–12, and use six rarity levels.

Expanded the catalog to 48 permanent weapons across 13 models and six classes. New model IDs, in order, represent a revolver, revolving shotgun, rail rifle, rotary gun, compact SMG and pulse rifle. The first two weapons are still the Kestrel AR and P9 Courier. Late unlocks extend to level 75. The armory shows both a color and a name for Common, Uncommon, Rare, Epic, Legendary and Mythic.

A source-data check verified 48 catalog entries, 13 populated model IDs and matching signature counts. Each of the 13 Blender preview files contained visible side-facing triangles.

## Round 11 — Permanent loot

Plan: roll level-scaled affixes on new finds, upgrade the same weapon on duplicate finds, and preserve saves.

Every find rolls a trait. Rare and better items carry a second distinct trait. The eight possible bonuses affect damage, reload, fire rate, capacity, spread, headshots, warden encounters and finishing wounded enemies. Higher rarities also add direct damage. A duplicate raises the item level and keeps the stronger value for each existing trait. After operator level 10, a duplicate awards 40 mastery XP or 80 on an elite find. Elite drops guarantee at least Rare. The campaign seed, kill count and saved loot sequence determine the next roll. Old profiles retain IDs, equipped choice and mastery, with unrolled traits until the first duplicate.

Added migration, equipped-weapon, retry and serialized-roll assertions to Unreal automation. A standalone simulation confirmed the level gate and eight-kill maximum wait across 128 campaigns.

## Round 12 — Weapon signatures

Plan: give each weapon a unique pair of combat triggers with mastery tiers.

Each weapon has a named first condition, such as hitting a distant target, opening a magazine or shooting a warden. A second effect unlocks at MK 3. Both improve at MK 7 and MK 12. A trigger's bonus is conditional and added separately from the sustained DPS estimate. Legendary late weapons include Antimatter, Singularity and Crown of Ash.

Parsed all signature definitions and verified 48 distinct names and 48 distinct ordered trigger pairs. Added automation checks for all four mastery tiers and separate primary and secondary activation.

## Round 13 — Controller armory

Plan: show effective stats, comparisons, affixes and progression with controller-friendly filters and sorting.

The armory renders the Blender mesh in profile and shows six effective stats, changes against the equipped gun, signature progression, both rolled bonuses and the current warden core. The damage estimate assumes all pellets hit, includes reload time and excludes situational effects. Left and right select a weapon class. Up and down browse. LB or V cycles acquisition order, most recently improved, rarity, sustained DPS and mastery. Empty classes show all owned items with an explanatory label. Sorting and filtering leave the underlying inventory intact.

Verified the side projection reads all 13 preview files and added navigation assertions for each sort mode and the sidearm filter. The parent build handles rendering and controller testing.

## Round 14 — Balance and regression checks

Plan: test level gates, drop cadence, late upgrades, save migration, skill triggers, and armory navigation.

A standalone Python model read the catalog from source and reproduced Unreal's random stream using the installed engine's seed update and fraction calculation. It ran 128 campaign seeds for 1,300 kills each. This isolated model excludes sector, exploration and boss rewards. The natural drop chance is 15.5% per kill with a guarantee on the eighth kill. A find favors unlocked, unowned guns when possible. Upgrades continue after the last weapon is found.

| Kills | Operator level | Mean guns owned | Mean finds |
|---:|---:|---:|---:|
| 10 | 2 | 3.52 | 1.90 |
| 50 | 7 | 8.94 | 10.13 |
| 100 | 11 | 16.15 | 20.80 |
| 200 | 18 | 28.75 | 42.40 |
| 400 | 32 | 39.59 | 84.24 |
| 800 | 58 | 45.93 | 168.23 |
| 1,300 | 92 | 48.00 | 273.47 |

All 128 simulated profiles reached 48 guns between kills 1,042 and 1,072. At 1,300 kills, 634 of the 6,144 retained weapons were Mythic. The Unreal automation test named Flux.Loot checks actual drop eligibility, no regressions on 250 elite upgrades, save round trips, deterministic continuation, signatures and navigation. Flux.Progression also checks that repeat finds do not create duplicate rows. The standalone simulation does not verify rendering or Unreal serialization.
