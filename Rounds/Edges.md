# Melee weapons checks

[Player guide](../Edges.md) · [Screens](../Previews/Edges.md)

## Equipment and attack checks

[Strike handling](../Source/Flux/EdgeFight.cpp) dispatches the equipped weapon and its combo. [Locker data](../Source/Flux/EdgeLocker.cpp) stores quantities, upgrades, skills and technique choices. The [equipment view](../Source/Flux/EdgeUI.cpp) and [techniques view](../Source/Flux/EdgeArtsUI.cpp) share [two pages of twelve tabs](../Source/Flux/EdgeTabs.h). Compare the [rules](../Source/Flux/EdgeLaw.h) with the input path when changing the default binding or Quickdraw alternate.

Use the [automation tests](../Source/Flux/EdgeTests.cpp) and [range replay](../Source/Flux/EdgeTrial.cpp) together. Watch for an extra attack on menu close, a held input producing a fresh combo after a reconnect, or a practice loan changing the saved kit. Verify all 24 family films with `python -B Rounds/StageReels.py --only edge --thorough`.

## Native coverage

Use `-FluxTrial -RenderOffscreen -UseFixedTimeStep -FPS=60 -NoGamepad` in a development game. Add one test switch per run.

| Switch | Scope |
| --- | --- |
| `-FluxEdgeTrial` | Starter gear, upgrades, three controller layouts and keyboard actions |
| `-FluxEdgeArts` | Both techniques for every family, all 48 forms, guard, counter and finish |
| `-FluxArmature` | 144 additional weapons, 561 moving links, 24 techniques, 12 walls and 12 delayed attacks |
| `-FluxArmature -ClassicArmature` | Repeat that roster with the untiled material fallback |

The [additional automation tests](../Source/Flux/ArmatureTests.cpp) cover migration from a full twelve-family locker, all 96 class affinities, physical files and 523,584 pose samples. [Armature Works](../Art/ArmatureWorks.md) includes the Blender rebuild procedure and the options for selecting a smaller native sample.

## Offline coverage

Run `python -B Art/CheckEdgeArts.py --browser` from the project root to check the [trainer](../Previews/EdgeArts.html), all 288 weapon portraits, 48 techniques and 672 viewport layouts. Run `node Art/EdgeArtsTrainerTest.js` for 6,096 builds, 73,152 equipment combinations and 60,960 delayed-effect examples. The [technique guide](../EdgeArts.md) includes direct links to specific builds and covers the controller mappings for both the game and the offline page.
