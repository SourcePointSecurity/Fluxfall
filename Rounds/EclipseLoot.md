# Eclipse loot and weapon progression

The [operator manual](../Docs/Handbook/Skills.md) covers controls and examples. Blizzard's [Loot Reborn overview](https://news.blizzard.com/en-gb/article/24077223/galvanize-your-legend-in-season-4-loot-reborn) describes repeatable crafting choices. Its [2.5 patch notes](https://news.blizzard.com/en-us/article/24244466/diablo-iv-patch-notes-2-5) explain rising upgrade costs and affix growth. The design here separates the permanent cost of improving a weapon from the player's choice of a conditional bonus. Changing the bonus stays free.

## Implementation rounds

| Round | Goal | Implementation and check |
|---:|---|---|
| 121 | Preserve older profiles | Kept IDs 0–79 fixed and padded inventory arrays to 128. Added a fixture for an 80-gun version with a favorite, mastery and skin at the last old ID. |
| 122 | Support eight operators | Expanded personal ranks from 36 to 48 with IDs 0–7. The fixture checks old slot 35 and a round trip of slot 47. |
| 123 | Extend model coverage | Added Vortex, Breaker, Needle and Cyclone to the armory model and category tables. All 22 preview meshes yielded visible triangles in a geometry check. |
| 124 | Give early players new choices | Vortex AR, Breaker, Needle and Cyclone enter the pool at levels 4, 7, 10 and 13. The controller test fixture can use contiguous IDs 80–83. |
| 125 | Extend the reward curve | Spread the remaining 44 additions through level 300, ending at Terminus. The unlock list below includes all 48 new guns. |
| 126 | Diversify firing conditions | Added triggers beyond 25 m, inside 6 m, in the opening third and in the middle third of a magazine. A source check found 128 unique weapon names, 128 signature names and 128 ordered condition pairs. |
| 127 | Add Astral drops | Astral can roll at level 90. Guns with unlock level at least 200 have an Astral floor. The permanent promotion costs 525 Alloy at MK 24. |
| 128 | Add Eclipse drops | Eclipse can roll at level 180. Guns with unlock level at least 280 always have this rarity. Promotion costs 800 at MK 40. Updated trait limits, labels, colors and the Forge maximum. |
| 129 | Extend signature mastery | Added tiers VII–X at MK 48, 68, 96 and 128. Tests check one XP below and at each threshold. |
| 130 | Preserve gun-specific builds | Each weapon owns 15 rank entries. Its first point comes at MK 2. The last three unlock at MK 20, 30 and 40. Tests verify the same ranks after specialization changes. |
| 131 | Add automatic weapon paths | Fire Support, Sustain and Plasma reward aiming, controlling ammunition and stunning enemies. Three capstones have separate conditional hit checks. |
| 132 | Add close-quarters paths | Breach, Pursuit and Hunter offer close hip fire, opening volleys or boss finishing damage. The capstone test exercises all three. |
| 133 | Add precision paths | Scout, Gunsmith and Range reward distant openers, first or last shots and distant headshots. These trees cover sidearms and marksman weapons. |
| 134 | Make respec safe | A capstone requires ten earlier points and two linked nodes. Replay ranks from the top after refunds and loading. A model found 4,256 legal allocations per gun, including unspent points. |
| 135 | Make comparisons accurate | Calculate each candidate's magazine, spread, reload, damage and interval from its own arts. The suite compares the same gun before and after equipping another. |
| 136 | Reward precision over time | Award up to three precision points per shot. Ten milestones give up to 20% damage beyond 16 m. The suite checks the strict 16 and 25 m boundaries and 5,000-point ceiling. |
| 137 | Add a third Forge page | Six engravings share one rank per gun. Three use range bands. Three double their strength for harder conditions. Tests check fitting, free switching and conditional damage. |
| 138 | Create endgame Alloy choices | Five engraving ranks cost 850 Alloy total. Ten refinements cost 2,475 and add 15% base damage in aggregate. Masterclass grants 1,200 weapon XP for 240 Alloy. Tests check exact debits and caps. |
| 139 | Support full controller navigation | L3 or T advances four skill pages. LB or V advances three Forge pages. A navigation model checked 240 directional skill moves and 108 Forge moves without crossing page boundaries. |
| 140 | Verify the reward curve | Added the Unreal suite `Flux.EclipseLoot` and expanded `Flux.Loot`, `Flux.Progression` and migration fixtures. Central integration handles Unreal compilation and execution. Independent model results follow. |

## Distribution checks

A source-derived simulation reproduced the seeded kill-drop and new-item rules over 128 campaigns, each with 4,800 kills. It excluded caches, boss rewards, sector-clear rewards, variants and spending. These figures estimate kill-only progression. In-game play can accelerate collection.

| Kills | Level | Mean owned | Mean total drops | Mean earned Alloy |
|---:|---:|---:|---:|---:|
| 10 | 2 | 3.52 | 1.90 | 11.12 |
| 100 | 11 | 16.17 | 20.80 | 119.88 |
| 400 | 32 | 54.68 | 84.24 | 494.69 |
| 800 | 58 | 76.93 | 168.23 | 1,079.89 |
| 1,300 | 92 | 89.00 | 273.47 | 1,859.41 |
| 2,100 | 145 | 102.00 | 441.50 | 3,124.50 |
| 3,300 | 225 | 115.00 | 693.95 | 5,042.84 |
| 4,100 | 278 | 123.99 | 862.43 | 6,321.31 |
| 4,800 | 325 | 128.00 | 1,009.80 | 7,451.39 |

