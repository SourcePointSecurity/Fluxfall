# Combat tactics and animation, rounds 71–80

The 23 existing enemy types keep their reach, travel speed and damage. The changes below affect how enemies close, coordinate, telegraph and recover. The policy code lives in `Source/Flux/Tactics.h`, encounter integration in `Encounter.cpp` and tests in `Tactics.cpp`. The four transient fields on `FHostile` reset with each spawn. They do not touch the save format.

| Round | Goal | Implementation | Check |
|---|---|---|---|
| 71 | Break up single-file rushes | Assign each arrival a persistent side, balancing the team. Add stronger lateral approach for skirmishers and lancers when the next 120 cm of the route are open. Fade the bias near melee range. | Balanced 18 arrivals, checked approach limits, straight boss approach and close range. |
| 72 | Give ranged enemies distinct movement | Skirmishers orbit, gunners alternate sides between volleys, artillery holds its rear band. Reverse direction when a lateral step fails. Guarding slows movement. | Swept 101 range fractions across all 23 profiles. Checked reversal, retreat and pursuit. |
| 73 | Reduce crowd jams | Scale separation by both chassis. Drop lateral bias after 0.45 s of obstruction, then separation after 0.65 s. Restrict relocation to stalled pursuits and reject points closer than 18 m. Prefer hidden points and add a grace period. | Compared equal and oversize separation. Reviewed the proximity guard and walkability checks. |
| 74 | Stagger simultaneous windups | Rank ready combatants by waiting time. Limit close windups to two and committed charges to one. Allow two, three and four ranged windups from waves 1, 6 and 15. Reserve a short gap after each ranged start. Bosses retain their schedule. | Checked both budgets on waves 1 through 20, including simultaneous starts and boss exemption. |
| 75 | Make medics work behind cover | Rank wounded allies within 15.5 m by missing health fraction and require clear line of sight from the medic. Recheck at release. An ally can receive aid when the player is hidden. | Checked the medic hold band and retreat. Reviewed target lifetime across swap removal and fallback visibility. |
| 76 | Make aim predictable and dodgeable | Ranged rifles, reapers and bastions snapshot horizontal lead from capped velocity at windup. Cap prediction at 0.22 seconds, drop the offset through cover and preserve the snapshot through release. | Checked nonzero lead, upper bound and exclusion of dash and wasp attacks. |
| 77 | Show where an attack will land | Pooled bars mark a locked charge lane or converge on the attacker. Scorpions, sappers and monks have longer warnings. Charge steps stop at the remaining duration and check contact across the traversed segment. | Checked warning durations and boss timing. Reviewed dash and marker path checks. |
| 78 | Show time remaining on floor hazards | Counter-rotating chevrons expand toward a fixed damage boundary in the final 0.82 seconds. Quake chevrons track the moving wave. Clean up both meshes on expiry and sector reset. | Swept 111 clock samples for monotonic progress and endpoints. Reviewed marker teardown. |
| 79 | Reduce foot sliding | Use measured displacement, chassis scale and damped stride. Side steps use lateral leg rotation, reduced forward swing and alternating foot lift. Ignore teleports for gait. | Checked planted, stationary and raised foot samples. |
| 80 | Make flight and interruptions readable | Bank into lateral movement, pull back during charge and dip on release. Accelerate core rotation during windup. Fold stunned arms over the class pose with a blended recovery, leaving rotors free. | Checked signed bank, neutral pose, flight amplitude and easing boundaries. |

## Verification

MSVC 2022 compiled the standalone policy suite with warnings treated as errors. It returned zero. Run from a Visual Studio developer prompt from the project root. Compile into a fresh scratch subdirectory.

```bat
mkdir Saved\TacticsCheck
pushd Saved\TacticsCheck
cl /std:c++20 /W4 /WX /DFLUX_TACTICS_STANDALONE "..\..\Source\Flux\Tactics.cpp" /Fe:FluxPolicies.exe
FluxPolicies.exe
popd
```

The same checks are registered as `Flux.Arena.Tactics` in Unreal development builds. A nonzero result identifies the failing round. The standalone suite covers policy math. Integration testing still needs the engine for collision, line of sight, actor movement, marker cleanup and pose quality.
