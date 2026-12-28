# Breakline balance review

The biggest gap is a district boss that dies before its normal attack can start. The next gap is what a player does with the thousandth duplicate. I would pilot earlier boss telegraphs, optional difficulty and a way to use duplicate rewards to experiment with a second weapon. Keep existing campaign saves, the four starter unlocks, permanent gun ownership and all XP on death.

## Evidence and limits

Run `python Saved/Breakline/Balance/lab.py` from the project root. The script reads game source and prints results. It does not run Unreal or read player data. These are model outputs, not live player telemetry.

* The lab reads the actual catalog and gates, replays 16 seeded campaigns with the game's random stream algorithm and independent kill, loot and tome streams, and records each level at the first kill that reaches it. It includes weapon XP, duplicate bonuses, item growth, guaranteed missing families, affix rolls, post-sixth warden mastery, sector-clear and chapter rewards. No focus, paid forging, contract rewards, anomaly rewards, variant rewards, optional objectives, retries or time-based drops. Alloy is a conservative gross amount before spending.
* The central route uses two collected gear caches after the second kill in every sector. The warden dies first with seven adds eventually killed. Ordinary sectors spawn 8 + min(52, 2 × sector) enemies plus one district boss. For the model the district boss dies last. Actual timing, kills before a warden falls, cache availability and exploration vary. At level 600, modeling 3–15 warden adds changes the median sector from 202 to 190. Real deaths grant additional XP at the same sector and generally lower the difficulty for that level.
* The combat comparison holds sector constant and projects both boss types there. A fresh player never fights a full warden at level 1 in a normal campaign. Use the level 1 row as a unit check. HP uses the mean of all ten boss base values, 1,158, before type-specific armor. The surrogate has no Citadel plating, guard, healing, variant mitigation or stun. Actual base values range from 920 to 1,500. The simulation accounts for the post-sector-23 warden half-HP gate. It excludes attack avoidance, travel, retargeting, interruptions and secondary damage.
* The player uses Kestrel AR, Gunner and full aim at 12 m. Buy base skills and Automatic Weapon Arts in the lab's `build()` order. This includes Hot Load, Hurricane and Kill Zone when eligible. No Ascension, Doctrines, Forge, hero talents, active powers or relics contribute to gun damage. All ordinary kills use this gun. Kestrel's Fire Control and actual dropped traits are included. This measures a strong, accessible build rather than a maximum. The comparison labeled untrained keeps the same gun XP and loot and omits both skill pages.
* TTK measures time from the first shot at time zero to lethal damage, including empty magazine reloads. It uses continuous cadence without render-frame quantization or menu delay. Mixed accuracy uses 65 trials per seed at an **assumed** 65% hit rate and 25% criticals among hits. Values are medians of campaign medians. Perfect headshots are a sensitivity bound. No controller accuracy was measured.

## Combat

| Operator | Sector | Kills | Kestrel MK | Charger HP | Aimed opening body hit | Body shots to kill | District mixed seconds | Warden mixed seconds | Warden perfect headshots | Warden untrained body |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 1 | 0 | 1 | 80 | 30 | 3 | 2.37 | 6.66 | 2.16 | 5.53 |
| 10 | 6 | 81 | 10 | 115 | 65 | 2 | 1.13 | 2.52 | 0.82 | 2.78 |
| 30 | 17 | 367 | 26 | 201 | 179 | 2 | 0.47 | 1.07 | 0.34 | 2.38 |
| 100 | 41 | 1,417 | 54.5 | 476 | 460 | 2 | 0.40 | 1.89 | 0.55 | 4.53 |
| 300 | 103 | 4,417 | 99 | 1,185 | 1,212 | 1 | 0.40 | 3.78 | 1.28 | 10.27 |
| 600 | 198 | 8,917 | 141.5 | 2,272 | 2,311 | 1 | 0.40 | 3.85 | 1.28 | 10.27 |
| 1,200 | 386 | 17,917 | 202 | 4,423 | 4,465 | 1 | 0.40 | 3.85 | 1.28 | 10.44 |
| 3,000 | 951 | 44,917 | 322 | 10,886 | 11,029 | 1 | 0.40 | 3.85 | 1.28 | 10.27 |

