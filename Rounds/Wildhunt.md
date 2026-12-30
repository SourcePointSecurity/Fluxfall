# Fluxfall | Wildhunt

[Thirty Unreal frames](../Previews/Wildhunt.md) · [Unlock a focus](../Arcanum.md) · [Operator builds](../Skills.md) · [Player guide](../README.md)

Three enemies can change which shot you want to take. Pick one to track, use its behavior against it and earn a permanent way to change a spell. Try Pack Bell when a Sentry lines up a shot. The wolf moves past a nearer, idle enemy to break the attack.

These work numbers track implementation and verification tasks that share builds.

| Work | Result |
| --- | --- |
| 381–384 | Three silhouettes, articulated Blender rigs, animated projectors and optics, independent attack cues. [Study](../Art/Wildhunt.png) |
| 385–388 | Reserve heavy attacks across the squad, leave recovery time after a hit and avoid a precision lock on a bound player. |
| 389–392 | Projector and ally link, angled panel collision, shield capacity and break feedback, flanking and direct counterplay. |
| 393–396 | Weevil changes position and fires a swept arc. Its three landing pulses continue even if the launcher falls. The Sentry freezes its aim before firing. Cover and sideways motion can defeat it. |
| 397–400 | Per-family progress, one shared bonus step per sector, a boss fallback, saved claims and permanent focus ownership. Existing tomes and catalysts keep their own progression. |
| 401–404 | A controller-accessible focus page, progress meters, unlock notices, four equipment emblems and wearable Blender meshes. [Study](../Art/FocusStudy.png) |
| 405–408 | Projector-seeking branching lightning, a contact mine, a moving storm and interrupt-seeking wolves. Active casts retain their settings. |
| 409–412 | Per-family material control, machined highlights, grip masks and paint wear with a shared 512-pixel linear tile. |
| 413–416 | Consistent tangent frames across the arsenal. Paired offscreen comparison of 30 rigs with and without the workshop material. Six pairs are in the gallery. |
| 417–420 | Automation for progress and migration, targeted offscreen combat and controller trials, full-campaign regression checks and release verification. |

## Verification

Run `Verify.ps1` with an up-to-date Development Editor, then `Capture.ps1 -WildhuntOnly` for the staged combat, equipment and finish comparisons. These use temporary profiles and simulated input. No physical controller timing was measured.

- Mesh checks passed on 318 models with 848,192 triangles. The pose check covered 30 weapon anchors, 13 hand meshes, 10 operator pins and 3,030 samples. The workshop pass covered 182,240 triangle frames without fallback.
- Seven specialist cases passed. The controller trial recorded twelve views and checked seven moving storm pulses, replacement of a focus during a cast and two successful wolf interrupts.
- Both GPU material trials covered all 30 rigs and checked the selected material path. The new surface trial also checked its texture, section vertices and tangent frames. Use `-NoSurfaceFinish` for the older material.

## Design references

The team drew on Blizzard's [monster family discussion](https://news.blizzard.com/en-us/article/23308274/diablo-iv-quarterly-updatefebruary-2020) for the distinct combat roles and Valve's [AI Systems of Left 4 Dead](https://cdn.akamai.steamstatic.com/apps/valve/2009/ai_systems_of_l4d_mike_booth.pdf) for attack pacing. Blizzard's [Loot Reborn](https://news.blizzard.com/en-us/article/24077223/galvanize-your-legend-in-season-4-loot-reborn) informed the permanent focus collection. Fluxfall's unlock steps, timing and balance are project decisions.

## Release validation

Both builds and all 19 check groups passed, including 28 Unreal automation cases. The first endurance run stalled in sector five. Its controller aimed at the same standing height for all three specialist silhouettes. Updating only the test's target selection to follow their actual critical volumes allowed two full runs to reach sector 17, with 320 eliminations, four bosses and 71 weapons apiece. The sector survey covered 480 maps, 36 plans, 7,729 rooms, 3,840 caches and 2,400 sites. The Windows launcher, executable, prerequisites, pak and 397 game resources passed verification without opening the standalone. Both existing campaign save hashes matched the original files.
