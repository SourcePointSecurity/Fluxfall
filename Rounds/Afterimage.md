# Afterimage • rounds 1181–1220

[Operator guide](../Afterimage.md) · [Unreal gallery](../Previews/Afterimage.md) · [Blender sources and rig notes](../Art/Afterimage.md)

## 1181–1190 • character art and motion

Echo carries a clock dial. Ferris has a levitating magnet and spinning saw. Each has a distinct portrait, 18-joint full figure and an animated deck assembly. Afterimage.blend contains pursuit, discharge and presentation sequences plus a hardware view. Quantized Unreal poses share the Blender transforms. Asset checks covered 43 additions, 288 assembled poses, 960 gait samples and 41,472 camera projections. The full mesh audit reads the actual exported triangle files.

## 1191–1200 • powers

Backtrace keeps a four-second position and direct hit record. It samples no more than 132 poses and 72 contacts. A replay rechecks the target and intervening surfaces at release. One shotgun trigger contributes at most one mark. Delayed seed and bloom share the original trigger. Replay fire earns no ammunition, weapon mastery or additional tape entries.

Lodestone checks the aimed target, then moves in steps of at most 1/90 second. Each contact is distinct. An obstacle on return can force retracing or a break. Catching requires a prior impact, clear return segment and an 88 cm catch window. Practice dummies and wardens ignore the operator stun. Switching operator, restarting and leaving the range clean up the transient parts. The portable combat host exercised 8,398 cases at 20 through 240 Hz. The editor trial adds real actor lifetime, surface and input checks.

## 1201–1210 • talents and controls

Each operator has two three-deep paths with two ranks per talent, a style choice and follow-up options at levels 2, 8 and 18. The self-contained planner covers 14 portraits, 28 presets, 84 path choices, 30,618 rank and style combinations, cooldowns and seven level boundaries. Crew navigation was exercised through both controller and keyboard events. Previous roster indices and shared campaign progress are preserved.

## 1211–1220 • visual revisions and release checks

The first engine review caught a bright featureless projection. The vertex color now carries the authored armor contrast with a separate low emission mask. A test checks for dark and light groups in the generated geometry. A segmented rim distinguishes a gold outbound saw from a jade returning saw. The wake narrows near the hand. A failed-target message now retires when a new target locks or the cast begins. A regression checks both stages. Fresh frames cover the lock, release, hop, inward flight and catch.

~~~powershell
python -B Art/validate.py
python -B Art/AfterimageQA.py --pins --icons
python -B Art/crew_planner.py
node Art/crew_test.cjs
python -B Rounds/VerifyFrontiers.py 640 757 all
.\Verify.ps1 -Only AutomationCheck,AfterimageCheck,CastListCheck,DeckCheck,HandCheck,PathsCheck
.\Capture.ps1 -AfterimageOnly
~~~

The rendering pass checks 12 combat views, six Crew views and 16 flight deck views. Testing uses disposable in-editor campaigns and simulated controls. It does not establish physical gamepad feel or standalone performance.

## Release validation

The post-reboot editor run passed all 87 scenarios, including 88 Unreal automation cases and 86 other gameplay checks. The endurance run reached wave 17 with 321 kills, four boss wins, level 26 and 76 weapons. The 640-sector survey covered all 80 layouts, 8,150 rooms and 3,200 objective sites. All 860 exported meshes passed, totaling 2,237,539 triangles. The launcher, executable, pak integrity and 1,159 packaged resources passed inspection. Both campaign save files match their original hashes. Trials used simulated controls. The physical controller and standalone build were left untouched.
