# Mastery rounds 81–90

The design goal is to let players choose when to trade damage for handling, which duplicates to pursue and which weapons to reach quickly. The [operator manual](../Docs/Handbook/Skills.md) lists costs, controls and effects. Existing inventory IDs, skill indices and catalog order are unchanged.

## 81 — Preserve the campaign

Store doctrine choices in 15 entries, five per specialization. New weapon fields default to standard handling, original signature values and no favorite. A focus ID of −1 means no target. Loading repairs invalid IDs, selections and counters. The new Unreal test covers missing arrays, invalid choices and a memory save round trip.

## 82 — Give the player a choice per row

Add a third specialization page, navigated with L3 or T. A row opens at levels 10, 30, 50, 70 and 90. Each keeps at most one selection. Changing a row does not erase later choices. A model checked the unlock boundaries and all 180 directional moves on the three skill pages.

## 83 — Gunner doctrines

Choose between rapid fire and accuracy, sustained fire and reload speed, or health and mobility. The last row rewards the final quarter of a magazine, opening shots or hip-fire against wounded enemies. The automation test checks a qualifying shot before and after each choice.

## 84 — Medic doctrines

Combine health, lifesteal, damage reduction and spell recovery. Final choices reward boss pressure within 16 metres, finishing stunned enemies or hitting healthy distant targets. Each has a separate hit condition and the same free replacement rules.

## 85 — Arcanist doctrines

Trade Nova radius for damage, invest in longer stuns or build around gun signatures. Resonator adds 32 percentage points when both signature conditions fire. A source check counted 135 distinct skill names. An independent model enumerated all 729 full doctrine layouts across the three specializations and checked the continuous multipliers for positive values.

## 86 — Handling frames

The second Forge page opens with LB or V. Heavy, Rapid and Drum have mutually exclusive handling tradeoffs. The first installation costs 45 Alloy at MK 2. Returning to standard retains the unlock. The test checks the direction of each stat change, the standard configuration and the price.

## 87 — Signature tuning

At MK 3 a player can spend 85 Alloy once to adjust which signature bonus contributes most. Primary and Secondary rebalance the displayed and applied percentages in the same function. Link keeps both base values and rewards simultaneous activation. The test uses the starting rifle to measure the combined result.

## 88 — Favorite weapons

Two or more pins restrict the combat swap list. Equipping any gun from the armory remains possible. The test pins two nonconsecutive IDs and cycles from an unpinned gun. The collection page distinguishes equipped, favorite and focused guns.

## 89 — Focus duplicate drops

Focus replaces every third duplicate with the chosen gun after determining whether a drop is new. A separate model tested 256,000 mixed duplicate and discovery transitions. The Unreal test saves at two duplicates, restores the counter and checks the third award.

## 90 — Train newly acquired weapons

Add a repeatable 60 Alloy purchase for 200 mastery XP, enough for a fresh weapon to reach MK 3. The test checks the mastery threshold, exact spend across training and both unlocks, and rejection without funds. A navigation model checked all 72 directional moves on the two Forge pages.

## Validation scope

The model checks and source inspections above ran independently. The added Unreal suite is named `Flux.Mastery`. The central integration run handles compilation, runtime assertions and controller captures.
