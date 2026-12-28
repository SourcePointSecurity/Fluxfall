# Ascension design and validation

Blizzard's [Diablo IV progression changes](https://news.blizzard.com/en-gb/article/24140808/diablo-iv-patch-notes-2-0) describe a limited board budget and specific upgrade milestones. Bungie's [Weapon Crafting Guide](https://help.bungie.net/hc/en-us/articles/4415502983188-Weapon-Crafting-Guide) connects weapon experience to trait choices. The design here gives veteran operators a second skill budget and lets them spend earned currency on predictable, reversible chip choices.

## Round 41 — Protect existing campaigns

Keep the original IDs and skill offsets stable. Advanced ranks use their own 45 entries. Existing hero ranks expand to 36 entries and weapon records expand to 80. Socket ranks travel with the weapon roll. Cosmetics, Alloy and bounty stamps have separate fields.

Added migration and in-memory save tests for old inventories and new loadout fields. Test fixtures use temporary objects.

## Round 42 — Expand the armory

Add firearms over the full level curve. The 32 additions use Lance, Hammer, Fang, Cannon and Prism models. The final unlock gate is level 120. A source and asset check found 80 distinct names, 18 represented model IDs and 18 nonempty preview meshes.

## Round 43 — Create signature combinations

Give each firearm a distinct combination of combat conditions. The catalog check found 80 distinct signature names and 80 distinct trigger pairs. The new conditions cover medium range, the first half of a magazine, wounded enemies and the first or last round. Mastery tiers V and VI unlock at MK 20 and 32.

## Round 44 — Introduce Alloy

Reward kills, duplicates and clears automatically. A kill grants 1 Alloy, a duplicate adds 3 or 8 depending on drop type, and clearing a sector grants 10. The kill-only simulation reached an average of 11.15 Alloy by kill 10, enough to install a first chip. Added an overflow test.

## Round 45 — Build permanent sockets

Make both sockets permanent. A fitted slot keeps its rank when switching chips for free. Added tests for insufficient funds, mastery gates, promotion, swapping, duplicate upgrades and retention. Both fully ranked sockets cost 555 Alloy. Raising a starting gun to Mythic costs another 750, leaving 195 from a test grant of 1,500.

## Round 46 — Expose crafting on a controller

Show prices, prerequisites and current selections before spending. L3 or T opens a three-by-three grid from the armory. The first two rows select chips. The final row upgrades slots and promotes the weapon. An independent navigation model checked all 36 directional moves, including edge wrapping.

## Round 47 — Deepen specialization paths

Give each specialization a separate veteran page. Added 36 passives and nine conditional capstones. Each page earns one point at level 25 and one every two levels through 59. The source check found 90 distinct skill names across the original and advanced pages.

## Round 48 — Preserve player choice

Use row thresholds of 0, 2, 5, 8 and 12 prior points and cross-branch prerequisites on the final row. Refunds preserve dependent prerequisites. Reset affects only the displayed page.

An independent enumeration found 55,793 legal allocations per advanced page including unspent points. At 18 points, 2,521 allocations skip a capstone and 1,590 take each of the three individual capstones. The first capstone requires 13 points at level 49.

## Round 49 — Explain choices in the game

Display page navigation, level gates, prerequisites and capstone effects. L3 or T switches pages in Skills. The navigation model checked all 120 directional moves on both pages. [Skills.md](../Docs/Handbook/Skills.md) covers the six operators, skill combinations, signatures and Forge.

## Round 50 — Exercise the expansion

Added Unreal automation coverage in `Flux.Ascension` and updated the progression tests. All three changed translation units passed isolated MSVC syntax checks. Runtime Unreal results belong to the central integration run.

A separate simulation used the catalog and replicated the seeded kill-drop sequence for 256 campaigns of 2,100 kills. It excluded caches, contracts, boss bonuses, sector bonuses, variant rewards and spending. The results below are model estimates, not playtest observations.

| Kills | Level | Mean unique weapons | Mean drops | Mean Alloy |
|---:|---:|---:|---:|---:|
| 10 | 2 | 3.55 | 1.94 | 11.15 |
| 50 | 7 | 9.18 | 10.30 | 59.39 |
| 100 | 11 | 16.48 | 21.01 | 119.58 |
| 200 | 18 | 30.62 | 42.47 | 241.53 |
| 400 | 32 | 52.23 | 84.61 | 503.11 |
| 800 | 58 | 65.93 | 169.25 | 1,115.95 |
| 1,300 | 92 | 74.00 | 275.25 | 1,909.76 |
| 2,100 | 145 | 80.00 | 444.41 | 3,199.23 |

Every simulated collection filled between kills 1,717 and 1,751. The mean was 1,722.37. Seed 757 completed the collection on kill 1,719 and received 442 drops in total.
