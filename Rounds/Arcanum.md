# Fluxfall Arcanum · rounds 181–220

The two 90-second films show **Eclipse** before this expansion. The four new schools and six reactions are in **Arcanum**. See the [player guide](../Arcanum.md), [offline build planner](../Previews/Spellbook.html) and [in-engine review](../Previews/Arcanum.md).

This log counts 40 development steps. The teams worked in parallel and shared integration builds. Engine testing uses disposable profiles and synthetic input.

## Art, progression and combat

* [181–186 · Blender art and motion](ArcanumArt.md) covers the wolf silhouette, animation, spell tome, rotating rune, fireball layers, falling ice and export checks.
* [187–195 · Spell progression](ArcanumLoot.md) covers migration, two slots, mastery, 36 nodes, skill dependencies, loot distribution and catalysts.
* [196–204 · Combat](ArcanumCombat.md) covers targeting, mana, lightning, projectiles, cold, pursuit, hit accounting, loot presentation and cleanup.

## Player controls and integration

| Round | Change | Verification |
|---|---|---|
| 205 | Added a sector-owned spell simulation to the field. It runs before enemy updates and stops while menus are open. | ArcTest spends time in the menus while a tome is in the world, then checks expiry after resuming. |
| 206 | Added LT plus bumper casting and direct number keys. Plain LB, RB, E and F still control Heal and Nova. | Compare cast counters, player HP, cooldowns and XP with and without the modifier. |
| 207 | Added a spellbook shortcut and a fifth skills page. A three-by-three cursor wraps horizontally and vertically. | Exercise LT plus Up, then enter again from the first page with four stick clicks. |
| 208 | Added binding from either trigger, keyboard U/P, slot swapping and fire suppression until a held menu trigger is released. | Leave the book with RT held and check the magazine. |
| 209 | Connected school-specific buy, refund, reset and catalyst controls to the save path. | Buy and refund High Voltage, select Mirror Ice and reset only Frost. |
| 210 | Drew four hand-coded school symbols, skill links, rank pips, mastery progress, effect and requirement text, equipment and live spell stats. | Inspect ArcBook and ArcPack at the game's 1280 × 720 reference resolution. |
| 211 | Added a mana bar, four cast cards, cooldown fills, spell feedback, active storm and pack timers. | Inspect the combat captures and test insufficient mana and cooldown rejection. |
| 212 | Added four new cast sounds, mixed to 48 kHz mono signed PCM. | Reviewed the individual and converted clips. Corrected downmix clipping. Final peaks range from 22,808 to 25,226 out of 32,768. |
| 213 | Attached tome rolls to kills, bosses and gear caches. Legendary notices take priority over lower grades. | Check the first earned tome and a four-elite reward sequence. |
| 214 | Added funded trees and legendary tomes to Warden Gauntlet. Campaign saves and practice progression remain separate. | Disposable sessions check selection and persistence. The Gauntlet uses its own profile, restored on return to title. |
| 215 | Added a dedicated combat trial with isolated targets. Updated the endurance driver to release LT before ordinary Heal and Nova. | Run the new ArcCheck and the existing controller and campaign tests. |
| 216 | Added seven offscreen review frames and freshness checks. | Capture.ps1 -ArcOnly requires all seven PNG files and a successful trial. |

## Pairing, balance and planning

| Round | Change | Verification |
|---|---|---|
| 217 | Added a three-second per-enemy mark with a two-second rearm time. Only primary hits can prime or consume marks. | Check refresh, expiry, repeated shots, order independence and all six unique combinations. |
| 218 | Implemented Plasma, Conduction, Stormfang, Steam burst, Cinder hunt and Icefang on the triggering hit. | ArcTest checks live lightning into fire and a wolf pack hunting in a storm. |
| 219 | Added pair previews in the book, short reaction notices in combat and an impact ring. | Verify the in-combat names alongside the actual elemental hits. |
| 220 | Built an offline spell planner with level, specialization, catalysts, tome, presets, two slots and resonance previews. | JavaScript checks covered 168 preset cases, 888 refund paths, 1,680 stat previews, 12 ordered pairs and eight rebinds. Headless Chromium exercised the controls and checked seven widths from 320 to 1,440 pixels. |

## Reproducing the checks

Build the editor target, run `Verify.ps1`, then `Capture.ps1 -ArcOnly`. `PackageWindows.ps1` builds the Windows target, cooks and verifies it without launching the executable. Use a fresh output folder. `Rounds/BundleWindows.py` adds the manuals and both offline planners to the Windows archive. The [in-engine review](../Previews/Arcanum.md) records the results and remaining limitations.

