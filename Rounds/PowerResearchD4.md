# More expressive class powers

Fluxfall design note · 28 December 2026 · proposal, pending integration

## What Blizzard changed

- The 3.0 redesign lets players choose one modifier per unlocked branch of an active skill. Early choices adjust use. Later variants can change delivery or elemental category, affecting gear interactions. Many variants scale with investment in the base skill. [Blizzard’s skill tree overview](https://news.blizzard.com/en-us/article/24267729/prepare-for-the-reckoning-lord-of-hatred-draws-near)
- December’s 3.3.0 update capped a rank benefit with diminishing returns, removed exponential rank scaling from a damaging variant and corrected a free cast that could erase all future cooldowns. These are examples from specific powers. [Blizzard’s December 2026 patch notes](https://news.blizzard.com/en-us/article/24316980/diablo-iv-patch-notes)
- An earlier respec update let players preview the affected path, returned points and cost. The Armory subsequently paired named builds with gear and class selections, including a warning for missing equipment. [Blizzard’s 1.3–1.5 refund changes](https://news.blizzard.com/en-us/article/24140806/diablo-iv-patch-notes-1-3-1-5) [Blizzard’s Armory overview](https://news.blizzard.com/en-us/article/24167111/master-the-occult-in-season-of-witchcraft)

## Fit to Fluxfall

The current class desk has 23 classes. Each has a signature and three independently cast paths. Its six rows per path offer one selectable cast effect per learned node, for 414 total. Pinning keeps an earlier effect active. Auto follows the deepest learned node. Class mastery has 30 ranks and contributes to the existing 20-point budget. The current desk already supports previews, refunds, route suggestions and discarded drafts. Preserve these systems.

1. **Show the result before spending.** For a highlighted node, compare the current draft and one proposed change. Show the cast input, rank change, actual trigger, amount, active span and cooldown. Use `FluxArts::Resolve`, `FocusNode` and `FluxArts::Focus` for both sides. For Gunner, Loose links changes its first-hit fork from 0.24 to 0.30 of class power at rank two. If another node stays pinned, label that fork as available to pin. Keep its passive training benefit separate.
2. **Make respec consequences visible.** Compare all 18 ranks after `Refund` and `Trim`. Mark every removed rank on the grid, total points returned, path closures and affected pins in the existing confirmation. Show an explicit replacement if Auto moves to a different effect. A cancelled prompt must leave the draft and cursor untouched. Only Apply commits. Preserve free refunds.
3. **Give each cast a tactical choice.** Prototype an optional style in a separate per-path selector after learning row three. Keep the current behavior as the default. For Thunder spool, try a second mode that trades sustained coverage for two deliberate four-shot bursts. Preserve eight shots, its 2.6-second span, 12-second cooldown and one midpoint refill. For Furnace mortar, offer a narrow sequence advancing down the aiming line in place of the original spread. Reuse wall checks. Show the targeting footprint, timing and applicable weapon or spell synergies. Tune and test by delivery form before extending to other powers.
4. **Bound cooldowns and effects.** Start the path cooldown on activation as today. Preserve the fraction owed on a class or equipment change in `VocationCast.cpp` and `VocationAction.cpp`. Distinguish path timers from signature haste and crest bonuses. Show active time separately from reuse time. Keep the once-per-beat guard in `VocationContact.cpp`. Children cannot recursively trigger the initiating cast. Apply second-rank scaling exactly once, including the existing resource and damage rounding.

## Save and release checks

- Read-only comparisons need no save change. Keep class IDs, node order, two-bit ranks, pin fields, level thresholds, mastery XP and old Spec fallbacks intact. Never refund or redistribute existing builds on upgrade.
- If styles ship, add an optional field beside `FFluxVocation::Training` and `Focus` with zero meaning original delivery. An absent or invalid style must affect only that selection. Extend `FFluxPreset` capture, validation, comparison, preview and commit together. Preserve legacy presets and leave mastery on the character. Use a separate transient copy for range trials.
- Exercise every class, branch, rank, bridge, apex, Auto and pinned state via portable rule tests. Cross-check live trigger amounts and cooldown carry against the preview at 24, 60 and 120 Hz. Verify controller, keyboard and pointer prompts, cancel/back, discard, preset swaps and a round trip of older saves. Reject missing gear before applying anything. Keep existing footage labeled as the default style until additional clips are recorded.