At sector 198 the projected district boss has 15,786 HP and a warden has 164,442. Perfect body-shot TTK is 0.34 and 3.71 seconds respectively. The same trained operator deals roughly one charger's HP per shot while ordinary spawns are already at the 0.36 second floor. Even 65% of 14.82 shots per second allows roughly 9.6 hits per second against a maximum arrival rate of 2.78 enemies per second. That advantage only applies when enemies are in view and aim transfers quickly. Actual play can become a search for the next spawn.

The causes are visible in the source.

* `Progress.cpp` caps XP cost at 300 after level 16, so every 15 kills grants another level. Gun damage scales with 1 + 0.035 × (level − 1) + 0.04 × (MK − 1) before multiplicative rarity, item level, skills, chips, frame and refinement. Mastery grows roughly with the square root of weapon XP. At high level, the fixed MK increment becomes a smaller fraction of total damage. An item level increase from 600 to 601 contributes about 0.011% damage via the 0.065 power curve.
* `Field.cpp::AddBot` scales enemy HP by 1 + 0.088 × (sector − 1) + 0.055 × max(0, sector − 15). District bosses use 0.48 times that amount. Warden scaling reaches 5× at sector 104. `Encounter.cpp` and `Tactics.h` start normal boss attacks after 1.5 seconds plus a 0.8–1.16 second windup with line of sight. The 50% overload can launch a separate reaction even before this. It does not guarantee that the boss survives to use its normal moves.
* `Encounter.cpp::TakeHit` scales damage by 1.032 + 0.05 × (sector − 1) + 0.078 × max(0, sector − 15). With no mitigation, an 11-power melee attack needs about 9–10 accepted hits to kill a Gunner across the sampled levels. The 0.26 second damage lockout also limits simultaneous attacks. Relic 6 alone restores about 45% of one such hit per kill. Moss's initial 55-point shield drops from 4.84 such hits at level 1 to 0.20 at 600, while percentage-based healing stays valuable. Consider a capped proportional shield beyond early levels.
* `SpellProgress.cpp::Spell` combines linear level scaling, square-root spell MK, and logarithmic book growth. A direct Fireball without passives or catalyst, assuming one earlier cast per completed sector, hits for about 1.62, 2.28, 2.84, 3.07 and 3.67 charger HP at levels 1, 30, 300, 600 and 3,000 before its burn. This is useful burst power. It does not mean every enemy in the radius takes full damage. Also, Arcanist's displayed −30% spell cooldown applies through `Cooldown()` to Heal and Nova. The four spellbook schools get −20% cooldown and −15% cost instead. Rename the relevant labels and make the distinction explicit before adding another multiplier.

## Rewards

| Level | Guns owned | Gun rolls | Elite gun rolls | Eclipse guns | No rarity or affix-value gain since previous row | Tomes | Gross Alloy |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 2 | 0 | 0 | 0 | — | 0 | 0 |
| 10 | 29 | 38.5 | 17 | 0 | 0% | 22.5 | 178 |
| 30 | 68 | 140.5 | 51 | 0 | 8% | 74 | 958 |
| 100 | 106 | 450.5 | 126 | 0 | 17% | 228 | 3,668 |
| 300 | 151 | 1,319.5 | 318 | 23 | 41% | 645.5 | 11,228.5 |
| 600 | 152 | 2,621.5 | 612 | 65 | 72% | 1,271 | 22,859 |
| 1,200 | 152 | 5,220 | 1,195 | 108.5 | 92% | 2,521 | 46,147 |
| 3,000 | 152 | 13,015 | 2,947 | 146.5 | 98% | 6,276.5 | 116,072 |

All duplicates still improve item level, grant Alloy and from level 10 add 40 or 80 mastery XP. The no-gain column only compares rarity and both affix values. The catalog finishes near kill 4,421 on the central route. A focused weapon can absorb one in three duplicates. The affix types on each weapon are fixed by its initial roll, leaving an unlucky favorite with no way to pursue another trait pair.

| Caches collected per sector | Four legendary books by sector | All 16 non-default catalysts by sector | Guns at level 10 | Guns at level 100 | Eclipse guns at 600 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 12 | 12 | 21 | 106 | 36.5 |
| 2 | 4 | 6 | 29 | 106 | 65 |
| 8 | 2 | 3 | 35 | 106 | 112.5 |

