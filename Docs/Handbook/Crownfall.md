# Crownfall

In **PvE Expedition**, sign Discovery or Mastery at district **17** or at any later ordinary four-district fork. The lower line on each Warden portrait shows the court, its giant companion and your current court rank. Your first possible encounter is district **20**. A run already signed before this update picks up Crownfall at its next fork.

You can sign a Brass Isles hunt on the same card. The two island visits still take place in the middle of your route. The Warden holds the fourth district. Local Coast Run crossings stay open. Scored contracts, dedicated side trips, the practice range and the other play modes use their own rules.

## Choose a gate

Open the map with **D-pad Right** or **M**. Look for **S**, **A** and **L** near your starting area. Walk into the corresponding open arch and pause inside for **0.3 seconds**. No button, key, currency or item is required. Walking away before it locks leaves the choice open.

| Mark | Crest | Immediate help at rank zero | While fighting the Warden |
| --- | --- | --- | --- |
| S | Salvo, gold crosshair | Load 32% of a magazine | Deal 8% more damage on critical hits |
| A | Arc, blue lightning bolt | Recover 22 mana and trim 1.25 s from both equipped spell timers | A paid spell shortens the class power timer by 1.25 s, once a second |
| L | Lance, pink crossed blades | Recover 8% of maximum health and trim 1.25 s from the dash timer | Deal 16% more melee damage |

Only the first gate you use locks in. The first warning closes the gates, then all three reopen after the blast or interruption. You can return to the same gate for another refill or switch for a bonus star. The second attack closes them for the fight. Your last selection continues until the Warden falls.

You can ignore the gates and still earn a ring. The table below marks that default in **bold**. The gates grant no permanent resources on a failed attempt. All three reopen on retry.

## Fight the pair

The giant shares the Warden's health. Their two major warnings appear near 88% and 46% health when there is room for an attack. A high-damage build can finish the fight before both warnings appear.

**Shoot the bright dial** on the giant while it charges. Three separate critical hits interrupt a warning. The Warden's usual weak spots still work. Pellets in one shot count together. An obscured giant withdraws in tight quarters, leaving the Warden and the floor warnings visible.

**Or step clear of every circle.** The direct route out of the center is checked against walls, height changes and overhead clearance. A direction appears while you face a usable lane. Once you move, watch the actual circles and the SAFE indicator. Safe ground for this blast can still be in range of other enemies. If there is no clear lane, the Warden uses its familiar line pattern.

| Companion | Court | First call | Finale | Salvo ring | Arc ring | Lance ring |
| --- | --- | --- | --- | --- | --- | --- |
| Ray Regent | Prism Reach | Vane split | Sun fork | Matchlock | **Wellstone** | Resonance |
| Ray Regent | Mirror Shoal | Skate turn | Double reef | Dragon tooth | Eclipse | **Beacon** |
| Ash Locomotive | Coal Lift | Rail fan | Switchback | **Rook** | Twin suns | Briarheart |
| Ash Locomotive | Ember Mile | Cinder hook | Iron viaduct | Slipknot | **Last light** | Seawall |
| Tide Bell | Bellgarden | Peal | Petal crown | Night pool | Daybreak | **Scarlet seal** |
| Tide Bell | Lantern Trench | Pearl dive | Spiral wake | **Resonance** | Scarlet seal | Breaker's oath |

Follow either lane for six consecutive Keeps to see all six court offers. Switching lanes can change the order. A retry keeps your signed route and court.

## Secure the prize

Clear the Warden **and every remaining escort** to bank the ring, ring XP and Alloy in addition to the normal contract reward. Check the **Crownfall** row in the sector report. A duplicate improves your existing ring up to the level and rarity limits. Your worn rings, saved outfits, dyes and skill points stay as you set them.

Each court tracks its own stars. The first star comes from victory. Gain another for escaping or breaking both warnings without getting caught, and another for using two different gates. Court ranks unlock at **1, 3, 6, 10 and 15 stars**. Each rank adds four percentage points to the Salvo refill, four mana to Arc and one point to the Lance heal. It also increases the damage bonuses and the time removed from cooldowns.

Ring drops start at Rare when your operator level allows. Court ranks two and four raise the guaranteed tier. Avoiding both warnings raises it again. Mythic rings require operator level 45 or above. Clearing a maxed court can still earn Alloy and train rings that need XP.

## Development

The standalone C++20 probe in Art/CrownfallStudy.cpp checks real contract and island rules, regional seeds, six complete court offers, every ring, attack clearance and joint motion. Pass a destination filename to export the 30 Hz animation samples. Compress that data with zlib level nine to rebuild Art/CrownfallCycle.z. Art/Crownfall.py generates the meshes and Blender armatures. Art/CrownfallAudio.py builds the 24 original effects. Art/CheckCrownfall.py validates the bank, and its --scene option runs in background Blender to reopen the source scene and compare all 10,860 animated joint positions.

The native test is Flux.Expedition.Crownfall. The offscreen trial uses -FluxTrial -FluxCrownfall -FluxSiege -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60. Add -FluxShots to capture the six route offers, gates, maps and attack phases. The trial advances past intervening rooms and stages the Wardens on their real regional maps. Award checks use transient memory copies.
