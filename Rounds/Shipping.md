# Fluxfall | Horizons

This cycle covered 40 numbered feature and verification rounds. The teams worked in parallel with shared integration builds.

| Rounds | Focus |
| --- | --- |
| [61 to 70](Horizons.md) | Six district plans, workshops, trees, landmarks, skiffs and weather |
| [71 to 80](Tactics.md) | Flanking, spacing, triage, attack timing, telegraphs and gait |
| [81 to 90](Mastery.md) | Doctrines, progression, calibration and targeted duplicate drops |
| 91 to 100 | Materials, first-person animation, controller integration and Windows delivery |

[Previous cycle](FrontierIntegration.md) · [Gallery](../Previews/Gallery.html) · [Test results](../Previews/Playtest.md)

## 91. Signal lighting
Replaced a debug material dependency with a project-owned unlit shader for glowing landmarks, effects and machine cores. The authoring script enables instanced meshes. The project explicitly cooks this material, the enamel shader and the new exterior finish.

## 92. Exterior finishes
The Cladding shader projects joints, lip highlights, mill marks and recessed fasteners onto building surfaces using world position and the face normal. Distance filtering fades small features. The first Windows cook exposed an HLSL reserved word. The corrected shader compiled in the final cook and the material checks now reject fallback warnings.

## 93. Stock movement
A damped spring adds a lateral response to the weapon model. The impulse changes with ammunition, weapon class and aim state. The spring never changes the hit ray. The controller test checks that it settles after a burst.

## 94. Reload animation
The outgoing and incoming magazine follow separate arcs, and a late pull signals the action closing. Sprint carry and lateral lean now blend into the resting pose. A smooth draw curve eases weapon swaps.

## 95. Shot feedback
The sight responds to the equipped weapon's spread, aim and recoil. Cyan confirms an ordinary hit, gold indicates a critical hit and an expanding red cross signals a kill.

## 96. Controller integration
L3 cycles three skill pages. LB changes Forge pages. The controller test pins and focuses a gun, selects a doctrine, replaces it and returns to combat. Two new offscreen frames document these screens.

## 97. Desktop exit
At the title, B or Escape opens a separate confirmation. A or Enter saves the campaign and exits. A failed write keeps the game open. Shipping disables the development scenario flags. The packaged quit path has not been exercised interactively.

## 98. Integration tests
Verify.ps1 requires the tactics and mastery cases in addition to the original nine. SurveyCheck requires all 16 plans. Capture.ps1 checks 56 fresh frames in three groups. The gallery also displays 15 Blender renders.

## 99. Windows Shipping build
[PackageWindows.ps1](../PackageWindows.ps1) compiles the project, cooks the Entry map and runtime assets, stages a compressed pak and archives the standalone game with prerequisites. Windows x64 requires DirectX 12 and Shader Model 6. Run the script from a source checkout with Unreal 5.9 and the Windows C++ toolchain installed. It does not run the game.

## 100. Package inspection
[VerifyPackage.ps1](../VerifyPackage.ps1) checks both Windows binaries, the loose-file manifest, redistributable, required assets and configured startup map. It extracts the pak and compares the 156 model files, 18 effects and six portraits to their source hashes. The final Windows zip was checked separately. Neither archive contains player saves. Runtime startup, physical gamepad feel and audio balance remain untested in Shipping.
