# Signal Works implementation and checks

## Body and aim

The eleven regular ground roles use three visual tiers. The simulation owns movement and collision. It supplies position, uniform scale, heading and four values on `B.Sight.Body`. The animation reads this motion after navigation and uses the same `B.Lift` as the combat samples. A custom creature, contraption or boss follows its own rig.

| Value | Unit and meaning |
| --- | --- |
| Air | Centimeters above the traversable floor |
| Climb | Vertical speed in cm/s. Positive at zero lift during the pre-jump crouch |
| Land | Compression fading from one over 0.22 seconds |
| Dodge | Signed lateral intensity, positive to the right |

The close rig transports each stance contact through the previous displacement and inverse yaw. A contact releases at toe-off, during a jump, across a teleport or when an attack takes ownership. Extreme turns can shorten a stance to keep boots apart. The two-link knee solver closes the legs and the existing sole correction handles ramps. The spine, shoulders and visor counter the weight transfer. Secondary movement fades under reduced camera motion. Principal windups and impacts stay readable.

`RivetArmature.h` solves a 29 cm upper arm and 34 cm hydraulic sleeve toward a palm socket. A second palm wraps the angled grip at local `(15, -10, 0)` on the Longglass, Sheaf and Stovepipe. Ranged casts solve the 11 cm bore offset before applying recoil. A gun fires from its animated socket when the path is clear. A crossed, obstructed or invalid socket falls back to the original body emitter. The existing aim point, projectile speeds, cone angles, roster slots and blast schedules are preserved. A Mender tracks a visible patient without retaining a pointer across enemy removal or changing its combat target. `ClassicSidearms` selects the original castings and emitter.

An airborne kill carries bounded vertical momentum to the supporting plane. The same mechanism now handles the Reaper. On a ridge, the final support fit includes the held equipment.

## Rendering budget

The nearest four eligible rigs have up to 13 mesh components, including one held item. The two extra sections use the existing Galleria finish and the body signal. An armed medium or distant rig still uses five components. Its shoulder incorporates the firearm or tool and its three-dimensional firing point. Up to 11 rigs remain within the combined close and medium budget. The following triangle counts include the fitted armor and held equipment together.

| Role | Close | Medium | Distant | Close sections |
| --- | --- | --- | --- | --- |
| Vanguard | 13,058 | 1,552 | 964 | 17 |
| Lancer | 11,406 | 2,512 | 1,056 | 22 |
| Bulwark | 12,344 | 3,104 | 1,064 | 20 |
| Reaper | 12,599 | 1,376 | 804 | 17 |
| Sentinel | 8,682 | 2,256 | 700 | 18 |
| Harvester | 9,610 | 1,848 | 736 | 18 |
| Mender | 9,422 | 2,196 | 768 | 18 |
| Bastion | 9,186 | 2,152 | 764 | 18 |
| Scorpion | 8,978 | 2,128 | 772 | 18 |
| Sapper | 9,214 | 2,248 | 820 | 18 |
| Monk | 9,231 | 2,276 | 804 | 18 |

The installer verifies all three tiers plus the sleeve before switching an actor. A missing part falls back to the original rig. The castings use existing finish maps. One signal material instance drives the head, sleeve and gun.

## Reproduce the checks

1. Build `RivetArmsProbe.cpp`, `SignalWorksProbe.cpp`, `SignalFloorProbe.cpp`, `RivetFallProbe.cpp` and `SignalMotionBake.cpp` in `Rounds` as standalone C++20 programs. Run them from the project root. The first three exercise motion, grips, recoil, aim and deck clearance. The fourth writes data for `python -B Art/RivetFallCheck.py`. The last writes 27,885 transforms into `Saved/Release13/SignalMotion.csv`.
2. `python -B Art/RivetArms.py --validate` compares every weapon mesh and its generated part table. To regenerate, use Blender in background mode on `Art/RivetArms.py`, then `Art/SignalWorks.py` with `-- --refresh-poses`. Add `--render` after the Blender argument separator for a local preview.
3. Run Blender in background mode on `Art/SignalWorksCheck.py`. It reopens both studios and checks all 195 frames at 60 Hz. `RivetArms.blend` holds the instruments and reduced shoulder models. `SignalWorks.blend` contains fitted bodies, 143 moving components and timeline markers from advance through release.
4. Unreal automation includes `Flux.Arena.RivetMotion` and `Flux.Arena.SignalWorks`. The offscreen replays in `Verify.ps1` use `RivetMotionCheck`, `SignalWorksCheck`, `RivetGuardCheck` and `ImpactCheck`. The movement replay checks 11 roles, eight jumps, 14 lateral moves and eight interrupted falls. The weapon replay changes distance tiers on stock and fitted bodies, invokes real enemy attacks and checks the resulting bolts, zones, recovery, guard and casts. Repeat `-FluxSignalWorks` with `-ClassicSidearms` to verify the original fallback. Add `-FluxShots` for visual review.

[Field guide](../SignalWorks.md) · [Base armor](RivetGuard.md)
