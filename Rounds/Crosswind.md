# Crosswind • Firearms, sky districts and interior lighting

[Player guide](../Crosswind.md) · [Unreal views](../Previews/Crosswind.md) · [Companion and patrol tests](Pathfinder.md)

## 1501–1540 • Brassline

[Four new mechanisms](../Art/Brassline.md) support 64 variants. Each has its own drill, technique hit, action and reload. The Blender projection check tests 360 muzzle rays per mechanism as well as sight clearance and both grips. The models use 21,760 triangles for Bobbin, 23,564 for Ratchet, 22,718 for Accord and 14,812 for Shrike. The 28-view in-engine test checks the animation through fire, return and exchange.

The permanent catalog now spans 400 weapons, 47 model families and 16 tiers. A long accelerated loot trial checks all 396 eligible entries before level 962 and verifies that the remaining four cannot drop early. It continues to the final unlock and checks ownership of every entry. A separate fix restored family names in Elite Requests. The array length is checked at compile time. The offline Arsenal test checks 775,200 distributions and 576 partner affix cases. The Workshop checks all 400 previews across 47 filters.

## 1541–1580 • Skyvault

[Skyvault](../Art/Skyvault.md) adds 56 model files and 97,780 triangles before reuse. Four trades provide six district plans apiece. Both directions of each launch have their own targets. The engine checks 144 hall entrances and 192 arcs and observes two landings. The circuit test covers eligibility, rewards, per-district credit and cosmetics. Test discovery now compares the named Unreal automation cases with the registrations in the source. This revealed and corrected a missing client context in the circuit test.

Native generation checked 1,024 unique grids with 12,650 interiors, 3,264 halls and 154,752 routes. There were 27,401,408 wall and aperture samples. All 5,120 objectives had a return route. Offline atlas tests compared every map coordinate with the native dump and exercised ten viewport pairs, keyboard, pointer, wheel and simulated controller navigation.

## Check the light on the displays

Two shadowed exhibits had almost no readable surface color. The early captures of Limestone Baths and Ink Observatory measured 93.08% and 95.51% nearly black pixels inside the same central rectangle. The display now uses two local, shadow-free lamps. A soft directional fill reaches shaded sides of nearby geometry. The geometry test checks lamp direction and reach. New measurements were 0.019% and 0.443% respectively. The four exhibit crops had medians between 26 and 91 on a 0–255 scale. The thresholds are specific to these test cameras. Dark scenes elsewhere require a visual review.

The source includes original captures for comparison. The new rail and underwater views use separate filenames so previous release galleries still point to the original light.

## Reproduce

After building the Development Editor, run these from the project folder. The commands use temporary profiles for engine tests.

~~~powershell
python -B Art/validate.py
python -B Art/BrasslineQA.py
python -B Art/SkyvaultQA.py
node Art/arsenal_test.cjs
node Art/workshop_test.cjs
python -B Rounds/VerifyFrontiers.py 1024 757 fresh
.\Capture.ps1 -CrosswindOnly
python -B Rounds/ReviewFrames.py Saved/Screenshots --sky
.\Capture.ps1 -PathfinderOnly
.\Verify.ps1
~~~


## A later train route

The first full pass reported 116 successes and two failures. Both train variants lost the test vehicle inside Levity Quay. Seed 757 placed the route in sector 97, previously 79. The test used a level-one operator with 100 HP. A ground strike through the shield removed 48.912 HP and the post-expiry bolt removed another 61.140 HP. Their combined damage caused death and a sector restart, clearing the vehicle just before the last camera check.

The trial now measures each hit separately, restores its test operator’s HP between the two probes and fails directly if the character dies or the sector ends. The shield still has to intercept all 16 protected bolts over four lines. Each station still requires a ground strike to bypass protection and an ordinary bolt to hit after expiry. No campaign health or damage values changed.

## Release validation

The editor passed all 118 checks, including 117 Unreal automation cases. With seed 757 the accelerated loot sweep obtained all 400 weapons after 14,444 defeats. This is an eligibility and collection test, independent of player pace. The plan survey covered 1,024 maps. Fourteen image sessions delivered 170 verified 1280 × 720 frames across both [Pathfinder](../Previews/Pathfinder.md) and [Crosswind](../Previews/Crosswind.md), plus separate rail and harbor lighting reviews. The mesh audit counted 1,276 model files and 2,762,043 triangles.

The standalone Shipping target compiled. Package checks verified the Windows launcher and target architecture, installer, cooked materials, map, archive integrity and packaged model, audio and portrait hashes. The editor tests used disposable profiles. The standalone executable stayed closed. Both campaign checkpoint hashes matched their pre-test copies.
