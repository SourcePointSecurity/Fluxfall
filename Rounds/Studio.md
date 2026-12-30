# Studio • Character motion and materials

[Operator controls](../Studio.md) · [Motion and finish gallery](../Previews/Studio.md)

## Compare the same view

Use `Capture.ps1 -StudioOnly` with a matching Development Editor build. This runs thirteen scripted sessions in the editor. They cover character inspection, movement, gunplay, weapon finishes, gateways, the skyline and the two combat layouts. Each scene uses a fixed simulation step. The comparison frames use the previous treatment of the same subject. The camera and animations can change as part of that comparison.

Run `python -B Rounds/ReviewMaterials.py Saved --studio` against those logs and frames. The log check reads the loaded texture and the number of available mip levels. It also checks for a visible change on screen. To check the full character carousel, run `python -B Art/Portraits/Frames.py Saved/Screenshots --log Saved/Verification/StudioShots.log --minimum-width 1280`. Repeat with `--legacy` and `OldStudioShots.log`.

## Artist checks

Run `python -B Rounds/CheckStudio.py --blender` to validate the operator hierarchy, poses, grip positions and finish tile in temporary storage. Blender reopens the project assets in background mode. The test does not export over the original art. Run `python -B Art/validate.py` for the full mesh catalogue.

## Play checks

Run `Verify.ps1` for the complete checklist. `Verify.ps1 -Only GunplayCheck,MotionCheck,CombatHUDCheck` exercises the new controls and visual transitions alone. `Rounds/ProfileCampaign.ps1 -Scenario Gunplay -Width 1920 -Height 1080` records frame intervals. Use the same arguments with `-Classic` to compare. A fixed time step and editor overhead make these measurements specific to the test setup.

The release tests use disposable profiles. The controller probe reports the connection and readable axes separately on the day of each check. A physical play session is the remaining way to assess rumble, button feel and stick tuning on your controller.


## Release validation

The editor completed all 148 checklist entries including 139 automated cases. Scripted captures produced 180 gallery frames across thirteen sessions. A separate 1080p review of Kestrel decoded 175 distinct frames. These captures used a fixed simulation step.

Blender and geometry checks covered 34,584 poses, 1,018 mount checks, 1,558 meshes and 3,545,795 triangles. The first gallery pass uncovered a delay in the material build. After the fix, the 4096 texture reached full residency in 15 of 16 portrait samples and 42 of 47 weapon samples. Smaller mip levels still appear during streaming and on distant surfaces.

The Windows Shipping target compiled. The launcher, cooked content and both archives passed file checks. The standalone stayed closed. Both campaign checkpoints matched their original hashes.