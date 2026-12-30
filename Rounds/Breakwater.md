# Breakwater • Application, gamepad and encounter checks

[Player guide](../Breakwater.md) · [Captures](../Previews/Breakwater.md) · [District atlas](../Previews/Atlas.html)

## 1221–1260 • Lighthouse

The field guide reads the active operator, spell slots and current weapon. Campaign prompts wait for a quiet moment. Controller calibration and reading the guide share a return path without spending points.

The [Titan assembly](../Art/Beacon.md) has 18,560 triangles and 78 sections. The attack system transforms weak points using the same shoulder pose as the visible Fresnel lenses. Timing checks cover acquisition, uninterrupted sweep contact, early and late interrupts, the enraged hammer and boss recovery. A legacy fixture retains the original attacks. The general expansion scenario now verifies the actual lamp warning, beam contact and hammer rather than assuming the Titan fires projectiles in that phase.

## 1261–1300 • Battalion

The [seven ground rigs](../Art/Battalion.md) share a three-distance articulation system with close details for moving hands, feet, heads and equipment. The field dossier identifies 18 enemy families. A campaign study only counts a defeat when the player also clears the district.

The first integration run found two older encounters referencing a missing core after conversion to the new rig. The live component reference now follows the animated head on the closest model and the integrated shell on the cheaper models. The rig check exercises 42 distance switches and verifies each reference. A mixed crowd sample used 118 parts, 378 sections and 52,088 triangles. This measures geometry in a scenario, not frame rate.

## 1301–1340 • Railhead

The [four regional rail sets](../Art/Railhead.md) include 56 exported pieces and 122,578 triangles before reuse. Crossing lights, directional indicators, actual contact and a player-triggered reversal share the train clock. Hitting a switch can stagger regular ground enemies. It does not stop a warden.

The native generator checked 832 grids, 10,347 interiors, 2,688 halls, 120,960 routes and 18,036,416 wall and aperture samples. All 4,160 objective sites had a return route. The saved 640-grid comparison produced its original digest. Atlas tests include keyboard navigation, virtual gamepad controls, resizing, filters, timeline, wheel and drag. The engine trial also walks 288 entrances across the 24 new districts and checks 48 switches.

## 1341–1380 • Maelstrom

The [new sea wardens](../Art/Maelstrom.md) have articulated jaws, coils, secondary motion and interruption states. The Kraken assembly uses 23,168 triangles and the Hydra 20,248. Their two alternate relic modes retain independent mastery and progress. The gauntlet lends the player a temporary build.

A test placed a warden behind cover and missed the intended lane. The corrected scenarios check the warden in two reachable campaign arenas, including an actual reinforcement before remaining wrecks expire. Separate captures now cover the opening attack and the fully exposed model. The original encounters remain available through developer comparison flags.

## Controller and reliability

The monitor uses Unreal’s input device registry and local-player routing. The simulation fixture feeds synthetic states to the panel without touching device assignments. A separate 120-frame observation with a connected Xbox controller saw one XInput device assigned to player one on every frame. No physical buttons or vibration were exercised.

A background worker in the editor hit an assertion in SparseArray during a Dossier capture. The same offscreen session passed on retry and again after rebuilding. The event is recorded for follow-up. A repeatable cause has not been established.

Run from the source project after compiling the Development Editor target.

~~~powershell
python -B Art/validate.py
python -B Rounds/VerifyFrontiers.py 832 757 fresh
.\Verify.ps1
.\Capture.ps1 -BreakwaterOnly
.\Rounds\ObserveController.ps1
~~~

Offscreen image review and instrumented scenarios use temporary profiles. The Windows Shipping executable remains closed during this process.


## Release validation

All 102 editor checks passed. These included 101 Unreal automation cases, controller and HUD routing, two controller routes totaling 540.9 meters, raised-deck combat and an accelerated run through 321 kills and four boss wins to sector 17. The sector survey loaded 832 maps from 104 plans and counted 10,347 rooms, 6,656 caches, 4,160 objective sites, 840 atria and 208 warden encounters. The 15 screenshot sessions produced 163 views. See the [capture index](../Previews/Breakwater.md).

The Windows Shipping cook reported no errors or warnings. The integrity check covered the launcher, executable, prerequisites and 1,405 required entries. Both existing development checkpoints retained their original hashes. All interactive runs were editor checks with separate or synthetic state. The packaged executable remained closed.
