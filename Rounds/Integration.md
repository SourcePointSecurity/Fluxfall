# Fluxfall district integration

The first fourteen rounds are documented by the [world](World.md), [Blender](Models.md) and [weapon systems](Loot.md) teams. These rounds share an Unreal build and regression suite. Each round represents a feature pass with a design decision, implementation and targeted check.

## Round 15 · Expedition

A campaign follows a distress call over 12 chapters. Each chapter lasts ten sectors. The next cycle continues with the same equipment and fresh districts. A boss appears in every sector. Each shuffled group of six encounters features all six bosses. Full-strength warden encounters interrupt the usual late boss arrivals at gaps of three to five sectors. This gives the player a known deadline for trying a new build.

Campaign.h sets the schedule. Flux.Campaign.Schedule checks 200 seeds for 800 sectors each. The separate SurveyCheck builds a real 120-sector campaign in Unreal, hashes map geometry, counts caches and rooms, checks spawn conditions, counts full-strength wardens and checks the number of street plans. The survey skips combat.

## Round 16 · Crew

Three operators share a collection. Each brings a different active power and 6 personal talents, with up to 9 points across 12 rank slots. Choose a specialization independently. Each has 15 skills with a choice of three final skills. Blender portraits on the crew screen and color-matched insignia on the first-person weapon identify the active operator. The three sets of personal talents persist independently.

Flux.Crew.Builds tests prerequisites, limits and independent resets. DistrictCheck uses Unreal controller input to learn a talent and change operators, casts Sanctuary with the D-pad and exercises Quickdraw and Singularity through the ability implementation. The skill trial also tests the nine specialization capstones against live actors.

## Round 17 · Attack patterns and cover

Four new units complicate target selection. Menders heal wounded allies, Harvesters cover multiple angles, Hornets target a marked position and Sentinels reward precision. Boss patterns add pulling strikes, encirclement, expanding rings and predictive volleys. Animated cores are weak points. Foot lift, weapon dip, recoil, spell light, dissolving damage indicators and bouncing fragments provide feedback. The animations use articulated mesh parts. The game does not include motion capture or simulated humanoid ragdolls.

Review identified possible movement through door jambs and attacks crossing walls. The world team added ground traces, step validation and cover checks on projectile origins. Flux.Arena.Nav and Flux.Arena.DistrictBoss check pathing and arrival rules. DistrictCheck stages each new boss with one new enemy and checks the animated components and attack effects.

## Round 18 · Exploration, controller and sound

A tactical map shows enterable buildings, supplies, the operator's facing and enemy locations. Violet caches offer a guaranteed Rare or better roll. A persistent mask stops repeated claims when retrying a sector. Returning players receive credit for prior warden kills. The campaign uses two alternating checkpoint slots. Automated sessions cannot write to either slot.

[Microsoft's input guidance](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107/) informed the independent horizontal and vertical adjustments. The game includes dead zone, aim assist, mouse sensitivity, inverted vertical stick and camera shake options. Settings are local to this computer. DistrictCheck exercises the map, adjusts look speed and checks an indoor cache before and after rebuilding the district.

Three new custom effects from Sound provide a coil discharge, boss cue and loot signal. The source take is Art/FieldEffects.wav. Clips 15 through 17 in Content/Audio use the same 48 kHz mono 16-bit PCM format as the existing effects. No soundtrack was added.


## Round 19 · Regression and visual fixes

The first compile flagged a HUD member while the shared header was being updated. A fresh build succeeded. The team then ran the Unreal suite using disposable profiles. The controller smoke test recorded a kill, 21 rounds left, a 1.55 s reload timer, forward movement of 376 cm, recovery at 135 HP as Medic, and transition to sector 2. The expansion trial exercised all 48 weapon swaps, a temporary on-disk checkpoint, revive, refund, core cycling, nine capstones and practice isolation.

The 16-sector endurance simulation used actual combat with perfect targeting and simulated gamepad controls. It reached sector 17 in 313.6 seconds of simulation with 315 kills, four major victories, 38 weapons and level 26. This is an automated regression check, not an estimate of typical player progress. The campaign survey generated 120 distinct maps with five street plans, 1,494 rooms, 960 caches and 30 major warden starts.

Independent reviewers found reversed lettering, a redundant evade prompt and a gear label crossing its beam. The follow-up adjusted sign rotation, contextual danger text, medical markers, gear label readability and local lighting. The armory now previews the damage bonus earned at MK 3. The expanded controller script also opens the full collection, sorts by rarity, filters by class, switches guns and checks that the practice inventory stays separate.

The follow-up passed all six groups. Another endurance run reached sector 17 in 309.2 simulated seconds with the same 315 kills, four major warden victories, level 26 and 38 guns. A second survey produced the same map, room, cache and warden counts.

## Round 20 · Local development release

Use [Play.cmd](../Play.cmd) with this computer's Unreal 5.9 installation. The build and verification scripts live beside the project. [Capture.ps1](../Capture.ps1) captures fresh game frames with an isolated profile, checks for missing shots and requires the scripted tests to pass. [Verify.ps1](../Verify.ps1) runs headless checks. Each command waits for the relevant engine process directly so other applications sharing Unreal services can keep running.

See the [playtest record](../Previews/Playtest.md) and [field manual](../Skills.md). The source archive includes the Blender files, exported models, sounds, configuration, Unreal source, review notes, optional Unity editor importer and previews. It excludes campaign saves, local test logs, engine binaries and derived build data.
