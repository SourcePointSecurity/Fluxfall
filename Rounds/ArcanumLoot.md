# Arcanum progression and equipment

The [field guide](../Docs/Handbook/Arcanum.md) covers player controls, costs, spell trees and builds. `SpellProgress.cpp` owns the school rules. `SpellProgressTest.cpp` adds the Unreal automation suite `Flux.Arcanum`. All test profiles use memory only. Actual Unreal execution belongs to the integration run.

## 187 — Migrate campaigns

Added four independent school records to the existing save. Each stores XP, nine ranks, highest tome grade, lifetime book rank, catalyst ownership and the active catalyst. Two saved spell IDs form the equipped pair. Normalization initializes absent data, repairs bad slot IDs, replays rank purchases and restores the neutral catalyst. The migration fixture keeps an existing hero, hero talent, Eclipse gun, weapon mastery and Weapon Art.

## 188 — Make the two slots interchangeable

Players can bind any school from the beginning. Moving a spell to the slot occupied by its partner swaps the pair. Duplicate assignments and invalid IDs do nothing. Chain Lightning and Fireball fill the initial pair. The fixture covers replacement, swapping, duplicate input and a corrupted pair.

## 189 — Reward each cast

Each accepted cast grants 20 XP. The cumulative XP needed for MK M is 10 × (M − 1) × (M + 2). The first twelve MK grant points. Damage continues increasing with the square root of the number of promotions. The model checked each threshold and the previous XP value through MK 14,653, the highest representable rank with signed 32-bit XP. The Unreal fixture checks saturation and the independent point ceiling.

## 190 — Enforce skill dependencies

Each of four schools has a three-by-three tree with row limits of three, two and one rank. Linked skills require the rank above and three or seven earlier points. A school can have one capstone. A refund replays surviving purchases from the top and returns ranks that lost a dependency. An independent enumeration found 2,259 legal allocations per school, including partially spent builds. At twelve spent points, 50 builds have no capstone and 75 take each of the three capstones.

## 191 — Connect the four schools to combat

The spell snapshot supplies cost, damage, timing, radius, count, stun, healing, shield and the selected capstone. The maximum counts are eight lightning targets, three fireballs, eleven ice pulses or three wolves. Extra projectiles and wolves trade individual damage for greater coverage. The automation suite exercises all twelve capstones, the base stats of each school and the Arcanist bonuses of 15% reduced mana cost and 20% shorter cooldown.

## 192 — Roll permanent tomes

A separate stream uses campaign seed and a persisted counter. It leaves the firearm drop sequence unchanged. A first award is Rare. Ordinary enemies roll 6% with a twenty-attempt ceiling. Elite events always award gear. The fourth elite in every group guarantees Legendary. Other elite rolls use 12% Legendary, 38% Epic and 50% Rare. Ordinary awards after the first use 3% Legendary, 17% Epic and 80% Rare. Legendary awards favor missing Legendary schools, so sixteen elite events suffice for all four.

## 193 — Protect duplicate value

Rare, Epic and Legendary finds add one, two and four ranks respectively. Lower grades cannot replace a stronger grade. The book damage multiplier is 1 + 0.05 × highest grade + 0.045 × log₂(1 + cumulative rank). It gives early finds a visible impact and limits later growth. The tests compare two matched profiles to check independence from weapon drops and resume the same tome stream across serialization.

## 194 — Preserve equipment choices

Rare and Epic books favor missing standard catalysts in the receiving school. Legendary books grant Starshard. The first catalyst equips automatically and subsequent drops preserve the current selection. Unbound is always available. The tests check all four schools for equipment retention and verify the favorable and unfavorable effects of damage, resource, cooldown and shielding choices.

## 195 — Exercise long-run behavior

A separate source-derived simulation used 256 seeds and 1,000 ordinary kills per seed. It observed 17,497 Rare, 3,606 Epic and 696 Legendary awards, averaging 85.15 total books per campaign. No interval exceeded twenty eligible events. Each seed also received all four Legendary books in an independent sixteen-elite simulation. The mixed fixture at seed 9595 collected all four catalysts in each school after 500 ordinary events and 128 elite events. A source check found 36 distinct node labels, each at most 13 characters, with effects at most 32 characters.
