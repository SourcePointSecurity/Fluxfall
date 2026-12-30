# Fluxfall | Breakline

Work after [Arcanum](Arcanum.md) brings the armory to 152 permanent weapons and the district generator to 32 plans. The first four additions start entering the drop pool by operator level eight. A fixed route to loot across all seeds would work against exploration, so a regular sector offers a short, optional hold in the open. The first few relays sit near the insertion lane. Later relays can move to different parts of the district.

[Field guide](../README.md) · [Captured gameplay](../Previews/Breakline.md) · [Model report](BreaklineArt.md) · [Districts](BreaklineWorld.md) · [Weapon economy](BreaklineLoot.md) · [Balance study](BalanceReview.md)

## Work record

The numbers track related units of implementation, review and testing. One compiled build can cover several units.

| Units | Work completed |
|---|---|
| 221–224 | Built a compact bullpup with a burst indicator, a drum launcher with a dial, an ion rifle with a charge ladder and a cable gun with a spool. |
| 225–228 | Separated magazines, action parts and inspection meshes. Measured muzzle transforms, added finish bindings and checked all four sight lines in Blender. |
| 229–232 | Appended 24 stable weapon IDs, added early unlocks, tuned cycle output against situational damage, and expanded collection filters and elite discovery. |
| 233–236 | Implemented timed three-shot bursts, gravity-driven shells, a single-target beam and controlled pulls. |
| 237–240 | Connected direct-hit bonuses to the firing gun, preserved delayed mastery on swaps, tested blast occlusion and checked repeat elite rewards against a normal kill. |
| 241–244 | Authored Lantern Court, Floodgate, Dry Dock and Helix Station with their own street layouts and landmarks. |
| 245–248 | Added Archive, Furnace Mile, Sky Garden and Relay Keep, each using the new six-door block and climate variants. |
| 249–252 | Added shutter movement, objective site selection, a fallback for active older layouts and grid tests for routes, rooms and caches. |
| 253–256 | Built the physical relay, approach and map cues, an interruptible charge, and a one-time saved reward. |
| 257–260 | Mixed six effects, mapped scalable controller feedback, reviewed in-engine gameplay, and tested deployment and progression with isolated profiles. |

## Combat decisions

**Follow the shell.** The launcher tracks its source weapon, starting damage, ammunition and aim. It uses a sphere sweep against level geometry plus segment intersections with enemy and supply volumes. Gravity steps are bounded at 1/90 second. This follows the principle of [substepping a curved path](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/Components/UInterpToMovementComponent/bForceSubStepping?application_version=5.5). Splash is selected after removing any direct kill from the array. A weak reference keeps the original target from taking the extra blast on surviving hits. Both shell splash and Storm Engine chains check line of sight.

**Pay for concentration.** Blue Arc's base output is lower than other automatic guns of its level. A sustained hit approaches 1.5× after 0.86 seconds. Release, a miss or a new target clears that bonus. Short hit intervals on the same actor roll into one total. This arose from reviewing the first sustained-fire capture, where separate numbers hid the ion beam.

**Reward positioning.** Harpoons move vulnerable enemies at most 4.75 metres and stop as they approach the player. Each step tests navigation and sweeps the victim's body. Armored variants, flying units and bosses hold position. A launcher lets the player punish the cluster. Positioning remains useful to operators who have not spent a single talent point.

**Stay readable.** Feedback strength is adjustable, including zero. The implementation uses [Unreal's native controller feedback](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/GameFramework/APlayerController/PlayDynamicForceFeedback?application_version=5.5), checked against the installed UE 5.9 declaration. Test profiles keep the motors off. A short sound, a shrinking cooldown or a changing gauge supplies the cue where touch is unavailable.

## Findings during integration

- Scene queries at arena creation missed the initial relay in a headless run. Placement now uses the generated, navigation-checked floor coordinate. The same runtime test verified the first site at (2050, −165, 0) cm, capture progress, decay outside the circle, completion, and a retry without a second payout.
- Killing an elite while escorts were alive previously allowed a guaranteed reward to be collected again on redeploy. A saved sector stamp guards the bonus. The test duplicates a synthetic profile, compares it to the ordinary kill and tome path, and checks every weapon roll serial.
- High-level builds can finish some boss encounters very quickly. The [balance review](BalanceReview.md) documents the benchmark and its assumptions. No automatic difficulty increase is applied to existing characters in this release.

## Reproduction

Run the editor and Shipping targets from the project folder using the installed Unreal 5.9 build scripts. Run `Verify.ps1` and `Capture.ps1 -BreaklineOnly` after a successful editor build. The scripts use disposable campaigns. For independent checks, run `python Art/validate.py`, `node Art/arsenal_test.cjs` and `python Rounds/VerifyFrontiers.py 480 757`.

Use `PackageWindows.ps1` with a fresh output folder. The package checker examines the launcher, binaries, prerequisites, map, boot settings, loose-file manifest and the extracted Pak. Run `python Rounds/BundleWindows.py` and `python Rounds/BundleSource.py` to make portable archives and verify them. Release tests do not launch the standalone executable or open a player campaign.


## Verified build

The final Editor and Win64 Shipping targets compiled in Unreal 5.9. All ten suites in Verify.ps1 passed, including 18 Unreal automation cases. The 60 Hz endurance run reached wave 17, 319 eliminations, four boss kills, operator level 26 and 64 weapons after 310.4 simulated seconds. A fresh 480-map sweep counted 32 plans, 7,679 rooms, 3,840 caches, 120 wardens, 2,400 relay sites and 337 atria. The separate portable solver checked 46,080 traversals. All 29 offscreen captures passed.

The last combat pass tied delayed shots to their launch build and weapon, including incendiary ticks and secondary environmental detonations. The live defender still decides armor, stun, exposure and critical contact. Swapping affixes during flight could previously multiply a shell's damage by another 1.44. A comparison of 311,296 synthetic attack cases and engine tests with a live weapon swap covered the fix. Reload time retains its completed fraction across changes to reload speed. Rapid damage is grouped per target with vertical room for health and warnings.

The model audit covered 207 meshes and 508,848 triangles. The portable guide covered all 152 weapons and 91,504 distributions. Windows staging passed launcher, x64, prerequisite, Pak and 257-resource checks. The packaged game was left closed. Gamepad input was simulated in Unreal. Hardware feel and vibration need a physical play session. Both pre-existing campaign files retained their original hashes.

