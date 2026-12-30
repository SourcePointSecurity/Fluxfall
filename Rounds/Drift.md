# Fluxfall | Drift

[District, hunt and boss gallery](../Previews/Drift.md) · [Player guide](../README.md) · [Previous release](Wildhunt.md)

**An alternative to standing still.** The new pads provide a few seconds of protection while you heal or reload. Because the screen also blocks outgoing fire, stepping around the end is an opportunity to ambush a pursuer. Orrery tests a different instinct. When the aperture flashes, you can choose to hold your ground long enough to land an interrupt.

These work numbers identify related implementation and test tasks that share builds.

| Work | Result |
| --- | --- |
| 421–424 | A suspended ferry, casting machinery, hanging bells and star charts in four original districts. [Blender studies](../Art/Drift.png) |
| 425–428 | Street plans 36–39, connected station halls, roof landmarks, themed lighting, interactive relay sites and two approaches to a courier route. |
| 429–432 | Preserve earlier saved maps through the current sector. New sectors use a 40-plan selector. Keep a saved boss selection associated with the existing layout. |
| 433–436 | Pressure pads, a fixed collision plinth and a timed visibility screen. Four draining lights plus rise, warning and recharge sounds communicate the cycle. |
| 437–440 | Optional marked opponents, eight combinations of finish conditions, a map brief and a control to hide the extra cues. |
| 441–444 | Three one-time rewards per sector. Mastery follows the weapon that earned it, including delayed hits. Death keeps paid rewards and resets the active hunt. |
| 445–448 | An articulated celestial boss with a following pupil, working shutters, rotating armillary rings and twin telescopes. [Orrery](../Art/Orrery.png) |
| 449–452 | Alternating crossfire, a low sweep checked against player height and obstruction, and satellite area attacks. Timing a critical hit opens the eye and cancels a move. |
| 453–456 | Thirteen-boss rotation, a third Gauntlet encounter, new attack sounds and visual warning geometry. |
| 457–460 | Playtest and collision fixes, extra route tests, two-seed layout survey and Windows release checks. |

## Verification

Run `Verify.ps1` with a current Development Editor. For the 28 full-resolution offscreen frames run `Capture.ps1 -DriftOnly`. The control events and profiles are simulated.

- A capsule sweep found that a gate pier blocked the eastern flank of the first screen. Moving the screen four grid cells west resolved the physical obstruction. A nearby marker still occupied a navigation cell on the other side. Moving the smaller marker and its trim opened the approach for enemies too.
- After both changes the 20 in-engine plate checks passed. The four approach sequences check initial sight, the timed cover cycle, safe routes, the four-bar display and restoration of line of sight. The first includes standing on the spent pad and stepping off to rearm it.
- The native probe now samples a complete flank route on either side of each generated pressure screen. Using 480 sectors with seeds 757 and 613749 gave 50,400 and 49,392 navigation paths respectively, with 2,400 objective sites and return paths in each survey. Seed 757 recorded grid digest 2748138450399577413.
- Mesh validation covered 333 models with 868,596 triangles. The boss study included 193 pose frames and 2,940 checks of lines to moving targets.
- The hunt trial verified target handoff, map navigation, hiding markers and paid rewards. The Orrery trial checked attack commitment, the sweep at different heights, an accurate interruption, wreck animation and a single warden reward.

## Design references

Riot's [The Creation of Split](https://playvalorant.com/en-us/news/dev/the-creation-of-split/) informed the choice to test both routes around every screen. Epic's [Collision Overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/collision-in-unreal-engine-overview) informed the use of separate responses for movement and visibility. The optional reward tiers draw on the approach to local objectives in [Blizzard's Diablo IV notes](https://news.blizzard.com/en-us/article/24123440/diablo-iv-1-5-0-patch-notes) and [Bungie's Destiny 2 update](https://www.bungie.net/7/en/News/article/destiny_update_8_1_0). The routes, implementation and reward values are original to this project.

## Release validation

Both Unreal targets compiled successfully. The complete editor suite passed 30 automation cases and the fixed-step combat, controller, arena and persistence scenarios. The endurance test recorded 321 kills, four defeated bosses, level 26 and 71 guns. The engine survey passed all 480 sectors, 40 plans, 7,644 rooms and 2,400 objective sites. A separate C++ fixture verified 50,400 routes and 2,400 return paths including the corrected transfer-pad flank. A further 28 offscreen frames are in the gallery. The packaged Windows launchers, prerequisite installer, pak and 420 required resources passed verification. Both existing profile hashes matched the baseline. Controller coverage uses simulated input. The standalone executable was kept closed.
