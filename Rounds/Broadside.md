# Broadside

The opening Campaign, PvE Expedition or Swarm boss now rewards moving fire. The operator-facing controls are in the [Fieldbook](../Fieldbook.md#broadside). This encounter uses the existing seeded boss, weapon inventory and damage curve.

## Why the opening changed

In the original controller replays, Nimbus arrived 337.60 seconds into Campaign and the stage ended 9.30 seconds later. Brambleheart arrived after 337.17 seconds in Expedition and the clear followed 7.97 seconds later. Those intervals include the last ordinary enemies. Both players were already at level 10.

Sector one uses a reduced district boss frame. The later fire and lightning counterattacks start in sector two. The first boss needed room for its own attack patterns and an optional way to practice a skill the player had already used in the preceding waves.

A boss can test a skill that ordinary combat teaches. [Itay Keren's GDC session on boss battle design](https://gdcvault.com/play/1024921/Boss-Up-Boss-Battle-Design) discusses that design role. Weapon and ability counters can also make hostile behavior easier to read. [Bungie's enemy guide](https://help.bungie.net/hc/en-us/articles/46237906997524--8-Enemies-and-Allies) gives examples of ways to stagger opponents. Fluxfall uses lateral movement with ordinary attacks so a player can practice without a particular item or class.

The cue combines the instruction in words, a directional shape, the side of the moving vane, color, and separate sounds. [Xbox Accessibility Guideline 103](https://learn.microsoft.com/en-gb/xbox/accessibility/xbox-accessibility-guidelines/103) recommends conveying important information through multiple sensory channels. The HUD remains available with reduced motion, reduced flashes, silent audio or a missing optional model.

## Runtime behavior

- The existing boss eligibility filter runs first. Broadside then checks for the real sector-one siege, a matching boss type, a valid journey and no Keep. In Swarm, living escorts keep up the pressure, so the boss gains only 80% of the bonus hull. The system has no persistent fields. Combat replay, training, special missions and later districts retain their normal rules.
- A snapshot at spawn reads the equipped gun's sustained damage. It includes magazine capacity, pellet count, interval and reload time. The new health is capped at 210 seconds of that output or the frame ceiling, whichever is less, with a floor at the existing health. The frame ceiling is 92,000 plus 72% of existing health up to 106,000. Mid-fight gear changes leave this snapshot alone.
- The layout seed and boss type select the opening direction. It reverses at two-thirds and one-third remaining health. Bank 305 cm of actual movement toward the arrow while the boss is visible and a recent attack has connected. A wall, a teleport or moving in the opposite direction adds nothing. Earn up to three 4.5-second windows of 40% extra damage. Even a burst crossing two bands cannot cut short an earned opening.
- A sustained exchange of 35 seconds heats the armor. Each further second of active contact stores 1.25% of maximum health for the next active hit. A hit gives at most 1.9 seconds of contact. Continued waiting and passive damage alone stop earning credit. A volley can redeem the stored amount once. The heat never takes health by itself.
- Boss attacks retain their original damage, cover checks and counters. Every hit still counts and there is no minimum survival time. The new effects consume no encounter random numbers. The vanes have no collision or navigation effect and retire before the wreck animation.
- The original Blender source is `Art/Broadside.blend`. Regenerate the two-pose scene and the shared 1,412-triangle vane with Blender in background mode using `--factory-startup --python Art/Broadside.py`. The runtime uses camera-facing transforms with positive scale on both sides. The primary palette and dynamic control lamps use RailArt.

## Checks

Run `Rounds/BroadsideProbe.cpp` as a C++20 executable with assertions enabled. It checks 14,472 entry conditions, 61,440 seeded direction choices, 2,700 damage simulations and additional movement and passive-impact cases at nine frame rates. The slowest modeled stationary run at 30% of rated output is 104.55 seconds. This measures a continuous stream of low-power body hits without dodges, interruptions, healing or deaths.

The Unreal automation test `Flux.Arena.Broadside` uses live weapon statistics for all 512 guns in both journey types. It checks overheated armor, movement eligibility, damaging bursts, the existing strike multiplier and passive-only cases.

For an end-to-end check run the editor's isolated offscreen trial with `-FluxTrial -FluxHarborRun -FluxRoute=0 -FluxSiege -FluxShots -NoGamepad -RenderOffscreen -FPS=30 -UseFixedTimeStep`. Repeat with `-FluxRoute=1`. Each run needs its own disposable user directory. The pilot starts a real empty slot, deploys with the default pet, traverses nine waves, uses normal casts and shots, and strafes on its regular independent rhythm. The trial records arrival, time since first damage, sight, contact, windups, flanks, shots, kills, deaths and clear time. A telemetry line beginning with `HarborRun duel` measures boss life separately from stage completion.
