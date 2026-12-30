# Fluxfall | Eclipse

This cycle covers 80 numbered feature and testing rounds. The teams worked in parallel and shared integration builds. The prior [Horizons release](Shipping.md) remains separate.

| Rounds | Work |
| --- | --- |
| [101 to 120](EclipseArt.md) | Blender authoring, poses, export and reimport |
| [121 to 140](EclipseLoot.md) | Weapon catalog, mastery, item upgrades, skills and regression tests |
| [141 to 160](EclipseWorld.md) | Districts, navigation, dynamic sky, lighting, moving objects and impact effects |
| 161 to 180 | Combat, operator abilities, encounters, integration and delivery |

## Design references

[Blizzard's crafting overview](https://news.blizzard.com/en-gb/article/24077223/galvanize-your-legend-in-season-4-loot-reborn) describes reusable choices for targeting item upgrades. In Fluxfall this led to a permanent rank for each gun and a freely replaceable engraving. [Epic's line trace guide](https://dev.epicgames.com/documentation/unreal-engine/using-a-multi-line-trace-raycast-by-channel-in-unreal-engine) describes blocking geometry as a limit on a trace. Needle uses that limit when resolving its secondary hits against the game's custom enemy hit volumes.

## Combat and integration

| Round | Change | How to check it |
|---|---|---|
| 161 | Extended the campaign to 30 chapters with 300 sectors per cycle. Ten bosses appear once each per shuffled ten-sector block. Warden timing is independent. | Campaign automation covers 200 seeds over 800 sectors per seed. |
| 162 | Added Rook's six personal talents and Aegis Net. The moving field intercepts visible bolts and redirects damage to a nearby target. | Inject a bolt in range and check removal, shield recovery and returned damage. |
| 163 | Added Iris's six talents and Tidal Well. Its pulses pull ordinary enemies through walkable ground, then the collapse stuns survivors. | Check pulse damage, field status and final stun separately. |
| 164 | Eclipse banks around its target with a mirrored wing pair. It fires a crescent volley and drops a spiral of delayed hazards. | Count the first volley and rings, then compare the follow-up bolt count with the pre-attack count. |
| 165 | Citadel projects a fault line and an expanding shockwave. Its shield arms fold on impact. Critical shots break three armor segments and start a five-second damage window. | Inspect the armor meter and the charged rush. The scenario checks wave placement and dash state. |
| 166 | Ranged skirmishers evade under aimed fire. Shield-bearing Bastions move between a nearby boss and the player. | Movement uses the same swept navigation checks as pursuit. Verify the crowd in endurance play. |
| 167 | Warden durability rises after sector 15. From sector 24 a single oversized hit on a full warden stops at half health and triggers its second phase. | Apply an overkill hit and check the survivor and phase. Subsequent hits can finish it. |
| 168 | Vortex plasma jumps to the nearest visible second target within seven metres. | Compare secondary target health and check arc visibility. |
| 169 | Breaker applies a swept impulse at close range after all pellets. Its impulse cooldown is independent of Tidal Well. | Check displacement and both independent status timers. |
| 170 | Needle continues through lined-up enemies up to the first wall. | Run the same test with and without blocking geometry in the shot interval. |
| 171 | Cyclone accelerates during fire and coasts on release. The muzzle tracks the rolling barrel assembly. | Check the barrel angle and heat buildup. |
| 172 | Added the additive Corona shader for muzzle light, halo effects, concentric field markings and impacts. | The editor and Windows cook reject fallback shaders. The scenario checks the 56-effect pool limit and expiration. |
| 173 | Bolts leave fading traces. Confirmed projectile hits, explosive markers and scenery strikes drive debris, local lighting and motion. | Observe the impact surface in the combat gallery. |
| 174 | Brought the 128 gun profiles into combat with serviceable magazines, action travel, zoom and sound assignments. | The expansion trial equips the entire catalog. The Eclipse scenario separately checks the four new families. |
| 175 | Added a mastery progress bar, rarity and signature tier to the in-game HUD. Critical and distant hits award precision once per trigger pull. | Rank crossings queue a save. Other progress is included in the next normal checkpoint. |
| 176 | The controller cycles four skill pages and three Forge pages. Changing cooldown bonuses preserves the fraction already recovered. | The test purchases an engraving and a weapon skill with simulated input. |
| 177 | Marksman, Gold Rush and Deep Freeze offer late-game mastery, Alloy and crowd control opportunities. | Defeat a stunned enemy beside an ordinary unit and check the secondary freeze. |
| 178 | Each chapter clear adds 90 Alloy, 300 weapon mastery XP and an elite roll. Practice offers all weapons, extra mastery and 4,000 Alloy. | The chapter scenario tests reward timing and sector advancement. |
| 179 | Added eight aerial district views and fourteen new operator, boss, weapon and UI captures. Expanded the runtime map survey from 120 to 300 sectors. | [Offscreen test record](../Previews/Playtest.md) and [gallery](../Previews/Gallery.html). |
| 180 | Updated Windows packaging and archive checks. | [Build script](../PackageWindows.ps1) and [package verification](../VerifyPackage.ps1). The standalone executable stays closed. |

## Portable weapon browser

[The weapon archive](../Previews/Arsenal.html) reads no campaign data and uses no network resources. It includes the mesh triangles for all 22 weapon families. Drag to turn each weapon or use the arrow keys with the preview focused. Filter for the 48 new items, compare the base stats and change signature tier to see trigger bonuses. The browser uses standard tuning and does not estimate your equipped build.

Set a level and turn on **Hide locked** to see the eligible pool. Toggle **Elite roll** to see how the odds change for a cache or boss. The chart shows rarity once that particular weapon has been chosen. It excludes any previous quality you already own. The tier control shows total mastery XP and the number of Weapon Arts points at that milestone.

Run `python Art/arsenal.py` to rebuild it from the source tables and base models. Run `node Art/arsenal_test.cjs` for a script-level check of lookup, filtering, sorting, pixel output and 77,056 combinations of weapon, operator level and roll type.

## Rebuild the release zip

From the project directory, rebuild the armory and run its tests. Use `PackageWindows.ps1` to create and verify a fresh Shipping folder. Run `python Rounds/BundleWindows.py` for the default folder or add `--folder Releases/YourBuild/Windows --out YourBuild.zip` to choose another output. This updates the guides and archive in that location. The zip is checked and a SHA-256 file is written beside it.

## Limits

Endurance uses assisted targeting and temporary profiles. The map generator survey skips combat. The Blender pose tests sample the source scenes, while runtime motion is driven by C++ using the exported parts. Frame pacing, audio levels and physical controller feel need interactive review. Decorative debris bounces against the floor and some impact marks can extend past trim. The active layout and boss for an existing seed can change with this release.
