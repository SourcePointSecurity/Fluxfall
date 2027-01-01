# Fluxfall field manual

[Quick start](README.md) · [Controls](#controls) · [Operator builds](Skills.md) · [All eight spell schools](Arcanum.md) · [Saves](#progress-and-saves) · [Building from source](#development)

## Guide index

- **First deployment** — [Choose a partner](#bring-a-pet), [practice range](#try-a-build-in-the-proofroom), [combat controls](#controls), [first district boss](#broadside)
- **Gear** — [Gunsmith](#gunsmith), [Kit Bag](#kit-bag), [melee](#melee), [armor sets](#choose-an-armor-set), [Highwater](Highwater.md)
- **Powers** — [Pet builds](Partners.md), [newer operators](Daybreak.md), [Canticles](Arcanum.md#canticles), [Waymarks](#waymarks)

- **Builds** — [Paths](Paths.md), [Lyra and Beryl](Starfall.md), [Echo and Ferris](Afterimage.md), [Lens techniques](Lens.md), [Relics](Relics.md), [Grafting](Rootwake.md)
- **Loadouts** — [Glassworks](Glassworks.md), [Elemental guns](Lodestar.md), [Attachments](Prismforge.md), [Quickdraw and Foundry Hold](Ironwork.md)
- **Encounters** — [Squad orders](Orders.md), [Whitecap](Whitecap.md), [Strongboxes](Galleria.md), [Railheads and the field dossier](Breakwater.md)
- **Release guides** — [Pathfinder](Pathfinder.md), [Crosswind](Crosswind.md), [Solarium](Solarium.md), [Headwater](Headwater.md), [Heirloom](Heirloom.md), [Motion and clarity](Studio.md), [Launch](Launch.md)
- **Offline** — [Gallery](https://sourcepointsecurity.github.io/Fluxfall/guide/#screens), [Atlas](https://sourcepointsecurity.github.io/Fluxfall/guide/#atlas), [Workshop](https://sourcepointsecurity.github.io/Fluxfall/guide/#workshop), [Crew](https://sourcepointsecurity.github.io/Fluxfall/guide/#operators), [Arsenal](https://sourcepointsecurity.github.io/Fluxfall/guide/#weapons), [Spellbook](https://sourcepointsecurity.github.io/Fluxfall/guide/#spells)
- **Behind the scenes** — [Launch images](../Albums/Launch.md), [Development notes](../../Rounds/Launch.md)

## Flight deck and field routes

In the campaign open **Map** with D-pad right or M. From the main map use **L3 or T** to cycle navigation targets, **D-pad down or L** to open the field dossier, and **RB or K** for the hunt brief. Close the active panel before choosing a different objective.

**Cisterns** have two overlapping floors. Click **R3 or N** on the map to cycle layers. Use **D-pad up or U** to cycle valve pins when the optional quest is available. At the inlet, stand still, release aim and then hold LT or right mouse for 1.1 seconds without firing. Redo that action at one destination. Choose the lower valve to improve the equipped gun or the upper valve to improve the school in the left spell slot. Claiming either closes the other.

**Skyvault** has 24 districts. Use A or Space on a launch pad while facing the destination. Land on both upper decks by powered launch in any order for the route stamp. Two different routes in the same region unlock that region's finish. Regular ramps remain available.

Choose Campaign, PvE Expedition, Endless Swarm, [Outlands](Outlands.md) or [Lifeline](Lifeline.md) on the title screen. Use the stick, D-pad or arrows and confirm with **A or Enter**. Choose one of ten slots, then pick an operator. **B or Esc** goes back one screen. Each of the 50 slots keeps its own operators, build, inventory and progress. To continue a Highwater character, return to the same mode and slot. Saves from before numbered slots use slot 01. Lifeline and Outlands each start with ten empty slots. Choose an empty slot to try a different build. See [Journeys](Outrider.md).

**Delete a character** by highlighting an occupied slot and pressing X on the controller or Delete on the keyboard. Check the mode, number, operator and level. A or Enter keeps the slot. Press X or Delete again after the prompt unlocks to clear the slot for a new character. You can also click the buttons. Both checkpoints are backed up under names starting with `Deleted_` in the SaveGames folder. There is no in-game undo.

On the flight deck, browse operators with **LB / RB** or the left and right arrows. Rotate the model with the right stick or **A / D**. Check the power and cooldown below the model. Browsing leaves your campaign choice untouched until you deploy.

**Whitecap** adds 16 ice districts and a shuffled deck with no consecutive repeats. Sprint on a blue lane and aim to brake. Stand beside a heater to carry warmth into the cold front. In sector 3 and beyond, open Map with D-pad Right or M and use LB or Q to track a survey site. Scan up to three instruments and choose a reward. See [ice and survey rules](Whitecap.md).

**Lens techniques** add four two-way choices for each specialization. Open Skills with D-pad Up or K, then View or Backspace. Choose a sequence starting at level 8 and follow the wrist dial. Release LT before pressing the indicated ability. See [Crossfire, Sanctuary and Parallax](Lens.md) for builds.

**Quickdraw** can carry six favorite weapons on an optional wheel. Open Armory → Forge → Quickdraw with Menu, L3 and View or Tab, T and Backspace. To defend the press for Alloy, open Map with D-pad right or M, then use Y or C for **Foundry Hold**. Check the [controls and reward rules](Ironwork.md) before you commit.

**Brambleheart** marks two pods in amber. Shoot both before it strikes to expose the iris, then choose between extra damage and a quick trip to a nearby flower for mana. The new Amber seed relic turns a spell cast into a defensive position. Pair a core with a different rank 2 relic in [Grafts](Rootwake.md) to mix their effects.

**Prismforge** opens from Armory → Forge. Use Menu, left stick click and RB, or Tab, T and K. Find eight permanent components starting in sector 8 and swap them freely. A rail can tighten spread while a coupler rewards a particular firing pattern. [Compare example pairs](Prismforge.md)

**Wind streets** cross the new aqueducts, mountain works and monasteries. Face the arrows on a launch pad and tap A or Space. Steer left or right during the flight. Release and tap jump again to brake or aim at the lane's ring during the middle of the flight to transfer to the cable. A successful transfer restores up to 8 mana. Check the [atlas](https://sourcepointsecurity.github.io/Fluxfall/guide/#atlas) for launch points, doors and caches.

**Field Orders** start in sector 5. Watch for a diamond over a squad officer. Move to the edge of a Crossfire, stun the leader of a Screen Push or hide from a Cover Relay. Breaking an order scatters the squad and restores up to 18 missing mana. [Read the field guide](Orders.md)

**Breakwater** adds 24 rail districts. Sprint through a switch during the warning to turn the track against a horde. D-pad down or L on the operator screen opens the guide. On the map, the same control opens the 18 field dossiers. See [three boss counters and two relic powers](Breakwater.md).

**Afterimage** adds two operators. Echo replays gunfire from your previous route. Ferris can hit several targets with one blade and catch it for a shield. See [abilities, controls and builds](Afterimage.md).

**Galleria** introduces furnished interiors, signs for the four trades, a choice of two strongbox rewards and more deliberate enemy behavior around doorways. [Read the field guide](Galleria.md).

**Lodestar** adds four elemental weapon families. Start with Sundog at level 4, Chasm at 8, Bellvine at 12 and Krait at 16. Turn direct hits into spell recovery with Conduit after 60 marks or choose extra mana. The last Krait variant opens at level 900. See [firing and upgrade rules](Lodestar.md).

**Glassworks** adds 48 guns. Try Duet, Hailstone, Shiver and Diadem in the Gauntlet. Learn their techniques in the [Glassworks guide](Glassworks.md). The last of the new variants opens at level 720.

**Crew paths** open with RT / P from Crew. Choose an opening at level 2, a style at 8 and a finish at 18. Use D-pad down / Z to cast, fulfill the action in eight seconds and press the power button again when primed. [Choose a path](Paths.md)

**Windlass rings**

Aim at a blue floating ring, jump with A or Space, release, then tap again while airborne. A bright segmented lead and twin floor chevrons show a viable flight. Left stick or movement keys steer across the route. Let go of the stick to relax toward the centre. Tap jump a third time to brake and drop, or use dodge as usual. Normal release carries speed into the landing. A confirmed gun hit from the blue portion of the flight restores up to 12 mana once. The repeated-tap interaction also accepts the existing keyboard Enter binding. The optional rings never become mandatory objectives.

Controller lab has a Y / G **Ring assist** toggle. The larger controller cone is 15.5 degrees. Aiming down sights, firing, turning the option off, or using the keyboard limits selection to 6 degrees. The cone has a minimum upward angle, never pulls the view and does not change the enemy aim settings. Both classic and radial profiles are supported. The lab reset restores the default enabled state. The controller options layer handles persistence, and Proofroom's existing temporary settings backup includes this flag. `-NoSlipstream` turns off deployment entirely.

**Menu / Tab → X / R** opens the boss relic collection while in the field. Use **A / Enter** to equip an owned relic or **Y / C** to aim the bonus every fourth boss kill at one specific drop. In the Gauntlet, **Y / C** lets you challenge a particular boss instead. Read the [relic guide](Relics.md) for ranks, effects and timing.

**A / Space** deploys in your selected journey. **Y / G** starts Warden Gauntlet, a practice mode with all 1,400 guns, ten rank 8 [armor sets](#choose-an-armor-set), 12 standard finishes, 4,000 Alloy, six cores and nine personal talent points. Your level 300 operator has all five doctrine rows open and at least 24,000 mastery XP on each gun. Spend your points, open the armory and choose a gun. Gauntlet skips normal sectors and keeps the campaign separate. Close Skills, open Relics with **X / R** and press **Y / C** to choose one of [72 Warden fights](Wardens.md). Return to the title from the armory with **View / Backspace**. At the title, press **B / Esc** and then **A / Enter** to save and exit.

## Bring a pet

A new Campaign slot starts with **Nori**, a healer. PvE Expedition starts with **Cirrus**, a hawk that marks targets. Endless Swarm starts with **Tock**, whose lightning jumps between enemies. Try **Faro** to interrupt a charge or **Gasket** to feed your magazine. On the operator screen click the left stick or press **P** to cycle partners, including **Solo**. Deploy to confirm. A returning slot keeps its last choice.

In a live journey, open **Skills** with **D-pad up / K**. On any of the first four pages press **RT / P** for Pets. Choose a pet with **LB / RB** or **Q / E**, then press **Y / C** to call or dismiss it. Use **A / Enter** to train a skill. Each pet has three trees and can reach bond 12. Open paired perks with **L3 / T**. Six points in a branch teach a [two-action technique](Partners.md#learn-a-technique). At bond 12 you can run two. The [partner guide](Partners.md) explains the branches and spell links.

To see a partner in action, complete any contract selection and find a group of enemies. Cast a spell while one is in clear view. During the next five seconds, a ready pet can answer with an upgraded assist. The gold line shows when another link is available. You can also try this in the [Spell Garden](RangeHouse.md#spell-garden). At the loan desk, press **R3 / G** and choose a partner.

## Star Loom and Ward Bell

[Compare Lyra and Beryl](Starfall.md) or [plan their advanced talents](https://sourcepointsecurity.github.io/Fluxfall/guide/#operators). Choose a hero in Crew with **D-pad left / J**. The operator power is **D-pad down / Z**.

## Choose an armor set

Open Crew with D-pad left or J. Press the left stick or O to inspect armor. Reef is already yours. Equip it to soften heavy hits, or wait for the first clear to try another style. The small panel above your operator shows readiness, remaining guard, damage blocked and recovery time.

| Control | Result |
|---|---|
| D-pad or arrows | Browse ten permanent suits. The highlighted card is a preview. |
| A or Enter | Equip the preview. Choose the already-worn item and lining again to remove it. |
| LB / RB or Q / E | Preview the standard lining and its two alternatives at rank 3. Confirm with A. |
| Y or C | Set or cancel a standing order for a specific suit. |
| X or R | Quote the exact Alloy needed for the next rank. Confirm separately with A or Enter. |
| B or Escape | Cancel an offer or go back to Crew. |

The second and third linings are free, reversible alternatives. Changing suit or lining ends its current protection and preserves recovery. Your ordinary shield absorbs damage first. A guard absorbs the remaining damage until spent or expired. It cannot refill through a build swap.

### Suit effects

| Suit | At rank 1 | Alternate linings at rank 3 |
|---|---|---|
| Reef | A hit threatening 10% of max HP loses 48% of its damage. Ready every 7s. | Shallows catches smaller hits more often. Breaker saves a stronger block for hits of 18% or more. |
| Skiff | Dash for 2s of +16% movement and 21% less damage. Ready every 5s. | Rudder extends speed to 3.5s with less protection. Hull is slower and tougher. |
| Lantern | A successful equipped spell grants 10% max HP guard for 4s. Ready every 7s. | Long glow trades capacity for 8s of cover. Hot wick packs more into 1.8s. |
| Ballast | Stand still on the ground and aim for 0.7s. The next hit triggers 27% protection for 3.5s. Ready every 6s. | Gimbal allows slow walking. Anchor takes 1.25s to brace and resists more damage. Breaking stance ends the effect. |
| Tideslip | A shield break or a hit that would leave you at 40% HP or less gives 3s of 26% protection and 20% speed. Ready every 10s. | Riptide triggers earlier and moves faster. Ice wall trades speed for protection. |
| Foundry | Finish a reload that refills half a magazine below 80% health for a 13% max HP guard lasting up to 8s. Ready every 10s. | Bellows needs only a quarter of a magazine. Crucible needs three quarters and grants a larger reserve. |
| Harrier | A gun critical grants a 10% max HP guard for 2.6s. Ready every 6s. | Perch gives longer, lighter cover. Talon concentrates more guard into 1.45s. |
| Accord | A pet assist gives 21% protection and 14% speed for 3s. Ready every 6s. | Chorus favors movement. Unison favors protection. |
| Cinder | A kill gives 18% protection and 16% speed for 3s. Ready every 7s. | Kiln trades the speed boost for more protection. Slipstream favors speed and duration. |
| Orbit | Take a hit with at most 20% of a magazine left to gain 29% protection and 17% speed for 2.7s. Ready every 8s. | Wide arc triggers at 35%. Eclipse needs an empty magazine and gives stronger cover. |

For a mobile spell build, use Skiff to cross a gap while your second spell recovers, or use Lantern to cover the cast itself. Ballast and a long spin-up weapon reward holding a lane. When a route often forces movement, Tideslip offers a way out of a bad shield break.

### Earning upgrades

Every campaign clear deposits one part. Every fifth clear deposits two. A scheduled order takes priority every third clear. Regular drops look for a missing suit first. Parts divide across two suits when a double drop would otherwise overfill the first. After the entire collection is full, excess parts pay 8 Alloy each up to the currency cap.

| Rank | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|
| Total parts | 1 | 2 | 4 | 6 | 9 | 13 | 18 | 24 | 31 | 40 |
| Character level | 1 | 1 | 3 | 12 | 30 | 65 | 150 | 300 | 450 | 600 |

Parts earned early stay banked. Crafting a first suit costs 55 Alloy. Subsequent upgrades cost 14 plus three times current rank per missing part. You never need to spend Alloy to complete the collection. Confirmed purchases are permanent.

At the armor rack press **right stick / I** to inspect a plate. Rotate and tilt it with the right stick. Press **Y / C** in this view for a fitting on your current operator. Back out to the rack to place an order or equip the suit. The preview leaves your build and currency alone.

## Use the current halls

The eight Undertow districts introduce two long indoor halls each. Follow the moving arrows as the 1.9-second warning ends, then sprint with the current. You get 56% more speed while traveling along it for up to 3.6 seconds. The same flow catches incoming bolts and briefly staggers regular ground enemies. Use the opening to rush through, or shoot from an upstream window. The open firing slit changes sides as the pressure falls. Melee attacks, beams and area damage can still reach you.

## Five Kiln techniques

In the armory, move four filters left from All to browse the Kiln group. Keep moving left for the individual families. The first new family becomes eligible at level 2. Open the Salvage desk to look for an eligible family you are missing, or try them all in the Proofroom.

| Family | First gun | Levels for its eight variants | Technique |
|---|---|---|---|
| Cadence | Meter .45 | 2, 14, 38, 81, 149, 243, 348, 452 | Release, then tap in rhythm for +45% damage. Holding fires at baseline. |
| Bellows | Firegrate | 4, 22, 50, 94, 168, 267, 374, 485 | Aim for 0.43 s after raising the gun. Firing keeps full spin for about +27% fire rate. |
| Cleaver | Tin Snips | 6, 26, 59, 108, 184, 286, 398, 520 | Aim until both fans converge for +12% damage. |
| Trident | Rowan C3 | 8, 30, 64, 119, 196, 308, 432, 558 | Tap once per burst. Land all three on one enemy for +50% on the last bullet. |
| Pitch | Coal Tar | 10, 34, 73, 131, 213, 327, 446, 600 | Stick an enemy for +20% direct damage. The fuse lasts 0.67 s. |

A technique hit earns one Temper mark on the gun that fired it. A full fan or burst can earn one mark, and attaching a charge can earn a mark even if you change guns before the explosion. Splash, misses and practice are excluded. At **5, 20, 60, 150 and 360** marks you gain a rank. From MK 3 onward, meeting both signature conditions on the same hit restores one mana per rank. Keep the gun equipped until impact. There is a shared 1.25-second recovery.

## Gunsmith

In combat or the practice range, hold **LT** and press **D-pad right**, or press **N**. In the armory, highlight a gun and use **L** or click **Gunsmith**. Each of the 1,400 guns accepts **15 hardware sockets** plus free reticle, tint and charm slots. The range loan includes all 120 parts, all eight charms and 12 fitting points.

1. Pick a socket with up or down. Press a bumper to jump three sockets. Use left or right to compare parts. Eight choices sit beside the factory setting.
2. Press **A / Enter** to add the part to the draft. Press it again on a drafted part to remove it. If you need a part, **R3 / R** opens the crafting offer. Check the cost and remaining fitting points before you confirm.
3. Press **X / F** to install the draft. For three saved plans per gun, use **L3 / P**. This screen uses **X / F** to write a plan and **A / Enter** to select one.

Rotate the preview with the **right stick**, **WASD** or a mouse drag. Press **Start / I** for a closer look, then **X / Z** to zoom to the selected socket. With a trigger, sling, buffer spring, sensor or throw lever in the preview, **RT / T** cycles the mechanism. Return to the parts screen before using **RT / T** to track a drop.

On the parts screen press **LT / U** for skins. Preview any finish on the draft and compare with the installed gun using **Y / C**. **A / Enter** applies an unlocked skin to this weapon. **X / F** on the parts screen still installs the draft separately.

Try **Open iron** and **Reflex** on the same rifle in the practice range. Keep the target and distance constant, then compare the time to your first hit. A fitted sight changes the physical housing as well as the view down the gun. In a live slot the last two fitting points unlock at weapon **MK 12** and **MK 18**. See the [Gunsmith guide](Gunsmith.md) for builds and design codes, or compare two setups in the [offline planner](https://sourcepointsecurity.github.io/Fluxfall/guide/#gear).

## Melee

Press **R3 / X** to strike. Chain three attacks for a heavy finisher, or dodge into a heavy attack. Open the melee locker with **LT + D-pad left / B**. Select a family with **LB / RB** or **Q / E**. Each of the 30 families starts with one weapon and has twelve variants, for 360 weapons in total. Press **RT / F** in the locker to compare the two [techniques](EdgeArts.md) for your family. Use **A / Enter** to equip a weapon and **Y** to see that family's skills. Hits, finishers and kills train the family.

Use **R3 / L** in the locker to switch the controller layout. **L3 / T** toggles single presses and hold-to-repeat. With the optional Quickdraw wheel enabled, **R3** opens the wheel. Hold **LT** and click **R3** for the action normally bound to the stick.

| Layout | Strike | Crew | Nova |
| --- | --- | --- | --- |
| Default | R3 | D-pad left | RB |
| D-pad | D-pad left | R3 | RB |
| Bumper | RB | D-pad left | R3 |

**LT + RB** always casts the right spell. Use the practice range's **Close** activity to check your reach and timing at two metres.

## Kit Bag

Open Gunsmith in the field with **LT + D-pad right** or **N**, then press **Y / K** for **Kit Bag**. Finish or discard any pending Gunsmith changes before switching. The bag keeps your favorites and eight gear combinations in the current save slot.

Try equipping a rifle, a shield plate and a hammer for a boss. In the **Kits** tab choose **Warden** and press **X / F**, then **A / Enter** to save. Return with a crowd-control setup and save it under **Horde**. The names are suggestions, so you can use any of the eight kits for any fight.

| In Kit Bag | Controller | Keyboard |
| --- | --- | --- |
| Choose Kits, Guns, Armor or Melee | LB or RB | Q or E |
| Select a row or change page | D-pad up or down, left or right | Arrow keys |
| Star an item or save equipped gear in Kits | X | F |
| Show only starred gear or return to all items | Y | K |
| Find equipped gear | Click left stick | T |
| Cycle armor linings from rank 3 | Click right stick | L |
| Equip or confirm | A | Enter |
| Cancel or return to Gunsmith | B | Escape |

The **Now** and **After** columns compare the selected item or kit with your equipped gear. To equip, press **A / Enter** twice. You can cancel before the second press. A kit recalls your gun, Gunsmith parts, Prismforge pair, armor and lining, and melee weapon. It follows upgrades as you earn them. Your operator, skills, spells and pet stay the same. Missing parts block the entire switch.

Gun stars match your Armory favorites. Once two guns are starred, **Y / Q** in combat cycles among them. Removing a star or replacing a kit keeps every owned item. Kit Bag changes made in practice disappear when you exit.

## Save a build

In play, press **D-pad left / J** for Crew. From either Crew page use **View / Backspace** for Loadouts. Try keeping an Arcanist storm setup for crowds and a long-range Gunner for bosses.

| In Loadouts | Controller | Keyboard |
| --- | --- | --- |
| Choose one of four slots | D-pad up or down | Up or down |
| Choose a label | D-pad left or right | Left or right |
| Rename an existing slot | Y | C |
| Save the current build | X | R |
| Compare specific skill choices | LB / RB | Q / E |
| Apply, or confirm replacement | A | Enter |
| Cancel or return to Crew | B | Esc |

A build recalls your operator and specialization, skill allocations, gun and Workshop choices, spells, catalysts, focus, companion form and gift, armor and relic. New builds also store the Gunsmith fit, Prismforge components, melee weapon and its family skills. The build uses your current gear strength. Loot, new experience and upgrades stay yours. The comparison includes reload time in its sustained DPS estimate. It excludes temporary powers, conditional bonuses and spell damage.

Wait for active attacks, powers, dashes, reloads and projectiles to finish before applying a build. Cooldowns, missing health and spent ammunition carry over. If you opened the Proofroom or Gauntlet, practice changes last only in that practice session.

## Read the weather and the spells

Look for snow on the high roads, copper embers near the foundry and pairs of drifting sparks in the warmer districts. Rain leaves rings on exposed ground and falls from roof edges. Doorways and station roofs give visual cover. These effects do not change accuracy or damage.

The rich setting is on by default. To use fewer effects, append `-FluxWeather=1` to a Windows shortcut target. Use `-FluxWeather=0` to remove the precipitation and its sounds or `-FluxWeather=3` to use the older weather. **LT + LB / 1** and **LT + RB / 2** cast equipped spells. A successful cast forms a school-specific symbol above the palm. Use `-NoArcShow` to turn off the additional casting geometry.

## Tune your controller

Open **View / O** from the title or in play, then switch pages with a bumper or **Q / E**. Use the D-pad or arrows to change rows and values. **B / Esc** saves and closes. Press **X / R** twice to reset just the controller page. Changes in the Proofroom disappear when you leave the range.

**Settings** opens with X or R from the main Control Room page. Change values with left and right. X or R tests the sound mix. Y or D previews defaults. A or Enter applies the displayed values. B or Esc discards the draft. The Effects volume slider affects nonambient sounds. Display controls include frame cap, VSync and render scale. Display mode and monitor resolution stay unchanged.

On the **Controller Lab** page X or R twice resets the pad profile. R3 or H switches Focus. Y or G switches Ring assist. Test the triggers and sticks on the live display before deploying.

Classic is the default and uses the dead zone on the first page once per axis. To tune each stick independently, switch the first row to **Radial** or measure the resting position of the sticks.

Press **L3 / C** in Controller Lab and let go of both sticks. After the settling period the game measures the largest drift on each side. It rounds up and adds three percentage points of clearance, with a minimum of 7% and a maximum of 30%. If a stick moves more than 27% or the pad disconnects, retry the measurement. Accept with A or Enter or dismiss with B or Esc. Accepting switches on Radial and keeps your curve, aim speed and inversion.

For immediate turns, set **Look / curve** to **Quick** in Radial mode. It skips smoothing while keeping your dead zone and aim speed settings. Use Balanced for a softer start.

The operator screen has an **Invert Y** button. Click the right stick or press I there to toggle vertical look. You can also change it in the Control Room. Invert Y only affects the right stick during camera control, including when looking through a scope.

Controller Lab reports signal losses and controller resumes since launch. If an active pad drops out during a fight, health, movement, ammo and enemy attacks pause. Interruptions shorter than 0.3 seconds resume automatically. If the pause prompt stays on screen after the device returns, release A and the triggers and press A. Use Enter to continue with mouse and keyboard. Windows must report a usable controller before the game can restore pad input.

1. Rest both sticks. Raise each inner dead zone just until the green diamond stays centered. The white square shows what Unreal receives.
2. Trace a full circle. Lower *Full speed at* or *Full turn at* until the outer circle is reachable comfortably in every direction.
3. Try Precision for steadier small corrections or Quick for faster turns. Balanced and Linear provide two more options. Check the curve and raise your sights on a target in the range. Radial assist responds to deliberate stick motion. It stops at rest. Set strength to zero to turn it off.
4. Try toggle sprint to run without holding the left stick down. Click again, aim, change weapons or open a menu to stop. Release both sticks and triggers after calibration.

## Choose the next reward

Open the armory with **Menu / Tab**. Let the right stick return to the center. Flick it left or press **N** to compare three offers. Highlight a card with the D-pad or arrows and press **A / Enter** to reserve that weapon. The choice survives a retry. **X / R** clears it. **B / Tab** returns to your inventory.

Your next eligible elite reward delivers the gun or improves your existing copy. Level gates, guaranteed introductions to new families and every third focused duplicate can delay a request. They leave it active. You can receive one reserved drop per sector. Press **A / Enter** on the receipt to inspect your prize before equipping it. Ignore the offers to keep the usual loot rolls.

## Catch a moving shield

On the map, find one of the two stations marked **S**. The sign counts down to the next pass. When the ring lights up, stand inside for up to 4.4 seconds of cover against incoming bolts. You can keep shooting. Move out of melee range and dodge beams, ground strikes and blasts as usual.

| Line | Where to fight | Time between passes |
| --- | --- | ---: |
| Switchyard | Break pursuit among tall freight stacks | 20 s |
| Arcglass | Cut behind the seats or cover a long aisle through the vaulted concourse | 18 s |
| Levity Quay | Snipe from a raised pier, then retreat through a winch room | 24 s |
| Summit Cable | Use the switch houses as cover between ground crossings | 22 s |

For lower-detail transit vehicles and kiosks, add **-LiteTransit** to the launch options. The crossing times and shielding are identical.

## Try a build in the Proofroom

Press **X / T** or click **Practice Range** on the title screen. You can try all 1,400 firearms before creating a save. On the operator screen, **X / T** gives you a choice between that level-100 loan kit and a disposable copy of your build. Both discard changes and scores when you exit.

1. Use up and down for the activity and left and right for distance. The bumpers or **Q / E** move between weapon families. Flick the left stick sideways or use Page Up and Page Down to skip eight families. Click the left stick or press **V** for the next variant. Release the trigger and press **A / Enter**.
2. The first attack starts the clock. **Single**, **Strafe**, **Pierce** and **Cluster** measure ten seconds of damage including reloads. Try **Reflex** for quick pop-ups, **Headshot** for precision, **Pursuit** for tracking, **Horde** for five rushes or **Close** for melee. Each challenge lasts 20 seconds.
3. Open the desk with **D-pad right / M**. Press **X** at the desk to switch between two result slots. Pick a different weapon or spell and use the same activity and distance to compare your damage and accuracy. Press **Y / R** to replay a completed kit.
4. Press **View / Backspace** at the desk to leave. The range uses its own inventory and pays no rewards.

For free practice, press **R3 / G** at the loan desk to open the [Spell Garden](RangeHouse.md#spell-garden). Select two spells, a pet and one of three five-target layouts. Use **A / Enter** to start and **D-pad right / M** to reopen the desk. Your completed A/B comparisons stay intact. **R3 / G** at the Garden desk takes you back to the loan kit.

During a challenge, the amber signal marks the plate to hit. Green means you scored. Multiple pellets landing in the same scoring window count once for that plate.

| Challenge | Goal | Technique |
| --- | --- | --- |
| Reflex | Tag 16 pop-ups | Center your aim between targets. Later windows get shorter. |
| Headshot | Make 10 critical hits | Correct a body hit while the target is still up. |
| Pursuit | Score up to 40 tracking points | Land a hit every half-second. The signal changes lanes every two seconds. |
| Horde | Tag 20 advancing targets | Five rushes grow from two plates to six. Try splash damage. |
| Close | Hit 10 plates at two metres | Strike with R3 or X as the next target rises. |

## Read the new districts

**Tideglass Terminal** has parallel baggage tunnels under suspended ferries. Take them when the boarding lanes get too hot. In **Meridian Forge**, check the far corner before crossing the road between the two casting halls. **Choir Vault** rewards a long-range weapon down the nave. Its side doors give shotguns a shorter route. In **Parallax Exchange**, circle the chart tables to get behind the market stalls.

Each has five pads marked **Step for cover**. Walk onto the arrow to raise a screen. The screen blocks shots **both ways**. Step around the side to return fire. Listen for the warning as the four bars go out. The screen drops after about four seconds. Leave the pad to let it recharge.

## Follow the violet mark

A marked enemy offers an optional hunt. Open the map with **D-pad right / M** and press **RB / K** to see the methods that count in this sector. **A / Enter** on the brief hides or restores the hunt markers in combat. It keeps counting either way. Go back to the main map to start or cancel a relay run.

- **Bronze** pays 8 Alloy for your first marked defeat.
- **Silver** adds 60 mastery XP after two marked defeats with at least one qualifying finish.
- **Gold** gives an elite weapon roll and one Spark when you defeat at least three marks and use two different listed methods on separate targets. Try a close-range finish, then a critical hit in the first sector. A later mark can complete the pair if you miss.

Each tier pays once per sector. A retry retains the rewards. It resets which enemies are marked and which methods you've used.

## Hunt the specialists

Watch for the [Kiln Crab and Needletail](ShellBeasts.md) on reinforcement waves 2, 5 and 8. Shoot the crab's raised boiler or the aperture at the top of the Needletail's spine to interrupt its attack. The exposed machine takes 35% extra damage. Pet marks and elemental effects make the break easier.

Look off the centre lane for the [Ram Jack, Rime Bell and Arc Reel](Pressureworks.md). Shoot a jack to slam enemies into cover, a bell to pull them together or a reel to bank an electrical hit around a corner. Each machine can fire once.

The [Coal Ferry and Storm Ray](ConvoyGiants.md) can arrive on Expedition wave 7 or the second surge of Swarm from sector 2. Interrupt the lit vent or hanging relay in two different health stages for extra springs or Alloy when you clear the district.

On wave 4 of Expedition sectors 3, 7, 11 and every fourth sector after that, listen for the [Glass Marshal](GlassMarshal.md). Hold your position until its second chime, then dodge the combined blast. Break the lit lens during its volley warning. Pull off both counters for a larger contract reward.

From sector 18, [Chainwright and Cinder Heron](WakeEngines.md) can join Expedition wave 6 or the first Swarm surge. Shoot a flying anchor or parry it with a blade. Against the Heron, shoot the brightest fire seed before it drops. Stop two for a better clear reward.

In regular Expedition districts, [Thread the Gate](ThreadGate.md) offers up to 12 Gunsmith springs on a clear. On waves 3, 6 and 8, watch for brass posts. Hit enemies across the amber opening or run between the blue arrows. Each gate is optional.

Starting in sector four, look for three enemies that change which target you want to take out first.

- **Prism** projects a blue shield over an ally. Flank the panel, break it with sustained fire or interrupt the projector.
- **Weevil** lobs a charge that pulses three times. The charge stays live after the shooter falls. Move out of the ring and let it finish before you return.
- **Sentry** holds you in its sights. When the warning changes to **Locked**, strafe across the line or get behind cover.

For a guaranteed route to legendary spell gear, open the spellbook with **LT + D-pad up / G** and press **View / Backspace**. Highlight a specialist and press **A / Enter** to track it. The first defeat of each family per sector grants a step. Your marked family can earn one extra step from its first defeat or the sector's first boss reward. The bonus is shared across all three hunts. Retrying a sector keeps the steps you earned.

Four steps unlock a permanent focus. **A / Enter** equips it and **X / R** clears the selection. Bind the matching spell to use it. You can wear one focus at a time alongside your tome and catalyst. Changing your choice affects the next cast. Practice mode lets you inspect the collection.

| Unlock | Effect |
| --- | --- |
| Prism Fork · Prism | Lightning seeks active shield projectors and branches out at 30% greater range. Each hit deals 15% less damage. |
| Ember Snare · Weevil | Fireball sticks to the first surface. An enemy approaching it or a 1.8 second timer triggers the blast. It hits 20% harder in a 20% smaller radius. |
| Squall · Sentry | Ice Storm follows you. Its pulses come 20% faster in a 30% smaller radius. The pulse count stays the same. |
| Pack Bell · All three hunts | Spirit Wolf prefers enemies preparing an attack and stuns ordinary enemies twice as long when interrupting. It gains 35% range and gives up 20% damage. |

## Line up a shot

Try these in Warden Gauntlet or unlock the first four in the campaign. Gun level and operator level progress separately.

| Weapon | First eligible level | What to try |
| --- | --- | --- |
| Recurve · Ash Finch | 3 | Aim through a crowd. The second and third enemies take 80% and 64% of the bolt's damage before signature effects. |
| Rampart · Bastion R5 | 5 | Aim down sights for a tighter slug and 20% extra damage. |
| Dynamo · Keel Spark | 7 | Tap for quick shots or hold for 0.65 seconds for a 2.8× discharge. |
| Skipper · Skipjack | 9 | Bounce a disc off one wall to deal 40% more damage. Watch the predicted ricochet. |

**Find it again.** Move the right stick up or down in the armory to page nine rows. Flick right to pin the highlighted weapon. Keyboard equivalents are **Page Up / Page Down** and **F**. From All, move left once to see favorites or twice to see Vector. With two or more favorites, **Y / Q** in combat cycles only those guns.

## The relay run

Look for a turquoise diamond on your map in a regular district. Stand inside the spinning ring for three seconds while you fight. You can dodge out briefly before the link begins to decay. Securing the relay gives you an elite weapon roll, 25 Alloy, 100 mastery XP for the gun in your hands and ten seconds of extra weapon damage. A secured relay stays claimed on a retry.

Elite rolls favor new firing styles. They introduce missing Breakline families first, then missing Vector families. Owning any weapon in a family counts. To try any of them immediately, open the Gauntlet and use the armory filters.

After capture, an optional run opens at the hexagon. Walk there before starting the clock. Open the map with **D-pad right / M**, press **A / Enter**, then hold either the triangle or square for half a second and do the same at the star. A successful run pays up to two Sparks once per sector. You can finish an active run after defeating the last enemy. If you abandon it with **X / R** on the map or let it expire, the sector ends when the last enemy is gone.

## Workshop

From the armory press **RT / P**. The left column controls challenge tiers. The right column controls the second weapon trait. Move with the D-pad or arrows. Change guns with **LB / V** and **RB / K**. Press **B / Tab** to return.

**Choose your difficulty.** Standard keeps the usual enemies. Tiers 1–5 unlock at operator levels 30, 60, 100, 180 and 300. Highlight a tier and press **A / Enter** to schedule it for the next sector. Tougher district bosses, wardens and escorts pay 3, 5, 7, 9 or 11 Sparks for a full clear. Each tier also increases the damage you take. Highlight a lower tier and press **X / R** to ease the active fight. Confirming forfeits the current bounty and schedules the easier setting. Health percentages stay the same.

**Tune a favourite.** Starting at level 30, unchanged duplicate drops can give up to six Sparks per sector. The relay run is another source. Research a compatible secondary trait on a Rare or better gun for 12 Sparks with **A / Enter** and confirm. Re-equip a known trait for free or restore the original with **X / R**. The original stays in your collection. Only the active choice counts. A damage trait adds to the same multiplier as rarity.

The [offline workshop](https://sourcepointsecurity.github.io/Fluxfall/guide/#workshop) previews the two columns without reading or writing any campaign files. Warden Gauntlet is for practice. It cannot spend or earn campaign Sparks.

## Meet the wardens

### Broadside

The opening bosses in Campaign, Expedition and Swarm have three chances to open their armor. When **Hit + strafe** appears, keep the boss in view, land a hit and move in the arrow's direction. Keep attacking as you move. Cover about three metres in total to light both vanes. Every hit deals **40% extra damage for 4.5 seconds**, including hits from your pet. Use this window for a heavy combo or an operator power.

The arrow changes direction when the boss falls to two-thirds health, then again at one-third. If a warning appears, dodge first. You keep your movement progress within that band of health. Each opening is optional. Ordinary hits always count.

After 35 seconds of sustained attacks, look for **Hot armor**. Keep landing hits to strip extra health from the boss. A slow weapon can still deliver the full benefit. Waiting in cover adds no damage, and pet attacks or lingering burns alone cannot maintain the effect.

### Boss counters

**Carapace** plates the front of its shell. Draw out the charge, strafe out of its path and shoot the exposed core for 40% extra weapon damage. When the twin salvos land, stay in the clean centre lane. **Nimbus** hovers behind three rotating pods. Land two separate critical hits while it charges to interrupt it and deal 30% extra weapon damage. If you miss the interrupt, move through the opening between the warning circles. Practice starts with Carapace and Nimbus.

**Orrery** appears third in practice. Dodge the paired shots, jump the low sweep and move out of the three orbit warnings. Watch the brackets close on the eye. A critical hit in the final 0.39 seconds of a windup interrupts the attack and makes the boss take 38% extra weapon damage for 2.37 seconds.

## Casting spells

Every operator starts with Chain Lightning and Fireball. To try a different pair after deploying, hold **LT** and tap **D-pad up**, or press **G**. Release the trigger, flick the left stick or use **Q / C** to choose a school and tap **LT / U** or **RT / P** to bind it. **Y** advances one school. Press **B** twice to get back to combat. You can also return directly with **G**. In the spellbook, **A / Enter** buys a rank, **X / R** refunds it, **LB / Z** resets the school and **RB / V** cycles the catalysts you have found. Resets and refunds affecting dependent ranks ask for confirmation. Press **A / Enter** to return the displayed points or **B / Escape** to cancel.

You can [use a mouse](Arcanum.md#using-a-mouse) to browse the spellbook, select talents and change equipment. During combat, release **LT**, press **View / O** for Settings, then **Y / L** for the guide. In Lifeline, **LT + View** controls your squad. The fourth page explains pets, Bond Arts and spell combinations.

Each school earns its own mastery. Under **Spell pairs**, compare your equipped pair with both ways to bind a new school. With the starting spells, highlight Ice Storm. **LT / U** keeps Fireball for Steam burst, which adds 25% damage and a one-second stun. **RT / P** keeps Chain Lightning for Conduction, which stuns for 1.2 seconds and restores 4 mana. Previewing costs nothing. The total covers one cast of each spell before regeneration or refunds. Binding a spell to the opposite side swaps the two slots and preserves their cooldowns.

In combat hold **LT** and tap **LB** or **RB**, or press **1** or **2**. Hit one enemy with both spells within three seconds, in either order. The second hit triggers the bonus. Each enemy has its own two-second cooldown after a combo. Try Chain Lightning first and Fireball second for a 40% Plasma bonus on the Fireball hit. To compare a saved pair with your current one, open Crew with **D-pad left / J**, then Loadouts with **View / Backspace**.

The Proofroom loan kit starts with Legendary tomes in all eight schools. The Gauntlet supplies a separate set of practice rolls. See the [magic guide](Arcanum.md) for builds, loot, and combos.

Try a [Canticle](Arcanum.md#canticles) by casting **Chain Lightning**, activating your operator power within six seconds and casting **Fireball** within six more. An Iron Comet strikes the targeted spot. Reversing the spells gives you Bellstorm. All eight schools can start or finish a sequence.

## Controls

| Action | Xbox | Keyboard and mouse |
| --- | --- | --- |
| Jump, confirm | A | Space, Enter |
| Move, look | Left and right sticks | WASD and mouse |
| Sprint | Hold left stick click | Hold Shift |
| Aim, fire | LT, RT | Right, left mouse |
| Reload | X | R |
| Next weapon | Y | Q |
| Strike, default layout | R3, or LT + R3 with Quickdraw | X |
| Melee locker in combat | LT + D-pad left | B |
| Gunsmith in combat or range | LT + D-pad right | N |
| Kit Bag in Gunsmith | Y | K |
| Rotate gun in Gunsmith | Right stick | WASD or drag |
| Add or remove a part, install draft | A, X | Enter, F |
| Craft or upgrade, track a drop on Parts | R3, RT | R, T |
| Saved designs, design code from Designs | L3, R3 | P, R |
| Skins in Gunsmith, apply skin | LT, A | U, Enter |
| Inspect gun, cycle moving parts in Inspect | Start, RT | I, T |
| Compare, zoom, reset in Skins or Inspect | Y, X, R3 | C, Z, R |
| Evade in movement direction | B | Ctrl |
| Heal | LB without LT | E |
| Nova | RB without LT | F |
| Left and right spells | Hold LT and tap LB or RB | 1 or 2 |
| Spellbook in combat | LT + D-pad up | G |
| Armory | Menu | Tab |
| Workshop from armory | RT | P |
| Skills from combat | D-pad up | K |
| Skills from armory | RB | K |
| Pets on the first four Skills pages | RT alone | P |
| Pet paired perks from Pets | L3 | T |
| Training boards on the first four Skills pages | LT alone | U |
| Map | D-pad right | M |
| Crew in combat, default layout | D-pad left | J or H |
| Previous or next operator in Crew | LB or Y | V or C |
| Talents or advanced choices in crew | RB | K |
| Reset talents or clear an advanced row | X | R |
| Operator power | D-pad down | Z |
| Controls from title or battle | Release LT, then View | O |
| Sort weapons in armory | LB | V |
| Filter weapon class | D-pad left/right | Left/right arrows |
| Cycle sockets, Calibration and Engraving in Forge | LB | V |
| Forge from armory | Left stick click | T |
| Finish Studio from armory | LT | U |
| Rotate model in Finish Studio | Right stick | A or D |
| Cycle base skills, Ascension, Doctrines, Weapon Arts and Spellbook | Left stick click | T |
| Browse | D-pad | Arrows |
| Open Classes in the Armory or Skills | Y | C |
| Equip the class in the class browser | Start | F |
| Equip weapon or learn skill | A | Enter |
| Open boss relics in armory | X | R |
| Refund selected skill and dependents | X | R |
| Reset active tree | LB | Z |
| Back | B | Tab |
| Return to title from the armory | View | Backspace |
| Field guide at title | L3 | L |
| Field guide on operator screen | D-pad down | L |
| Practice Range on home or operator screen | X | T |
| Change partner on operator screen | L3 | P |
| Spell Garden at the loan desk | R3 | G |
| Previous or next school in the spellbook | Flick left stick left or right | Q or C |
| Confirm returning spell points | A | Enter |
| Cancel a spell refund | B | Escape |
| Field guide from main Control Room page | Y | L |
| Settings from main Control Room page | X | R |
| Collections or recent weapons from armory | Hold D-pad right or left | Home or End |
| Insignia from either Vault page | Y | G |
| Training order on Training or Masterclass in Forge | X | F |
| Focus hunts from spellbook | View | Backspace |
| Sigils from focus hunts | Y | C |
| Moonwell from spellbook | R3 | N |
| Armor from Crew | L3 | O |
| Loadouts from Crew | View | Backspace |
| Paths from Crew | RT alone | P |

## The first five minutes

Start with the Kestrel AR and P9. Open Skills to spend your first point. Red and gold marks around the reticle indicate enemy bearings. Gold marks identify heavy units. Headshots deal 1.8× base damage. Reload from unlimited reserves.

The first district in a new Campaign or Expedition features [Waybells](Districts.md#waybells-of-the-causeway). Look for the ring with one floating bar. Cross it for mana and a dodge refresh. The two-bar court restores health and the three-bar court grants a shield and shortens your operator cooldown. Cross both side rings in either order to restore your mana. After 30 more kills you can repeat the route.

The next district introduces [foyer tactics](Districts.md#foyer-tactics). Step through one pad per wave. Amber **1** slows regular enemies inside the marked area by 53%. Blue **2** catches up to eight ordinary bolts while you stand inside it. Both last up to 24 seconds. Keep dodging boss attacks. When the field fades and a new wave arrives, step off and cross a ring again. Press **M / D-pad right** to check the map.

Heal restores 55% of max HP on a 14-second cooldown. Nova damages and stuns enemies in a 13 m radius on a 10-second cooldown. Each kill shaves a second off both. A single Nova cannot instantly recharge itself. Evade grants 0.27 seconds of protection with a 3.4-second cooldown. Move sideways to dodge a shot or get out of a marked impact area.

Shoot red fuel tanks when enemies cluster nearby. Cyan cryo tanks freeze nearby machines. Violet power relays give 35% extra weapon damage for ten seconds. Walk over a green supply case while wounded to restore 35% of your health.

Use the district map to find violet equipment caches. Walk into the light to claim a permanent weapon roll. Each location is available once per sector, even if you redeploy. Green markers show medical supplies. You can pause combat to change your loadout.

## Waymarks

The first operator level takes **280 XP**, or 14 ordinary kills. The amount needed rises in steps to 1,080 XP. Gun mastery and melee training have their own progress bars.

At **level 5**, your first Waymark arrives fully charged. Spend it on **Heal** for a shield and an instant dodge refresh, or **Nova** for mana and faster spell recovery. Normal ability cooldowns still apply. The next charge starts at 24 kills. A boss counts as six. Get stronger rewards at level 25 and every 25 levels through 1,200.

| Specialization | Extra benefit on Heal | Extra benefit on Nova |
| --- | --- | --- |
| Gunner | Restore 35% of a magazine | Restore 60% of a magazine |
| Medic | Add seven percentage points to shield strength | Raise shield to at least 8% of max health |
| Arcanist | Restore 15 mana | Take one extra second off spell timers |

## Build your operator

Switch between 60 operators sharing the same armory within a save slot. Each gets an independent pair of three-step talent paths with two ranks per talent. Start with one point, then earn up to eight more by defeating major wardens. Any operator can take any specialization.

Press **RB / K** in Crew to open the advanced page. At 3, 6 and 9 warden shards, a new pair of choices opens for every operator. Choose one per row with **A / Enter**. Change your mind for free, or clear that row with **X / R**. Your next cast uses the new choice. An ability already in progress keeps its original effects.

- Vega fires faster and reloads immediately with Quickdraw.
- Moss deploys a protective barrier and regenerates health with Sanctuary.
- Lux pulls enemies together with Singularity, damaging and stunning them. Bosses resist displacement.
- Flint sets nearby enemies alight with Firestorm and fires incendiary rounds.
- Nyx lunges forward, reloads and marks exposed targets with Phase Step. Shoot marked enemies for bonus damage.
- Sol summons Sun Swarm for sustained attacks on nearby targets in sight. Learn Reflector to build a shield while the drones fire.
- Rook activates Aegis Net for seven seconds. Nearby enemy bolts turn into counterattacks against the nearest visible threat. Ground hazards and melee strikes still matter.
- Tern launches into the air with Updraft. Find open sky, clear cover and land close to your next target. A low ceiling prevents the launch.
- Lyra paints targets with direct gun hits during Star Loom. Keep them in sight for the volley.
- Beryl sets up a bell that catches incoming projectiles and releases a concussive wave.
- Briar sends up a Field Kite. Keep the drone in sight and close enough to receive its pulses. Watch the link and pulse count in the HUD.
- Iris places Tidal Well nine metres ahead or against the first obstacle. Enemies caught inside take repeated damage and a final stunning pulse. Bosses resist the pull.
- Echo uses Backtrace to repeat the last four seconds of movement and shot contacts. Keep targets in view for the replay.
- Ferris uses Lodestone to release a bouncing saw. Catch it after it strikes an enemy to earn a shield.
- Kora raises Sunsteel. Face incoming bolts to charge the counterattack.
- Vale places Waystones. Route enemies through the pulsing lane, then cross it for support.
- Juno throws Slipcut through a lane of enemies. Land shots before the disc returns, then move to steer it through another target.
- Cairn deploys Tremor. Aim ahead of a moving group so the shells land in its path.
- Rill sends Foxfire to draw enemy shots. Use the operator power again to ignite the area around the decoy.
- Orris plays Peal. Fire on each beat, then turn toward the next group for the finale.
- Suri activates Sunprint. Cast a spell to charge bright rays, then land a shot while the indicator is lit.
- Kest starts Ramjet. Face enemies to release a burst, then run or cast a spell to recharge.

See [Juno and Cairn](Furnace.md) and [Rill, Orris, Suri and Kest](Daybreak.md) for timing and talent choices.

Use the Control Room to tune both stick sensitivities, the dead zone, mouse sensitivity, inverted vertical stick, aim assist, camera shake and vibration strength. Settings persist on this PC.

## Weapon Arts

In the [offline weapon archive](https://sourcepointsecurity.github.io/Fluxfall/guide/#weapons), set your level and select **Hide locked** to plan the next drop. Toggle **Elite roll** to see the odds for a boss or cache. Choose a signature tier to see the total mastery XP and available skill points at that milestone. This preview works without loading your save.

Open Skills with D-pad Up or K. From the first page press L3 or T three times for Weapon Arts. Each of the **1,400 guns across 168 families** remembers its own build. Its model determines which 15-node tree appears. The first point arrives at MK 2. A different specialization can use the same trained gun.

| First drop level | Weapon family | Combat behavior |
|---|---|---|
| 2 | Bullpup | Tap for a three-round burst. Hold to repeat. Try Relay B3. |
| 4 | Launcher | Arc a Silo Six round into a group. Nearby enemies in sight take 45% base splash damage within 4.5 m. |
| 6 | Ion | Stay on one target with Blue Arc for up to 50% bonus damage. Switching targets resets the bonus. |
| 8 | Harpoon | Trawl Hook staggers and reels in light ground units. Heavy armor and cover stop the pull. |
| 4 | Vortex | Plasma jumps to a second visible enemy within 7 m. |
| 7 | Breaker | A close hit pushes back nearby enemies after the pellets land. |
| 10 | Needle | A precision shot continues through the line of enemies until it hits scenery. |
| 13 | Cyclone | The barrels accelerate during sustained fire and coast down on release. |
| 1 | Gannet | Fill the charge meter to fork an arc into two nearby enemies. |
| 3 | Killick | Hit the same target twice to detonate a mark. |
| 5 | Snowline | Hold aim until Ice Lance appears, then pierce up to three enemies. |
| 8 | Thresher | Land a close blast, then aim a tighter follow-up salvo. |

See [Highwater](Highwater.md) for all 32 variants in the last four families, including Undercurrent at level 1,200.

## Specializations

[Read the build guide, skill tables and forging notes](Skills.md).

Each specialization gets a separate point per operator level, up to 24. Choose from 15 nodes in five tiers per specialization. Higher tiers require 2, 5, 9 and 14 points in earlier tiers, plus the skill directly above the new one. Choose one capstone per specialization. Refunds are free. Switching specializations preserves your health percentage.

Use L3 or T twice from the base tree to open Doctrines. Choose one of three options in each row at levels 10, 30, 50, 70 and 90. Switching doctrines is free.

At level 25 use L3 or T in Skills to open Ascension. Each specialization has a second 15-node page. Earn one Ascension point every two levels through level 59. You can take an advanced capstone alongside a base capstone. Refunds on one page leave the other intact.

| Specialization | Three branches | Example build |
| --- | --- | --- |
| Gunner, +15% weapon damage | Marksman, Suppression, Vanguard | Train Marksman for accuracy. Dead Center returns a round on a headshot. |
| Medic, +35% health | Bastion, Triage, Combat Surgeon | Fortify, then add Triage for recovery. Iron Heart adds a shield every time you heal. |
| Arcanist, shorter Heal, Nova and spell cooldowns | Rupture, Control, Conduit | Combine Shock Trauma with Time Fracture. Evading freezes nearby enemies, making them vulnerable to gunfire. |

The armory shows damage per projectile, rate of fire, magazine size and reload time including mastery and build effects. Sustained DPS assumes every projectile lands, includes reloading, and omits temporary buffs and conditional bonuses.

## Sectors and wardens

Trace a distress call through 30 ten-sector chapters. After sector 300 the story repeats while enemies keep scaling and maps continue generating. The map rotation runs for **450 districts**. Your saved campaign seed reshuffles buildings, indoor caches, cover, scenery and enemies.

Watch for [four rising pools](Districts.md#rainfront) on each of the 158 Rainfront layouts. The 100 [Breakshore districts](Breakshore.md#where-to-find-water) each have four wind relays. Thirty of them include a beach, ocean rig or tidal channel. Lure a ground enemy through the water and [follow up with an elemental effect](Breakshore.md#fight-in-the-shallows). Other districts include overlapping floors, elevated routes and twelve rooftop layouts with optional wind challenges.

On the original districts, a four-sector sequence visits Orbital Dock, Cinderworks, Frostline and Neon Ward. In the eight Breakline districts, those themes become Amber Reach, Copper Delta, Polar Dusk and Jade Night. Look for moving shutters and six-door atriums that connect neighboring streets. On Kestrel Dam, Star Loom, Saffron Viaduct and Orchid Reactor, follow chevrons up onto the raised lanes. Enemies can pursue you along the ramps. Use the edge to break line of sight or drop back into the street. Starting in sector three, regular sectors can have low gravity, targeted ion strikes, double Heal and Nova recovery on kills or a higher assassin count with healing on kills.

Learn the [eleven Rivet Guard silhouettes](RivetGuard.md) and their counters. Use the [Signal Works guide](SignalWorks.md) to read a muzzle, swing or jump. A machine's workshop finish stays with it as it moves through the district. Watch the visor and weapon shape to recognize the threat.

Vanguards close in for a strike. Purple Lancers and hovering Wisps fire projectiles. Yellow Bulwarks mark an area around themselves before slamming it. Reapers lunge at your last position. An exclamation point signals a windup.

Sentinels resist ordinary body shots. Aim at their spinning cores or stun them first. Hornets bombard your last location, Harvesters fire a spread and Menders repair wounded allies.

Every standard sector includes a boss. After the last wave a boss arrives from a shuffled roster of 15. Warden sectors and special encounters can replace the scheduled fight. Shoot Carillon’s gold bell during its windup to cancel an attack. Hit all three to expose the pendulum for 3.42 seconds and deal 44% more gun damage. Active sectors from older saves finish with their original boss. In Campaign, stronger wardens arrive every three to five sectors with escorts. In Expedition, three districts lead into a Keep. Watch for new attack patterns at half health. Jump or evade through the Molten Titan's expanding seismic ring. Sidestep the Seraph's charged lance. Dodge sideways when the Kraken pulls you in. Run through a gap in the Sun King's cage. Jump Forgeheart's successive rings. Change direction when the Oracle predicts your route. Step between the Hydra’s volleys. When Royal Guard advances, follow the Gap prompt out of the first rank. If you have already retreated, watch for the earlier rank before crossing back. Eclipse leaves a lane between two fans of bolts. The opening alternates sides. Follow the blue chevrons when they appear. Move out of the spiral before the first inner circle detonates. Land three critical shots to break Citadel's armor and deal 35% bonus damage for five seconds. Watch for its dash and jump the shockwave. Defeat the remaining escorts to advance.

Starting at sector 17, regular districts can roll three additional modifiers. Marksman pays 40 extra mastery XP on a critical kill. Gold Rush sends extra elites and pays 12 additional Alloy per elite. Deep Freeze spreads stun to nearby visible enemies when you defeat a stunned unit. Clear the last sector of each chapter for an additional elite roll, 90 Alloy and 300 weapon XP.

Six more machines join the horde. Bastions raise frontal guards, Scorpions charge and leave a delayed strike, Specters cloak around a visible core, Sappers lay a trail of charges, Monks slow you with a tether, and Wasps lead moving targets. Evading breaks a tether. Starting with sector four, look for faster Swift units, rapid-attacking Frenzy units, or Plated units that resist normal body hits. Each variant pays four extra Alloy.

The first six rewarded warden sectors unlock cores in order. Press X or R in the armory to open the relic collection, then A or Enter to equip a relic. Aegis Coil shields on healing. Storm Engine chains every fourth hit. Phase Drive halves evade cooldown and leaves a blast. Echo Chamber repeats Nova. Phoenix Cell revives you once per sector. Blood Capacitor heals and cuts active reload time on kills. Later wardens grant 120 bonus mastery XP.

Groups now split around your approach and take turns committing attacks. Watch for lanes before a charge and rotating marks inside delayed strikes. Break line of sight to spoil a ranged lead. Medics can repair a wounded ally while you are behind cover.

## Contracts, cosmetics and forging

Each sector offers an optional contract. Open two caches, land two critical kills, use two active powers, defeat six hostiles or kill two stunned targets. Success pays 35 Alloy, boosts speed for 12 seconds and advances your collection of weapon finishes. Contracts pay once per sector. Only cache progress carries across retries before completion.

Select a weapon in the armory and press **L3 / T** to install chips. The first socket costs 10 Alloy and the second costs 15. Once installed you can change a chip in that socket for free. Mastery at MK 3, 7 and 12 allows paid rank upgrades. Spending Alloy can also promote rarity.

In the Forge press **LB / V** for Calibration. Pin two or more guns to limit combat swaps to that group. Focus one gun to direct every third duplicate to it. Fresh discoveries remain available. Training costs 60 Alloy and grants 200 weapon XP. Unlock a frame at MK 2 and tune signatures at MK 3.

Press **LB / V** once more in Calibration for Engraving. Six engraving choices share a permanent rank. You can deepen a favorite, refine damage or invest in training. Signature bonuses reach tiers X, XI and XII at MK 128, 160 and 200. Tiers XIII through XVI follow at MK 250, 320, 420 and 540. Headshots and hits beyond 16 and 25 metres advance an independent precision track. Astral and Eclipse drops become possible at levels 90 and 180.

Press **LT / U** in the armory or on the Gunsmith parts screen to inspect finishes. Use the D-pad or arrows to browse, then **A / Enter** to apply an unlocked skin. Each weapon remembers its own finish. Factory, Rescue stripe and Alpine digital are available immediately. Nine more unlock at 1, 2, 3, 5, 7, 10, 13, 16 and 20 completed contracts. Four more come from Skyvault routes. Press **L3 / V** for four [Tideplates](Tideplates.md). These bring Campaign and Swarm to 20 finishes. PvE Expedition adds four Heroic Passage skins for a total of 24.

## Progress and saves

Campaign, PvE Expedition, Endless Swarm, Lifeline and Outlands have separate saves. Copy the complete SaveGames folder before updating or transferring between computers. To resume the right character and sector, check which journey is active. Each journey has ten separate slots.

Older saves receive eight spell schools, two bindings and an initial point in each tree. Your unlocks, catalysts, ranks and slots stay with the campaign across operator changes. Each sector starts at full mana. Keep a backup before moving between versions. A previous build cannot retain the new spellbook fields if it resaves your campaign.

A kill grants 20 operator XP and one Alloy. A non-melee kill also grants 20 weapon mastery XP. Melee hits and takedowns train the melee family. A launcher shell already in flight keeps its mastery credit if you swap weapons. The first mastery promotion takes four kills. Promotions improve damage, reload speed and eventually magazine capacity. Ordinary kills have a 22% base chance to roll loot. The sixth kill since the last roll guarantees a find. An ordinary kill on a multiple of 18 lifetime kills also gives an armor rack part, or eight Alloy if all ten suits have 40 parts. The Armor Shop has its own drop schedule. The first boss defeat and each indoor cache in a sector guarantee Rare or better. Retrying an unfinished sector still grants normal kill rewards on a repeat boss defeat. Sector clears add a roll. A duplicate improves the original gun, keeping its traits and your mastery. New guns enter the drop pool through level 1,200. Each of the 1,400 guns has a signature bonus. From MK 8, use [Gun Legacy](GunLegacy.md) to add a technique for that weapon. See [Skills](Skills.md) for build examples and upgrade details.

Earlier standalone versions use the same save slots. Back up the pair before switching versions. An in-progress older sector keeps its layout and claimed cache locations until you advance. The next sector uses the expanded generator.

The standalone version stores saves under `%LOCALAPPDATA%\Flux\Saved\SaveGames`. With the game closed, back up your entire save folder. Each journey uses different filenames. Consult the [transfer guide](README.md#save-quit-and-update) before moving a checkpoint.

Development checkpoints are in Saved/SaveGames. The following filenames are for slot 01. Slots 02 to 10 add their number before the checkpoint letter. Campaign rotates Flux_A.sav and Flux_B.sav. Expedition rotates Flux_Expedition_A.sav and Flux_Expedition_B.sav. Swarm uses Flux_Swarm_A.sav and Flux_Swarm_B.sav. Lifeline uses Flux_Lifeline_A.sav and Flux_Lifeline_B.sav. Outlands uses Flux_Outlands_A.sav and Flux_Outlands_B.sav. For example, the second Lifeline slot uses `Flux_Lifeline_02_A.sav` and `Flux_Lifeline_02_B.sav`.

In Campaign, death, returning to the title or relaunching restarts the current sector. Your level, armory, mastery, build, boss rewards and sector layout persist. Active enemies, health, magazines and cooldowns reset. Practice equipment never transfers to the campaign.

The loader checks both checkpoints and uses the latest readable supported revision. A slot marked **LOCKED** or **Protected save** cannot be opened or deleted from the slot list. Keep the original files together and make a separate backup. Check free space and that the folder is writable, then retry from the title with A or Enter. Use the latest compatible version when a file comes from a newer build. If both copies are unusable, restore a matching backup with the game closed. Avoid opening an upgraded campaign in a previous build.

In the main armory use View or Backspace to reach the title. Press B or Esc there, then A or Enter to save and quit. If that save fails, press B or Esc to cancel the exit. X or R at the failed confirmation exits without saving. Settings are kept separately from campaign checkpoints.

## District battles in 1.3.0

Standard Campaign and Expedition sectors now run for nine waves, rising to ten at sector 11 and eleven at sector 21. Reinforcements arrive in groups. Reload between groups and use the 15% health refill between waves to prepare for the next push. Allow roughly 5 to 15 minutes for a standard sector. Special missions use their own objectives and timing.

Regular enemies have 25% more health. Bosses use a tenfold base health multiplier. The [opening district boss](#broadside) also scales to the gun you have equipped when it arrives. Bosses hit for ten times the previous damage in sector 1. That damage rises by 0.2 times the original per sector up to 15 times at sector 26. A boss hit that takes you from at least 80% health to 10% or less triggers Last Stand. You get 1.25 seconds to escape. A lethal hit leaves 1 HP. Heal to 80% to rearm it.

Each ordinary kill has a 22% base weapon roll with a guaranteed roll by the sixth kill. An ordinary kill at a multiple of 18 lifetime kills gives one suit part for the armor rack. Missing suits come first. Once all ten suits have 40 parts, you receive eight Alloy instead. Wearable pieces for the Armor Shop roll separately at takedowns 3 and 8, every 19th takedown, on captains and on the first eligible boss of a sector.

## Development

The playable implementation uses Unreal and Blender. An optional Unity importer in the source package reads the Blender mesh exports for reuse. The Unreal game and saves are independent of this utility.

Install Unreal Engine 5.9, the Visual Studio C++ build tools and the Windows SDK. Run `Build.cmd` from the source folder, then open `Flux.uproject` with Unreal Engine 5.9. Press Play on the empty Entry map to generate the arena.

The Windows scripts look for Unreal under `%USERPROFILE%\Epic Games\UE_5.9\Engine`. If your installation is elsewhere, find its `Engine` folder and update these paths in your local copy before you compile or gather verification results. Keep the paths and scripts unchanged throughout a verification run.

- In `Build.cmd` and `Play.cmd`, replace the path through `Engine` with your own, keeping the quotes and the rest of each path to `Build.bat` or `UnrealEditor.exe`.
- For tests, point `$engine` in `Verify.ps1` to `Engine\Binaries\Win64\UnrealEditor-Cmd.exe` and in `Capture.ps1` to `Engine\Binaries\Win64\UnrealEditor.exe`. Set `engine` in `Rounds/VerifyTogether.py` to the same `Engine` folder. Search `Rounds` for `UE_5.9` before using other tests. Where available, pass the `-Editor`, `--editor` or `-Engine` argument for your installation.
- In `PackageWindows.ps1`, set `$ue` to the full path of that `Engine` folder. In `VerifyPackage.ps1`, set `$pakTool` to the full path of `Engine\Binaries\Win64\UnrealPak.exe` in the same installation.

Close the game before running `Build.cmd`. `Play.cmd` uses the local Unreal installation in game mode. `PackageWindows.ps1` builds and checks a standalone release without launching it. Supply a fresh relative `-Output` directory for each build.

- Field.cpp handles the pawn, input, weapons and supplies. Encounter.cpp runs enemy movement, boss attacks, animations and effects.
- Campaign.h determines the schedule. Arena.cpp generates the environment and navigation grid.
- Progress.cpp holds the permanent weapon IDs, skill definitions and save migration. Append future weapons to preserve existing IDs.
- Interface.cpp and SkillUI.cpp draw the HUD. LootUI.cpp draws weapon comparisons and previews. AudioFX.cpp mixes local sound effects.
- Proofroom.cpp owns disposable loadouts. RangeHouse.cpp handles scored activities and the equipment desk. ProofDummy.cpp animates the targets. LightTrial.cpp compares ten fixed views.
- HandRig.cpp animates grips, reloads and spell casts. CrewMotion.cpp and CrewRules.h handle operator powers. Highline.h keeps movement and combat aligned with the raised floors.
- DriftHunt.cpp coordinates marked enemies. DriftOrrery.cpp handles Orrery's attacks. DriftYard.inl defines four additional districts in the layout generator.
- Wildhunt.cpp and HuntFX.cpp coordinate specialist movement, attack timing and tell effects. Rituals.cpp handles focus selection. SurfaceFinish.h applies the workshop material.
- StormWarden.cpp animates Carapace and Nimbus. Workshop.cpp and TempestRules.h cover challenge and research. RelayRun.cpp handles timed routes.
- Breakline.cpp handles bursts, shells, beams, harpoons and gamepad feedback. RelaySite.cpp handles optional objectives and rewards.
- ArcCombat.cpp handles spell simulation and summoned creatures. SpellProgress.cpp handles permanent progression. SpellUI.cpp draws the spellbook and mana display. Resonance.cpp and SpellPairs.h connect all 28 school pairings with the on-screen preview. Canticle.cpp handles ordered spell and operator sequences.
- [Art source guide](../../Art/ArtistIndex.md) covers the Blender scenes, export scripts and mesh validation.
- Run Verify.ps1 in PowerShell for Unreal automation, controller events, combat effects and the 16-sector simulation. The checks use temporary profiles. See [Reproduce the checks](../../Rounds/Production.md#reproduce-the-checks) for the current build, dependencies and verification steps.
