# Heirloom • Continuity and equipment checks

[Player guide](../Heirloom.md) · [Equipment and settings](../Previews/Heirloom.md)

## First campaign

The editor trial uses a new campaign on seed 757. It takes the player through practice, a weapon drop, spending a point, a defeat, a retry, three district bosses, and the fourth sector’s warden. The aiming fixture turns the camera. The game handles movement, trigger input, cooldowns, magazines, enemy attacks and damage. This provides a repeatable progression and presentation test. Player judgment and physical stick feel need separate testing.

Run `Verify.ps1 -Only FirstLightCheck` for that campaign. For timings and a machine-readable summary, run `Rounds/ProfileCampaign.ps1 -Scenario FirstLight -Width 1920 -Height 1080`. The fixed simulation uses 30 updates per second. Read the measured elapsed times separately from that simulated rate. The profile includes the cost of the Development Editor.

## Resume and recovery

`Verify.ps1 -Only ResumeCheck` starts three separate editor processes under one temporary session ID. Each uses synthetic checkpoints in a new verification directory. The writer records a defeat, an earlier district selection, equipment and two insignia claims. The reader must recover the same district and reward with one deliberately truncated test checkpoint. The last process repairs the synthetic pair. The checker compares process IDs, expected writes, hashes, district layout and the exact gun and rarity.

## Equipment, controls and motion

The chest animation has a matching legacy comparison. Its controller test examines opening, the displayed award and cleanup. In the training planner unspent Alloy and the current gun remain unchanged until a valid quote is accepted. The honors tests cover eligibility and menu navigation. The audio and display tests use an isolated panel. They cannot overwrite a player's configuration.

Run `Capture.ps1 -HeirloomOnly` for the complete set of 25 stills. `Rounds/RecordTake.py` records an excerpt in a disposable directory and checks decoded frame count. It requires FFmpeg and a unique take name. For example, use `python -B Rounds/RecordTake.py Heirloom 30 145 ChestReview --height 1080`.


## Release validation

All 135 entries in the editor checklist passed. The automation entry included 135 cases. The first run exposed a name conflict in test discovery and a walkthrough that counted district bosses as wardens. The new walkthrough now verifies each closing boss, each elite reward, and the separate warden counter. The three-process recovery test restored the same district, gun and rarity from a damaged pair of disposable checkpoints.

The [equipment gallery](../Previews/Heirloom.md) contains 25 verified 1280 × 720 frames. The 1080p chest animation check decoded all 145 frames with no holds. Geometry checks covered 1,435 meshes and 3,268,877 triangles. A separate 1080p campaign pass ended in sector five after 47 kills, 151 shots, 19 spells and one retry. These timings come from an offscreen editor on a fixed simulation clock.

The Windows Shipping target compiled. File checks cover the launcher, target architecture, cooked content, archive integrity and asset hashes. The standalone stayed closed and both campaign checkpoints matched their original hashes.