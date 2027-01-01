# Designing melee techniques for Fluxfall

## What the team studied

- Bungie lists a benefit for blocking at the right moment and a separate payoff for a charged strike. That gives the player two distinct reasons to watch a fight. [Bungie’s Eternity’s Edge entry](https://www.bungie.net/en/Explore/Detail/DestinyInventoryItemDefinition/2782325301)
- Digital Extremes describes a short visual opportunity ahead of an enhanced heavy attack. The studio also documents a predictable hit-count option for players who prefer a rhythm they can plan around. [Warframe Update 35](https://www.warframe.com/en/patch-notes/pc/35-0-0) and [Update 35.5](https://www.warframe.com/en/patch-notes/pc/35-5-0)
- 2K presents weapon categories with distinct attack rates and impact profiles alongside random item variation. A player can recognize the combat role even when the item roll changes. [Wonderlands melee weapon guide](https://playwonderlands.2k.com/game-guide/gear-loot/melee-weapons/)

## What changes here

Give each family a resource shared across its twelve weapons. Track confirmed swings once apiece so a wide axe cannot fill the meter in one hit. Holding melee remains a way to keep fighting. A fresh tap spends three charges on an equipped move only if it hits. Every family starts with two choices and can switch freely. Family XP earns new tactical choices and keeps all old mastery points intact.

Use the wind-up of a deliberate swing for a timed guard. A successful guard reduces a real incoming hit and opens a brief, lower-cost counter. It has a shared recovery timer to prevent equipment swapping from bypassing it. Wounded-target finishers use the regular damage and phase systems. No automatic kill or forced boss transition is needed.

The locker needs to show the two techniques, the currently fitted one, any locked tiers and the next XP threshold in a single view. Ready prompts should show the active binding. The meter, charge count and timing text must communicate the same information with sound, extra motion and flashes all turned off.

## Teaching what happens after contact

Eight techniques on the first page give players a decision after the first hit. The Dawnwheel returns to a moving player. Cloudcall and Keel arc stay where they landed. Storm lamp rewards holding ground. Both Rook shield techniques wait for one incoming hit. The guide lets players compare two outcomes with the same build and inspect the final frame without animation.

The portable C++ study exports native contact samples for each weapon, both techniques, both reach settings and both mastery widths. It also exports the follow-up timing, radius, target limit, boss reduction and counter strength for each signature. The guide uses level ground and illustrative formations. Terrain, navigation, enemy movement and intervening cover still need the in-game trials. A dedicated Storm lamp example starts closer than a maximum-reach strike so the player can stay in range for the entire hold.

Each of the twelve families on the second page has a right-hand technique with a separate travel clock. The trainer reads its delay, duration, power, contact radius and target cap from [ArmatureTravel.h](../Source/Flux/ArmatureTravel.h). The [native exporter](EdgeArtsStudy.cpp) samples the same paths as the game, dividing each trip into 72 steps per second and rounding up to a whole number of steps. The trainer tests a target against each reached segment in three dimensions. An enemy identity can be charged damage once in a delayed strike, including at the intersection of two cuts.

Two projections make the flail and star pick easier to read. The side view shows the flight, including how less overhead clearance shortens a fall. The plan view shows the affected floor area and the positions of nearby foes. The examples use a clear training floor, a body radius of 18 cm and gravity of 980 cm/s². In combat, Unreal checks the actual scene and each foe's size. Epic describes how blocking contacts limit a sweep in [Traces Overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/traces-in-unreal-engine---overview). See [Armature Works](ArmatureWorks.md) for the world and camera checks.

## Offline coverage

The matrix covers 7,620 mastery choices across 91,440 weapon and build combinations. The 26 follow-ups contribute 79,248 example scenes. Every 720 × 360 Blender portrait is embedded as a transparent WebP. The 4 × 15 atlas keeps one 256 px square per move. The guide uses the native PCM cues at 48 kHz and plays them only on request. It layers movement and impact for the mechanical weapons and schedules the first successful secondary hit at its sampled time.

The [Node test](EdgeArtsTrainerTest.js) checks controller reconnects, held controls, stick dead zones, charge timing, keyboard commands, movement preferences, weapon art, target positions and audio scheduling. The [Chromium test](CheckEdgeArts.py) loads the file offline, decodes all 360 images and the full atlas, and checks 60 techniques at 14 viewport widths. Both tests use simulated input. A physical controller and an Unreal combat session remain separate checks.
