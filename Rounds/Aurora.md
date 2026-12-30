# Aurora

[Player guide](../Aurora.md) · [Unreal views](../Previews/Aurora.md) · [Design research](ExpeditionDesign.md) · [Blender studies](../Art/Aurora.md)

The Expedition branch uses three signed dungeon records per profile. Each successful crossing requires valid station and guardian progress for that chamber. A clear checks the profile, destination and expected win number before it can grant the next receipt. The warden room makes its stations optional. Completing a rotation does not advance the regular keep.

The 48 new weapons occupy slots 400 through 447. In Expedition, 407, 423 and 439 first come from the corresponding dungeon. In Campaign their level gates are 690, 750 and 810. A serial restore test keeps the old collection and valid mastery. The practice inventory is separate.

## Reproduce the checks

Run Verify.ps1 with AutomationCheck, AuroraCheck, VaultWorldCheck, AuroraArmsCheck, AuroraArtCheck, AuroraIronsCheck, BreezeCheck, BreezeLowCheck and BreezeOriginalCheck. The replay positions a disposable operator at interactions and accelerates damage in fights. The separate terrain test drives the ramps, and the two visual trials use controller input to aim, fire and reload. The weather comparison uses four fixed districts with three settings. Capture.ps1 -AuroraOnly records 172 frames.

Art/Vaults.blend and Art/Breeze.blend are editable Blender masters. See Art/Vaults.md for the cover image prompt. To recreate the offline planners run python -B Art/arsenal.py then python -B Art/workshop.py. Check the exported previews with node Art/arsenal_test.cjs and node Art/workshop_test.cjs.

## Controller and verification

The keep board now repeats the held direction on both shoulders and their keyboard equivalents. StrongholdCheck uses a deliberately long inventory to catch reverse repeat, wrap, release and simultaneous button regressions.

The single-process checklist remains available as Verify.ps1. With sufficient free memory, `python -B Rounds/VerifyTogether.py` can run independent headless trials using separate temporary profile roots. Rendering, automation and the three-step resume test stay on the main worker. Use `--plan` to inspect the groups. All cases still run in fresh editor processes. Missing reports, stale results and duplicates are errors.

## Release checks

The attachment sweep now covers all 53 current receivers plus the five alternate base receivers. The sight test samples both magnifications for each family. The resume replay gives the simulated confirmation one input tick to reach the dungeon before checking the actual chamber and retained loot.

The ThreeJourneys automation test interrupts a copy of the second record in each of Campaign, Expedition and Swarm. It then restores and repairs each profile, rejects a cross-mode write and confirms that an earlier reward cannot pay twice. This uses transient arrays. The disk recovery test separately exercises three processes under an isolated directory.

An interrupted current-engine save without its footer can look like a legacy file. Check for the tagged object end, including the optional GUID marker, before decoding inventory arrays. Older engine versions keep the compatibility reader. The original run tried every truncated prefix of 18 disposable editor records outside the complete legacy body boundary. None of the 6,865,830 cuts matched the required shape. A valid object still goes through normal deserialization, version, journey and rotation checks.
