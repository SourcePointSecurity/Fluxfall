# Lodestar • rounds 1101–1140

[Field guide](../Lodestar.md) · [Gallery](../Previews/Lodestar.md) · [Blender animation and art](../Art/Lodestar.md)

## What changes in a fight

* 1101–1105. The Sundog tracks distinct targets to either side of an impact. Rapid hits on a single target still count toward a split.
* 1106–1110. The Chasm separates a tap, a charged pair and a timed pair. Firing two shells starts the reload if both barrels are spent. The support hand moves with the cycling fore-end on single shots.
* 1111–1115. Bellvine seeds sweep a 7.5 cm radius along their flight path. An embedded seed retains the firing weapon's traits after a swap. A sector change retires both active and pooled actors. Collision uses the same wall, shield and target ordering as Nightglass. See [Unreal's trace overview](https://dev.epicgames.com/documentation/unreal-engine/traces-in-unreal-engine---overview).
* 1116–1120. The Krait rewards releasing after six hits and pressing inside the marked return window. Keeping RT down still delivers the sixth-round bonus. The input paths reflect the [Xbox guidance for multiple ways to activate controls](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107/).
* 1121–1125. A further 64 permanent items, Zenith and Polaris grade progression, elite requests, upgrade previews and Conduit partner recovery extend inventory and Forge behavior. Profile fixtures include legacy collections and maximum-value duplicate traits.
* 1126–1130. Four animated bodies share attachment fittings, magazine motion and operator grips with independently driven shutters, petals, rotors, cooling ports and guide lights. Seventeen original cues accompany techniques and upgrades. The Chasm uses a shared report for single and paired shots with a separate freeze sound.
* 1131–1135. A compile-time comparison links grip and finish profile counts. Preview and action use the same grain direction. The controller fixture tests movement, receipt inspection, studio and paid promotion. The Workshop draw path is restored, with a gallery assertion that the selected receiver actually reached its research panel. Tier hints refer to the next locked level.
* 1136–1140. The armory now tests both page edges and movement over the previous 272-item boundary. The gallery includes separate single- and double-shell timing, healing after a switch and research without spending Sparks.

## Reproduction

Run in the extracted source root after building the editor target. The geometry and planner checks are independent of the editor. The Gauntlet trial captures 25 poses, the cross-weapon combat trial 9 images and the upgrade trial 5. The latter uses a prepared level 500 state to exercise otherwise distant content.

~~~powershell
python -B Art/validate.py
python -B Art/LodestarQA.py
python -B Art/LodestarQA.py --highline
python -B Art/LodestarQA.py --medic
python -B Art/LodestarQA.py --arcane
python -B Art/arsenal.py
python -B Art/workshop.py
node Art/arsenal_test.cjs
node Art/workshop_test.cjs
.\Verify.ps1 -Only AutomationCheck,LodestarCheck,LodestarArtCheck,LodestarKitCheck,HandCheck,GrainCheck,PlainCheck
.\Capture.ps1 -LodestarOnly
~~~

The planner swept 605,472 distributions and 576 trait pairings. Blender checks cover eight scenes, 7,488 motion samples and separate glove sets. The pre-integration combat harness exercised the shot logic in 4,199 simulated cases at 20 through 240 Hz. Full editor results follow separately.


## Release validation

All 80 isolated editor scenarios passed, including 83 Unreal automation cases and 79 gameplay scenarios. The campaign survey covered 640 sectors and all 80 plans. The endurance trial ended at wave 17 with 321 kills, four boss victories and 76 weapons. The grip sweep tested 43 families and 12 operators. All 788 geometry files passed at 2,200,324 triangles in aggregate. The archive check covered launcher, x64 binary, prerequisites, pak integrity and 1,068 required resources. Both campaign saves retained their original hashes. Trials used simulated control events in Unreal. Physical gamepad behavior and running the packaged executable remain untested.

