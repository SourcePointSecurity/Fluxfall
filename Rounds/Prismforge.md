# Prismforge • rounds 901–940

[Open the fitting guide](../Prismforge.md) · [View the Unreal captures](../Previews/Prismforge.md) · [Inspect the Blender models](../Art/Prismforge.md)

These are development work packages. Multiple packages share integration builds and regression runs.

| Rounds | Player change and engineering work |
| --- | --- |
| 901–904 | Sector boss drops, permanent blueprints, target priority and duplicate guards. |
| 905–908 | Per-weapon pairs, two favorites, veteran migration and bounds checks. |
| 909–912 | Anchor, Drift, Blink and Still. Movement and aim control the spread window. |
| 913–916 | Lockstep, Tandem, Loom and Pendulum. Consecutive hits, target changes, spells and rhythm feed four different bonuses. |
| 917–920 | Committed shot ownership, delayed impacts, single-trigger credit and practice exclusions. |
| 921–924 | Preview panel, controller and keyboard navigation, overwrite confirmation and timed-run lock. |
| 925–928 | Eight Blender assemblies, silhouettes, Cycles icons and emissive signal masks. |
| 929–932 | Mount profile generator, dovetail geometry, static clearances and animated slides. |
| 933–936 | Mirrored pistols, finish bench, removable components, reload motion and gold trim. |
| 937–940 | Native simulations, Unreal movement checks, matched capture runs, distribution checks. |

## A pair worth trying

Set Anchor and Lockstep on a burst rifle to commit to one target. Save it in A. Switch to Drift and Tandem for moving through a group and save the pair in B. Both pairs stay with this weapon. You can still keep different fittings on another copy in your collection. Gold is a visual mastery reward. Choose a component for its play style.

## Attachment alignment

Following the local coordinate approach in [Epic’s socket guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-sockets-with-static-meshes-in-unreal-engine), each receiver uses its own named placement data. Fluxfall builds procedural mesh components, so it composes transforms at runtime and checks the contact planes against the exported vertices. Duet reverses the mounting transform on the opposite weapon and uses the independent left slide position.

The seat solver checks 41 physical rigs, including two older receivers, across 39 weapon families. Its smallest measured clearances were 0.155 and 0.172 cm. Module-to-module spacing stayed at least 5.717 cm in the motion study. These are offline sampling results. The in-engine seat check caught a reversed side bracket on the first attempt. The revised transform puts the foot and receiver contact points in the correct order in Unreal coordinates. The player prompt now names the eligible sector boss.

## Test path

The development harness swept 6,800 pair and weapon combinations, 500 releases per combination, 1,024 reward seeds and 1,320 layout cases. Those checks use portable rules and synthetic state. For the included tests, run `python -B Art/PrismSeat.py`, `python -B Art/PrismDynamic.py`, `python -B Art/PrismQA.py` and `python -B Art/PrismPlanes.py` at the source root with NumPy installed. `Capture.ps1 -PrismforgeOnly` runs the tactical and fitting views in the editor. `Verify.ps1` also checks loadout safety, projectile credit, slide tracking, bench visibility and the classic receiver fallback.


## Release validation

Passed 66 Unreal automation cases and 62 additional editor checks. Simulated controller input drove the attachment workflow and both receiver modes. The survey traversed 480 sectors across 64 plans. The endurance run reached wave 17 with 320 kills and four boss defeats. Mesh validation covered 631 meshes and 1,614,154 triangles. The gallery contains 30 full-resolution frames. Windows checks covered the launcher, x64 executable, prerequisites, pak integrity and 839 resources. Both player saves matched their baseline hashes. The standalone and a physical controller were not used in these checks.

