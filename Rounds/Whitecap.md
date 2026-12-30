# Whitecap • field notes

[Controls and survey rewards](../Whitecap.md) · [29 editor captures](../Previews/Whitecap.md) · [80 district maps](../Previews/Atlas.html)

## Ice changes how a fight moves

A player can build momentum on one side of a hall, coast into cover, and aim to stop. An incoming front slows ordinary exposed enemies more than the player. The shared weather clock pauses in menus. Expedition code restores friction on departure, death and sector changes.

The four districts in each region share an industrial trade. The differences include raised crossings, the orientation of the long hangar, four facade styles, the history display, and the placement of two ice lanes. Twin heater consoles, illuminated H signs, ceiling lamps, pipe runs, kick plates, vent panels, drain gratings and a framed display help orient players in a large hall. Only physical walls, covers and the stations block gameplay.

## 1061–1100

| Range | Changes | Verification |
| --- | --- | --- |
| 1061–1064 | Added four harbor plans with ice and hangars | Loaded every hall with two lanes and two shelter beacons |
| 1065–1068 | Added four observatory plans and their sightlines | Checked long passages and door collision in both directions |
| 1069–1072 | Added four geothermal plans | Verified recovery routes and three survey positions per map |
| 1073–1076 | Added four wind station plans | Tested mirrored plans, deployment and shuffled selection |
| 1077–1080 | Built regional Blender sets, two levels of detail and articulated heater parts | Checked 45 exported meshes, 75,366 triangles and coplanar surfaces |
| 1081–1084 | Added gliding, steering, braking and movement restoration | Replayed 48 traversals covering 80,340 movement updates |
| 1085–1088 | Added front warnings, roof safety, heater charge and wind | Used simulated stick and aim input over 181.88 m with a 14.73 m/s peak |
| 1089–1092 | Built survey tracking, an animated instrument and persistent scan state | Replayed a partial scan, menu pause, completed scans and a banked reward |
| 1093–1096 | Added calibration, weapon mastery, alloy choices and the expanded atlas | Compared rewards at their limits and tested map controls from 320 to 1,500 px |
| 1097–1100 | Improved hall lighting and fixed the exit rehearsal and five broken route forks | Verified all five starts per new district and compared the navigation grids before and after |

## What the first test caught

**Shelter exit.** The trial was taking heat at the south console and attempting to leave via the north wall. That crossed the room while the storm was ending. The corrected trial checks that the console and planned exit are within 4.2 m. It walks outside under full wind power and checks that protection lasts, expires naturally and leaves no stale movement state after a redeploy.

**Alternate routes.** In 40 of the initial 640 sectors a rally pad sat 28.28 m from the insertion point. It was reachable, but timed courier routes must begin at least 32 m away. Lantern Drydock, Polar Archive, Echo Transit, Crosswind Yards and Sled Exchange each had one misplaced pad. The revised survey exercises both branches for each possible origin. A separate before-and-after comparison of per-sector occupancy grids and room geometry changed only these 40 cases. The other 600 retained the same layout, geometry and selection order. The pinned current survey fingerprint changed from `2199242065951368879` to `8163915949400554676` after this comparison.

The standalone C++ map validator covered 640 distinct grids with 8,150 interiors, 2,304 halls, 84,096 traversal checks and 3,200 objective sites. Older campaign selectors retain their separate reference results.

## Reproducing the checks

Run these commands from the extracted source folder with a C++20 compiler available. The native survey does not perform Unreal physics or draw images. The editor tests cover the actual collision, controller path and menus.

```powershell
python -B Art/validate.py
python -B Art/WhitecapQA.py
python -B Art/WhitecapPlanes.py
python -B Rounds/VerifyWhitecapPilot.py
python -B Rounds/VerifyFrontiers.py 640 757 all
python -B Rounds/Atlas.py
python -B Rounds/AtlasTest.py
.\Verify.ps1 -Only AutomationCheck,WhitecapCheck,SoundingsCheck,SurveyCheck
.\Capture.ps1 -WhitecapOnly
```

## References

Movement uses Unreal’s [ground friction](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/GameFramework/UCharacterMovementComponent/GroundFriction?application_version=5.5) and [velocity integration](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/GameFramework/UCharacterMovementComponent/CalcVelocity?application_version=5.5). The warnings combine motion, color, text, sound and vibration following [Xbox guidance on multiple sensory channels](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/103). The optional detours draw on the exploration rewards in [Digital Extremes’ Angels of the Zariman](https://www.warframe.com/en/patch-notes/pc/31-5-0).


## Release validation

The complete editor run passed 77 scenarios comprising 79 Unreal automation cases and 76 other gameplay checks. The endurance run reached wave 17 with 321 kills and four boss victories. A 640-sector survey covered all 80 layouts, 8,150 interiors, 5,120 caches and 3,200 objective sites. Geometry checks covered 759 models and 2,026,392 triangles. Windows checks passed for the launcher, executable, prerequisites, pak hashes and 1,022 resources. Both save files matched their original hashes. Testing used simulated controls in the editor. The physical gamepad and standalone executable stayed untouched.

