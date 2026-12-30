# Fluxfall 1.0 • Delivery and play checks

[What’s new](../Launch.md) · [Release gallery](../Previews/Launch.md) · [Artist index](../Art/ArtistIndex.md)

## Menus and combat

The spell preview checks an affordable purchase, both selected schools and a swap. The controls test runs the pause, reconnect and remap cases without moving a live controller. The bolt test follows fast projectiles at different simulation rates and checks the difference between a blocked shot and a hit.

## Characters, weapons and districts

The three named guardians have new layered forms and telegraphs. The close, medium and distant views check appearance across those changes. Movement checks cover walking, reacting to a hit and moving from flat ground onto ramps. The field test checks new props, placement and the number of visible parts. The gallery includes the previous visual treatment as a control.

## Reproduction

- Build the editor with Build.cmd. Run Verify.ps1 for the full regression checklist or use `-Only` with a list of exact names. The replay scripts isolate simulated controls from physical devices.
- Run `Capture.ps1 -LaunchOnly` to reproduce the visual checks in a hidden editor. Screen captures come from controlled sessions. They do not establish packaged performance.
- Run `python -B Rounds/StartBook.py` to regenerate the player reader, then `python -B Rounds/CheckBook.py "Start Here.html" --thorough`. The reader test uses a local browser with Playwright. Its requests must stay offline.
- PackageWindows.ps1 builds and checks a fresh Windows directory. Run `python -B Rounds/CheckDelivery.py --pre-bundle` after packaging, then `python -B Rounds/BundleWindows.py` and `python -B Rounds/CheckDelivery.py` to verify the complete delivery including the handbook. Run `python -B Rounds/BundleSource.py` to export the source tree.
- For a full content scan run `python -B Art/AuditAssets.py . --launch --package Releases/Launch/Windows --full`. This scan covers the source models and the packed resource manifest. VerifyPackage.ps1 also verifies extracted bytes for models, sounds and portraits.

The Windows and source archives exclude user saves. Runtime checks are run in Unreal Editor. Opening the Windows executable and testing a physical controller remain separate acceptance checks.


## Release validation

Unreal Editor completed 158 checklist entries, including 144 automation cases. The separate capture pass produced 79 frames across seven sessions. The controller checks used injected input in the editor.

The model audit counted 1,584 meshes and 3,591,411 triangles. The local handbook passed its offline checks. The Windows Shipping target compiled and the packaged content passed the file and asset checks. The standalone stayed closed. The campaign save files matched their original hashes.