Eight is a high-exploration bound. The map may offer fewer caches. Every fourth elite tome is legendary, and legendary finds prioritize schools missing that grade. The current system rewards exploration immediately, but the collector has exhausted that particular choice within a handful of sectors. Hero points also reach nine at eight shards and base trees, Ascension and doctrines have finite budgets. By level 100 the player needs reasons to try an unfamiliar weapon or school.

## Priority fixes and pilot

1. **Protect boss rewards.** The original reward code stamped only warden progression. Returning to the title after killing a warden and before killing its adds let the same sector grant another elite weapon and tome. The integrated `EliteRewardWave` guard covers both boss types. Legacy warden claims migrate, older district kills have no prior stamp and can pay once. Preserve ordinary XP, rolls and mastery on retries. Test title return, death, repeated reload, district and warden kills, chapter clears and practice isolation. Verify elite tome pity progresses only on a new claim. The offline model assumes no retries.
2. **Give bosses time to act.** Pilot an optional challenge setting with a separate reward track. Keep the current default during testing. The lab's first trial ramps from sector 8 to 48, multiplying district boss HP up to 3×, wardens up to 1.5× and incoming damage up to 1.35×. Ordinary HP is unchanged. At level 600 this moves mixed district TTK from 0.40 to 1.08 seconds, warden TTK from 3.85 to 6.05, and 11-power hits to death from ten to seven. At level 30 district TTK is still only 0.67 seconds. **HP alone fails the normal attack window.** Pair the trial with a visible opening move telegraphed on arrival, visible danger zones that resolve after death only if clearly announced, and a flank or interrupt counter. Do not inject forced invulnerability or secretly scale against equipped DPS. Keep the normal setting available to untrained builds.
3. **Make a choice out of duplicates.** Pilot one progress mark per duplicate that improves neither rarity nor affix values. At 12 marks offer a selectable secondary affix for the focused gun as an alternate preset. Exclude the primary trait, retain original affix type and value, preserve all mastery and allow free switching. Avoid extra damage multipliers by allowing one active pair. With 1,302 gun rolls between levels 300 and 600 and about 72% flat, the projection is roughly one offer every 58 kills. Once satisfied, spend the same marks on a targeted mastery grant for another gun. Batch routine gains in a sector summary and highlight new gear, promotions and choices. Keep combat uninterrupted. For books, leave early catalyst collection intact and test a later sidegrade per school earned by casting in distinct cleared encounters. Empty Fireball casts currently earn XP, so activation alone should not count for challenge milestones.
4. **Validate before tuning globally.** Replay identical seeds and builds in default and challenge modes. Record player accuracy, damage source, first telegraph, first resolved attack, time to first kill, boss TTK, deaths, time with no live target, activations per minute, and rewards that change a loadout. Include low-mastery and fully forged guns, a crowd-control caster, defensive Medic, controller and mouse, and 30/60/120 FPS. Other than ion beams, the firing loop permits one shot per frame, so accelerated automatics can miss advertised cadence at low FPS. Use at least 30 paired runs per level band before drawing conclusions. Pilot targets are at least one readable mechanic on 80% of visible district encounters, median trained warden combat of 5–12 seconds above level 100, and a meaningful optional choice every one or two late sectors. Reject the pilot if standard saves lose progress, retries duplicate guaranteed loot, build switching skips timers, untrained players face a mandatory difficulty increase, or the choice system interrupts combat.

Blizzard described how player control over difficulty and reward pacing informed its tiered progression tests. That supports letting players opt into the harder encounters. [Diablo IV 2.0 PTR developer notes](https://news.blizzard.com/en-gb/article/24130178/the-2-0-ptr-what-you-need-to-know) Bungie's world systems team discusses challenge targets, build choices and matching rewards to harder activities. That is a useful design precedent for testing encounter pacing separately from raw power. [Bringing Challenge Back to Destiny](https://www.bungie.net/7/en/News/article/bringing_challenge_back) Blizzard's crafting overhaul also describes giving players control over item improvement. [Diablo IV Loot Reborn](https://news.blizzard.com/en-us/article/24077223/galvanize-your-legend-in-season-4-loot-reborn) All numerical targets and proposed mechanics here are specific to this project.
