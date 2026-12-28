# Breakline · Weapons and progression

## Design

Give players an early sample of each firing style, a way to seek missing family types, and a late-game reason to revisit each style. Preserve old saves and keep the Kestrel AR and P9 Courier start. Retain the four-weapon level-one pool.

* Bungie separates unlocking a weapon pattern from developing and reshaping that weapon. Breakline follows a similar progression principle by retaining mastery, Weapon Arts, tuning and upgrades on each permanent gun. [Weapon Crafting Guide](https://help.bungie.net/hc/en-us/articles/4415502983188-Weapon-Crafting-Guide)
* Blizzard describes simplifying affixes and adding customization through Tempering and Masterworking. Here the player sees each family rule beside the model, and can use existing Link tuning and engravings to amplify specific hit conditions. [Diablo IV Season 4, Loot Reborn](https://news.blizzard.com/en-us/article/24077223/galvanize-your-legend-in-season-4-loot-reborn)

## Implementation

Append IDs 128–151 in six successive cycles of the four models. IDs 0–127 keep their catalog position, base stats and signature. Each new model gets its own armory filter. Preview geometry and finish selection use the same basename lookup. Base cycle DPS compares direct fire including reloads, before situational effects. The table lists rounded values without operator bonuses, rolls or mastery.

| Model | Arts | Unlock levels | Cycle DPS in unlock order |
| --- | --- | --- | --- |
| 22 bullpup | Automatic | 2 / 13 / 36 / 77 / 135 / 220 | 188 / 221 / 263 / 343 / 424 / 500 |
| 23 breach | Close Quarters | 4 / 18 / 46 / 90 / 155 / 245 | 164 / 185 / 257 / 368 / 467 / 556 |
| 24 ion | Automatic | 6 / 23 / 56 / 105 / 175 / 270 | 148 / 162 / 205 / 252 / 299 / 362 |
| 25 harpoon | Precision | 8 / 28 / 66 / 120 / 195 / 298 | 216 / 254 / 306 / 396 / 469 / 565 |

The burst interval is the average over three rounds. Launchers add splash to visible bystanders, and beams gain damage while held on the same target. This makes beam cycle DPS lower at baseline. Harpoons can pull and stagger light ground units. The new hit conditions check every third magazine position, 6–15 m inclusive, the final third of a magazine and stunned enemies within 10 m. Third positions and close stun checks have twice the normal signature weight. Magazine positions use ammo after firing.

Elite weapon rewards first introduce an eligible Breakline family missing from the collection. Owning a later model in that family satisfies this guarantee. With one undiscovered eligible gun left, an elite roll always grants it. Other elite rolls retain the 85% discovery chance when undiscovered choices are available. Ordinary weapon rolls retain the original 67% discovery chance and first-drop protection. Focused duplicates still use the existing counter. Level 300 Terminus remains the final unlock.

Existing normalization grows XP, rolls, finishes and Weapon Arts arrays to 152, with 15 arts slots per gun. Family discovery is inferred from ownership, so returning players need no new flags. District and beacon fields default to zero. The save tests use Unreal's in-memory serializer.

## Checks

* The source simulation replayed 128 seeds, 4,800 ordinary kills per seed, no elite or sector-clear rewards. All runs acquired the complete catalog between kills 4,417 and 4,446. Mean ownership was 16.17 at 100 kills and 87.89 at 800. Seed 757 completed at kill 4,420. These are simulation results, not expected playtimes.
* Checked all 152 names, signature names and ordered trigger pairs for uniqueness. Enumerated linked-trigger witnesses for each new weapon for every magazine capacity from stock through triple stock. Each pair can fire on a single direct hit.
* Regenerated the self-contained archive with `python Art/arsenal.py`. The Node harness `node Art/arsenal_test.cjs` passed 152 entries, 24 Breakline entries, ten class filters, four sort modes, 26 software-rasterized previews and 91,504 conditional rarity distributions across levels 1–301 and two drop modes.
* Added `Flux.BreaklineLoot` for integration testing. It covers save migration from 128 guns, a second round trip, elite discovery, level and rarity gates, trigger boundaries, Link tuning, and wrapping each new family through all five in-game sorts. Updated the pre-existing catalog tests. The Unreal integration run passed this case.
