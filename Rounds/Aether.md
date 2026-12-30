# Aether

[Player guide](../Aether.md) · [Screenshots](../Previews/Aether.md) · [Enemy rigs](../Art/GiltCourt.md)

The six Wakecraft choices fit the existing four presets. A missing wake field preserves the current choice on an older preset. Sky Tithe uses one optional patrol job per eligible keep, a clear lane and an independent reward receipt. Three late Expedition lieutenants retain their existing guild and critical zones.

## Rendering

Twenty Niagara systems share five materials under Content/Finish. A maximum of 14 active effects and a budget of 224 particles bound these bursts. Essential combat information has its own rendering. The budget checks exclude decorative flashes behind the camera and within 1.75 m. MotesCheck and MotesClassicCheck use ten camera-matched pairs and a high-density run to test limits, cleanup and the no-effects path. Art/AetherFX.py builds the assets. Art/AetherAudit.py inspects saved systems.

## Verification

Verify.ps1 includes AetherCheck, AetherOldCheck, SkyTitheCheck, WakeCheck, FieldNotesCheck, PilgrimageCheck and PadKeepCheck. Capture.ps1 -AetherOnly covers 92 images. The targeted patrol, wake and Tithe scenarios set up specific conditions. Pilgrimage uses both keyboard and controller inputs through four districts on a temporary profile with seed 758. PadKeepCheck repeats the journey with gamepad inputs only, rejects any keyboard or mouse control, and requires a cast from both spell slots. It steers both sticks using test-only knowledge of the level and targets. It buys a skill, deliberately stops to let enemies defeat the operator and checks the checkpoint before returning to the route. This measures continuity and controls. A human player will take a different amount of time.

