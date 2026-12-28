# Production 1.2.0

[Player guide](../Docs/Handbook/Production.md) · Selected views · [Building from source](../Docs/Handbook/Fieldbook.md#development)

This edition uses Fluxfall 1.2.0 as its release identifier. The named development milestones and their numbering are a separate series. Use one extracted Windows directory and keep the previous save folder backed up before updating. The entry map, project name, original slot 01 names and Windows save location are unchanged.

## Production 1.2 checks

- Run `./Verify.ps1 -Only AutomationCheck,LaunchGateCheck,PadJourneyCheck,RelayCheck,SwarmRunCheck` after compiling FluxEditor. LaunchGateCheck exercises startup, gamepad selection, back navigation, cancellation, deletion and pointer input using synthetic profiles.
- The automation suite includes Flux.Journey.ThirtySlots, Flux.Arena.SiegeRelease and Flux.Release12.FieldSalvage. The first checks independent profile identity, backup fallback and deletion failures. The combat and salvage cases exercise the scheduling and inventory rules independently of frame rate.
- Use `-FluxSiege` to opt legacy scripted game trials into the new reinforcement schedule. Ordinary play enables the schedule automatically. Story side missions keep their objective-specific rules.
- Back up all of SaveGames before installing. The original pair in each journey remains slot 01. Additional pairs use a two-digit slot number. Deletion verifies the current checkpoint bytes against the loaded profile before creating a recovery copy of each half.

## Earlier additions in 1.1

[Field partners](Partners.md) · [Build room](Builds.md) · [Operator powers](Daybreak.md) · [Armory and armor](Afterstorm.md)

[Trip finder](TripFinder.md) · [Reserve](Reserve.md) · [Warden crests](Wardens.md) · [District fights](Districts.md)

The offscreen Expedition pilot accepts `-TraverseCount=60 -TraversePairs -TraverseInvert` alongside the flags for LongExpeditionCheck. The optional endurance limit is 120 sectors. Set `-TraverseCount=120` and pass `--count 120` to the reader for a ten-chapter session. For a timing pass, omit `-FluxShots`. Use `python -B Rounds/Endurance.py LOG --count 60 --paired --invert --out Run.json` on a closed log. Frame intervals reflect fixed-step editor simulation and the local machine load.

The controller routes use the same combat inputs and menus. To exercise all four new operators and the other four pets run `python -B Rounds/VerifyTogether.py --only TockExpeditionCheck NoriExpeditionCheck CirrusExpeditionCheck GasketExpeditionCheck`. Tock covers four signed contracts to check the chapter transition, while the other three cover three contracts each. Each route earns its own points and pet medals, leaves the controller neutral after an earned kill, and waits for enemies to cause a defeat. The retry must preserve the district, contract, gear, currency progress and pet bond. Two routes use inverted aim, and two sign the alternate contracts. The starter route uses Moss and Faro.

Run `python -B Rounds/CheckEndurance.py` after TockExpeditionCheck to exercise the log reader against the original report and 27 altered copies in memory. Run `python -B Rounds/VerifyJourney.py` to check 103,680 synthetic Expedition states across eight seeds, including repeat milestone payments and supply routes. This native test substitutes a complete inventory, controlled loot rolls and XP balances. It measures rule eligibility and duplicate protection. Use the separate controller routes to test real combat.

## Controller and encounter regression checks

Run `python -B Rounds/VerifyTogether.py --only SignalCheck RelayCheck UpgradeCheck ExitReplayCheck OpeningCheck SurgeCheck PadRouteCheck RejoinCheck PadKeepCheck SwarmRunCheck` after building FluxEditor. SignalCheck uses disposable input and a separate pointer fixture. It exercises recovery, the desktop exit intent, held inputs, keyboard fallback, pitch, and calibration. RelayCheck exercises the production viewport and input registry with two process-local controllers, no Windows hardware and no physical driver changes. UpgradeCheck compares saved fields and recovery from interrupted writes across three synthetic journeys, entirely in memory. ExitReplayCheck flushes controller preferences to a disposable configuration, reloads them from disk, then closes the test process through the desktop exit button. OpeningCheck plays the opening seconds of 60 Campaign and Expedition districts. SurgeCheck samples 30 early Swarm openings, checking portal warnings, enemy spacing and sightlines. AutomationCheck adds timing, viewport and connection-policy tests. Run `./Rounds/ObserveController.ps1` separately to check the real platform policy, native discovery requests and live XInput mapping. Only count observed frames as connected when the mapper reports a routed device.

## Reproduce the checks

Use a clean Windows source extraction, a local Unreal Engine 5.9 installation, the Visual Studio C++ build tools and Windows SDK. The included PowerShell files look under the current user's Epic Games folder. Python 3 is needed for packaging. The handbook uses markdown-it-py and Beautiful Soup, its browser checks use Playwright with Chromium. Asset checks also use Pillow and NumPy. Original scenes are in Art and the game reads the exported meshes in Content.

1. Compile FluxEditor Win64 Development with Build.cmd. Build Flux Win64 Shipping through the Unreal build tool before using the SkipCompile option. PackageWindows.ps1 compiles both targets by default.
2. From the source root run `python -B Rounds/VerifyTogether.py --plan` to see the complete checklist, then `python -B Rounds/VerifyTogether.py`. Only eligible headless trials run concurrently. The renderer, pad replay and rotating checkpoint sequence run under controlled configurations. Use `--workers 1` to serialize the runs. With a saved transcript, use `python -B Rounds/ReleaseChecks.py <transcript>` to compare registrations, unique passes, fresh logs and checkpoint evidence. The same check compares independent renders with and without the airships and 2K surfaces. It verifies matching district and objective digests, random state, instance counts and collision counts.
3. For a visual regression run `./Capture.ps1 -ZenithOnly` followed by `python -B Rounds/CheckScope.py`. Use `./Capture.ps1 -AetherOnly` and `python -B Rounds/CheckMotes.py` to check for visible particle changes in ten matched scenes. To compare lighting across ten scenes with separate timing samples use `./Rounds/ApertureReview.ps1 -Paced`. The screen captures and timings describe the editor's offscreen renderer.
4. Run `python -B Art/validate.py`, `python -B Art/AuditAssets.py . --full --launch`, `python -B Rounds/StartBook.py` and `python -B Rounds/CheckBook.py "Start Here.html" --thorough`. The local browser test covers the offline articles, search, controllers, keyboard and operator gallery.
5. Create a source archive with `python -B Rounds/BundleSource.py`. Check every member against the live selection with `python -B Rounds/ReleaseAudit.py source --extract Saved/CleanSource`. Each extraction requires a new empty destination name inside Saved. A source copy excludes checkpoints, personal editor configuration, generated binaries and cache directories.
6. Run `./PackageWindows.ps1` using a fresh destination. It tests and extracts the pak, verifies the game mode and project version, checks the executable format and compares each audio, model and portrait file against source. Run `./Rounds/CheckRuntime.ps1 -Folder Releases/Production12/Windows -Version 1.2.0` to inspect direct and delayed imports. API set names are counted separately from Windows libraries available on this PC.
7. Use `python -B Rounds/BundleWindows.py`, then `python -B Rounds/ReleaseAudit.py windows --extract Saved/InstallCheck`. Confirm that the extracted Start Here.html passes the same browser checks. Each outer ZIP has its own SHA-256 file. Handbook/Files.sha256 lists every other member of the extracted Windows package.

## Handbook and editable art

Build the Field partners page with `python -B Art/partner_planner.py`, then check the emitted HTML with `python -B Art/partner_planner_test.py --native`. This uses Node.js and a C++20 compiler. It compares legal tree layouts, paired perks and skill effects with the game headers. Regenerate the main handbook with `python -B Rounds/StartBook.py` after changing the text, gallery or planner set. The planned Prizewind weapon grades come from PrizewindRules.h and Progress.cpp. The offline route tool uses the sector, level and contract you enter.

Use `python -B Art/CisternRebuild.py --blender "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe"` to recreate the reservoir and clockwork galleries in a private temporary folder. The test exports 32 meshes, reopens the Blender master for motion and material checks and compares the regenerated meshes to the game files.

## Combat model reads and corner navigation

The Folded Court, Guild, Maelstrom, Witness and Aegis guard meshes use a grouped first read. After exporting any of these pieces run `python -B Art/CombatParts.py` and then `python -B Art/CombatParts.py --verify`. The verifier compares the original mesh bytes against each of the 312 entries. Windows packaging checks the group before cooking and checks its extracted bytes. The original meshes remain available if the group is missing or damaged. Use `-LooseCombatParts` in the development editor to compare the individual files directly.

Run `python -B Rounds/VerifyIndigo.py` for the sector 114 corner at Indigo Meridian. The test rebuilds the room, checks a player-sized passage beside the bench and traces the enemy route through the door. The Unreal automation case `Flux.Arena.Nav` repeats the standing and jumping target checks. A controller rehearsal can also use the normal sticks to back out after a sustained movement stall. The 100-second limit without an elimination still fails the run.

## Replay the native simulations

Use `python -B Art/SkyTithe/Survey.py` to compare flight routes and two-gate races on the current 162 plans and the earlier 150-plan deck. The survey uses collision boxes and scripted movement. `python -B Art/SkyTithe/Survey.py 324 165791 all` selects a second seed.

From the root of the source kit run `python -B Rounds/VerifyMotion.py`. This checks jump input and ceiling clearance, stationary rear attacks, rooftop crossing rewards and airship paths against the C++ rules. It uses temporary compiler output and does not load a save.

Run `python -B Rounds/VerifyFrontiers.py 1296 757 all` for the full map and navigation sweep. This checks the new district order alongside earlier campaign rules. The [rooftop test guide](Zephyr.md) covers the offline atlas and a coordinate comparison for the same seed. Run `python -B Art/ZephyrCheck.py` to test clearance. Run `blender -b Art/Zephyr.blend -t 1 --python-exit-code 1 -P Art/ZephyrReopen.py` to compare the saved materials and polygons with the shipped meshes, then sample all three animated rotors.

Run `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/StratoStudio.py -- --verify` and `python -B Art/Strato.py --verify` to test the four saved floor materials and wrapped texture edges. The studio scene references its textures by relative path. Keep the four TGA files beside the project. Use `python -B Art/PursuitRead.py --verify` and `python -B Art/ParallaxRead.py --verify` to compare pose sheets without rewriting artwork.

The command `python -B Rounds/CheckCues.py` compares every PCM effect to the runtime audio table. It checks signed sample alignment, signal level, distinct files and full-scale peaks. The audio library contains continuous ambience as well as one-shot effects. The four airborne passes and combat accent also have a specific level and duration check in `python -B Art/MixParallax.py --verify`, which uses SciPy.

## Validation boundaries

A simulated controller provides reproducible movement, firing, navigation and reconnect tests. Several late-game scenarios stage targets, alter health or place actors at known points. The separate ObserveController.ps1 probe samples the first XInput device if one is present. Hardware feel and vibration need a physical play session. Static validation of a Windows package cannot establish startup behavior, display compatibility or performance on another machine.