All campaigns filled the catalog between kills 4,417 and 4,446. The mean was 4,421.95. The separate deterministic test seed 757 filled it at 4,420. At 15 allocated Weapon Arts points there are 108 layouts without a capstone and 92 per capstone. The first capstone takes 11 points.

## New catalog

Base sustained DPS uses damage per pellet × pellets × magazine capacity divided by firing time plus reload time. It excludes bonuses, additional targets and the rotary barrel's changing cadence.

| Unlock level | Gun | Signature | Damage × pellets | Capacity | Base DPS |
|---:|---|---|---:|---:|---:|
| 4 | Vortex AR | Blue Current | 30 × 1 | 36 | 217.5 |
| 7 | Breaker | Crackdown | 22 × 9 | 8 | 233.3 |
| 10 | Needle | Pinhole | 213 × 1 | 9 | 260.5 |
| 13 | Cyclone | Wind Wall | 23 × 1 | 110 | 239.6 |
| 17 | Bonfire | Emberline | 26 × 1 | 46 | 243.4 |
| 22 | Grizzly | Bear Trap | 31 × 10 | 6 | 274.0 |
| 27 | Ice Pick | Clear Skies | 330 × 1 | 7 | 294.6 |
| 33 | Turbine | Jet Wash | 20 × 1 | 126 | 246.2 |
| 40 | Rook P12 | Midnight | 74 × 1 | 21 | 319.0 |
| 47 | Mako | Gut Punch | 24 × 1 | 48 | 288.6 |
| 54 | Dark Ribbon | Black Ice | 214 × 1 | 14 | 347.6 |
| 61 | Copperhead | Sunspotter | 45 × 1 | 39 | 312.4 |
| 69 | Black Violet | Rip Current | 37 × 1 | 46 | 309.2 |
| 77 | Furnace | Iron Teeth | 29 × 10 | 11 | 356.2 |
| 85 | Sea Lance | Daybreak | 258 × 1 | 12 | 366.3 |
| 93 | Jet Engine | Cyclonic | 27 × 1 | 128 | 319.3 |
| 101 | Switchblade | Cutaway | 31 × 1 | 52 | 353.8 |
| 109 | Javelin | High Water | 291 × 1 | 13 | 398.0 |
| 117 | Comet Tail | Chin Check | 38 × 8 | 12 | 402.6 |
| 125 | Resonance | Cathedral | 56 × 1 | 45 | 383.0 |
| 132 | Tidecaller | Wavecrest | 46 × 1 | 54 | 383.9 |
| 139 | Pile Driver | Shock Cone | 42 × 9 | 11 | 416.2 |
| 146 | Annihilator | Apogee | 411 × 1 | 11 | 433.9 |
| 153 | Dust Storm | Sand Blast | 32 × 1 | 130 | 377.2 |
| 160 | Maxwell | Big Draw | 169 × 1 | 11 | 410.0 |
| 167 | Dust Devil | Ambush | 29 × 1 | 53 | 374.7 |
| 174 | Firestorm AR | Indigo | 54 × 1 | 46 | 417.2 |
| 181 | Planetfall | Ground Zero | 111 × 1 | 96 | 478.4 |
| 187 | Spectral Ray | Slip Tide | 41 × 1 | 52 | 409.4 |
| 193 | Haymaker | Body Blow | 38 × 8 | 14 | 450.2 |
| 199 | Solar Wind | Heliopause | 348 × 1 | 14 | 476.4 |
| 205 | Sky Grinder | Mountaintop | 36 × 1 | 143 | 430.8 |
| 211 | Morningstar | First Watch | 64 × 1 | 48 | 452.4 |
| 217 | Marauder | Heavy Metal | 50 × 1 | 109 | 444.8 |
| 223 | Frost Fang | Bloodrush | 35 × 1 | 54 | 437.9 |
| 229 | Afterburner | Barrel Heat | 70 × 1 | 45 | 469.4 |
| 235 | Velvet Storm | Violet Hour | 53 × 1 | 57 | 483.4 |
| 241 | Earthquake | Underground | 45 × 10 | 12 | 506.5 |
| 247 | Polar Crown | True North | 474 × 1 | 12 | 522.7 |
| 253 | Overdrive | Eye of Storm | 34 × 1 | 148 | 449.3 |
| 259 | Outrider | Scout | 372 × 1 | 14 | 531.1 |
| 265 | City Lights | Urban Legend | 44 × 9 | 13 | 522.4 |
| 271 | Tribunal | Quick Justice | 213 × 1 | 14 | 520.2 |
| 277 | Eternal Night | Lunar Veil | 60 × 1 | 58 | 521.3 |
| 283 | Aurora Prime | Sunrise | 49 × 1 | 58 | 498.6 |
| 289 | Tempest 12 | Thunderclap | 46 × 9 | 14 | 535.3 |
| 295 | Zenith Rail | Pale Moon | 532 × 1 | 11 | 558.1 |
| 300 | Terminus | Final Hour | 38 × 1 | 160 | 504.6 |
