# Weapon fitting design

## First-party references

Bungie's crafting guide links weapon experience to additional components and lets a player revisit a weapon to reshape it. [Bungie crafting guide](https://help.bungie.net/hc/en-us/articles/4415502983188-Weapon-Crafting-Guide)

Battlefield 6 charges a different point cost for each attachment. Its weapon packages give players ready-made combinations they can change. Later balancing reduced barrel costs while removing a speed benefit to keep alternatives viable. [EA loadout guide](https://help.ea.com/en/articles/battlefield/battlefield-6/how-to-build-loadouts/) [Weapon packages](https://www.ea.com/games/battlefield/battlefield-6/news/loadout-creation-and-weapon-classes) [Update 1.3.2.0](https://www.ea.com/games/battlefield/battlefield-6/news/battlefield-6-game-update-1-3-2-0)

Black Ops 7 combines a stat comparison with fitting and importing share codes in the practice range. [Official multiplayer overview](https://www.callofduty.com/blog/2025/09/call-of-duty-black-ops-7-multiplayer-deep-dive)

## Fluxfall implementation

The permanent collection covers all 512 weapons and stays within the current operator. Every model accepts fifteen functional sockets with eight choices plus its factory state. Reticles, tint and a charm stay free. The first twenty starter items are unchanged. The added forty parts can be earned through ranked drops or crafted and tracked. Practice loans have all 120 parts and all charms. Matching a design with insufficient points can never grant unearned parts or charge springs.

The ten-point cap remains through MK 11. MK 12 awards point eleven at 1,980 weapon XP and MK 18 awards point twelve at 4,080. The cost follows the existing weapon experience equation. A delayed projectile carries the originating build even if the active weapon changes. Resource support is limited to the held weapon.

The new trigger, sling, buffer spring, sensor and throw lever each have eight variants. Their 40 names are unique. They use the existing six grades, stat scaling, signed penalties and crafting system. The collection starts with 20 original parts and Nightwick. New fittings can drop from the first stage, with later variants gated through operator level 24. A captain can pay a part award independently of the ordinary cadence. The same kill never makes two part claims.

Timing uses the existing shot mask. BenchTiming.h filters aiming, movement, landing and dodge bits at release. BenchFX.cpp checks distance, target windup and marks on contact. Eight distinct bonuses share an 18% ceiling. Two further triggers operate outside damage. Arc criticals can recover 0.6 seconds of evade through the 0.85-second support gate. Replacing at least half a magazine gives a 4% shield floor once in six seconds. These timers apply to the character across weapon switches.

## Balance forecast

The portable BenchExpansionProbe enumerates exact point, power and cycle combinations with dynamic programming. It keeps the fastest cadence for each point and power total and applies the native caps after summing all drawbacks. All parts here are Astral. Each result is the **maximum product of power and firing cadence**. Sustained damage also depends on magazine size, reload costs, misses, encounter timing and other mechanics.

| Functional sockets | Points | Peak | Gain over original | Power | Cadence |
| --- | --- | --- | --- | --- | --- |
| 10 | 10 | 2.0020 | Baseline | +40% | +43% |
| 15 | 10 | 2.0572 | 2.8% | +39% | +48% |
| 15 | 11 | 2.1312 | 6.5% | +44% | +48% |
| 15 | 12 | 2.2496 | 12.4% | +52% | +48% |

## Data preservation

The nonnegative fitting ID occupies the existing signed 64-bit field in assembled weapons, saved designs, kits and loadouts. Legacy choices use thirteen four-bit digits. A design without a new fitting recreates the identical original integer, including all original sight and charm digits. An extended design sets bit 60 and packs all eighteen choices in base nine. Clearing the last added fitting converts back to the original encoding. Pattern slots retain the code-plus-one sentinel. Invalid digits, oversized inputs and noncanonical encodings fail validation.

Pins 0 through 79 retain the original hardware. Pins 80 through 87 still select charms. The new five categories take 88 through 127. Storage indexes and pin IDs intentionally differ for the new categories. All transfers use BenchRules::Key and BenchRules::TargetSlot.

The card and browser accept checksummed FF1 and FF2 codes. All new exports use FF2. Its first ten choices are unchanged, the next five are the additional hardware and the final three are the reticle, tint and charm. The card assumes the receiving profile's own gun, grades and paint. Its packing algorithm maximizes the number of owned parts that fit. It resolves ties by spending more points and then preserving earlier selections. The planner applies the same priorities under the stated assumption that the player owns every part.

## Art and projection

Art/FiringHardware.py generates 40 Blender assemblies, 32,868 triangles in 196 material groups and a 2400 by 800 atlas. The largest fitting uses 1,640 triangles and five material groups. Art/FiringSeat.py raycasts each receiver to locate the five anchors, tests their swept bounds against neighboring hardware and writes Source/Flux/FiringSeats.inl. Rebuild with these commands from the project root.

```powershell
python -B Art/FiringHardware.py --export
python -B Art/FiringSeat.py --export
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/FiringHardware.py -- --render
python Art/gunsmith.py
```

BenchShowroom mounts an independent display receiver on entry. It frames the combined housing and attachments with a perspective projection using the live viewport dimensions. The display can tilt, rotate and zoom. It hides live components by recording exactly which ones were visible before the preview. Fullscreen inspection reuses the same mesh attachment methods and takes exclusive control of the display while active. RT or T visits the moving parts' travel endpoints without firing. Returning to the parts view restores the drop tracking input.

Skin preview calls the same receiver material path as the armory. Locked paint stays on the display. Confirming available paint changes the one weapon and, if held, refreshes it in place. The parts draft remains independent. Practice preview explicitly mirrors transient loan and powered-class state so an empty draft can compare identically to the real weapon.

The browser stores compressed geometry directly in Previews/Gunsmith.html. Its depth buffer and CPU rasterizer work without a remote asset host or graphics acceleration. Materials approximate the colors of the full game. The planner excludes player XP, rolls and timed effects from the two base-DPS readouts. It provides a separate timing comparison, a fresh-profile crafting estimate, 14 examples and one-step budget fitting with Undo. No clipboard read or access to user profiles is needed.

## Regression coverage

- Rounds/BenchExpansionProbe.cpp runs 4,052,286 checks including 180,000 mixed legacy and extension sequences. It covers all 128 pin IDs, 30 event values, mastery boundaries, motion windows, level gates, naming, malformed values and the forecast above.
- Art/FiringHardware.py and Art/FiringSeat.py without export flags validate the existing data. The sweep covers 61 models, five anchors each, 2,440 mounted choices and 17 travel samples per choice.
- Art/FiringInspection.py checks the five moving assemblies independently of the live HUD. All 19,520 poses and their reverse views passed at the two camera distances, 16 to 9 and ultrawide, at rest and fully activated. The smallest projected width and height across samples were 9.0 and 9.9 HUD units.
- Flux.Gunsmith.PartVisibility checks 108 orientation, scale and viewport combinations plus one offscreen case. All 6,720 different-socket pairs exercise shared-effect warnings in both directions.
- Flux.Gunsmith.ExpandedHardware exercises 512 weapons and three designs apiece, bad legacy pages, item preservation, pins, mastery gates and repeated normalization. Flux.Gunsmith.ReceiverAndSkins projects 81,920 corners and serializes 512 skins in each mode.
- Art/gunsmith_test.py runs in an isolated browser with networking disabled. It checks 190 mesh packets containing 1,072,694 faces, 4,608 assembly configurations and 442,368 stat evaluations. It renders 64 distinct receiver assemblies, checks card exchange and the 14 examples, compares budget fitting against brute force and exercises desktop and phone widths from 320 to 1920 pixels.
- The Studio23 offscreen run completed 1,872 checks across all 61 receiver families. Workshop23 completed 7,028 checks including 366 mount contacts, 28 reports, 268 aimed samples and 178 reload samples. Keepsakes23 completed 661 checks across all eight charms.
- Bench24 completed 55 checks with 24 views. It covers simulated pad and pointer interaction, unlocked and locked paint, per-weapon persistence, comparison with the installed model, unsaved attachment independence, ammo preservation, return to the field and loan isolation.

See [the player guide](../Gunsmith.md) and [receiver motion notes](ReceiverMotion.md).
