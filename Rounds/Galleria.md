# Galleria • rounds 1141–1180

[Field guide](../Galleria.md) · [48 in-game frames](../Previews/Galleria.md) · [Blender reference](../Art/Galleria.md)

## Art and gameplay

* 1141–1145. Four architectural trades carry distinct materials, silhouettes and service marks. The 28 façade modules plus the two-tray cabinet use original Blender assets.
* 1146–1150. Stamp positions cover eleven shell types. Heights follow the actual roof line. The runtime builds a street batch and an interior batch in local coordinates. Existing floors, doorways and collision remain authoritative.
* 1151–1155. A 2048-square linear texture stores relief and wear in one sample. Lighting and backlit instruments distinguish enamel, stamped metal and painted louvers. An initial screenshot inspection found legacy status panels covering two interior displays. The updated room uses only its own display at that position. A matched pixel test now checks visible coverage as well as camera and geometry. See [Epic on packed texture masks](https://dev.epicgames.com/documentation/unreal-engine/using-texture-masks-in-unreal-engine).
* 1156–1160. The cabinet offers one lasting choice per eligible sector. The new-weapon tray favors firing styles missing from the collection. The alternative improves the current weapon without replacing its original traits. The comparison card and grant use the same calculation. The design follows the emphasis on distinguishing useful affixes in [Blizzard's Loot Reborn notes](https://news.blizzard.com/en-us/article/24077223/galvanize-your-legend-in-season-4-loot-reborn).
* 1161–1165. A fresh aim hold is required. A released input, changing tray, swapping, firing, moving, dodging and taking damage cancel the hold. The controller test covers the 650 ms post-spawn protection followed by 160 ms neutral input, prevents double collection on retry and checks ammo at the trait cap.
* 1166–1170. The field caches connected entrances with traversable ground on both sides. Ordinary ranged enemies must establish sight to start a warning. Closing markers share a doorway budget. Breaking sight during the warning costs the attacker recovery time. A reaction to a hit must have a reachable hidden endpoint. Candidate filtering and scoring are informed by [Epic's cover query example](https://dev.epicgames.com/documentation/en-us/unreal-engine/environment-query-system-quick-start-in-unreal-engine).
* 1171–1175. Closer to the threshold, pursuers reduce sideways movement to avoid catching on the jamb. A stranded attacker has to recover behind cover or give a visible warning. Five body points are considered when checking concealment. The original rules remain available through the ClassicTactics test switch.
* 1176–1180. The paired editor trial recorded a first doorway warning at 0.250 s versus 0.017 s with the classic rules. The sampled gap rose from 0.217 s to 0.867 s. The new run recorded one denied shot, one withdrawal and one recovery. These timings describe a single scripted encounter.

## Matched captures

Both scenes passed across all 15 cameras with identical plan IDs, wave, map and objective signatures, random state and trade populations. The coverage check uses fixed regions at 1280 × 720. Differences between GPUs may affect the pixel counts. Visual comparison is still useful for evaluating readability.

~~~powershell
python -B Art/GalleriaQA.py
python -B Art/GalleriaPlanes.py
python -B Art/GalleriaTile.py --verify
python -B Rounds/VerifyFrontiers.py 640 757 all
.\Verify.ps1 -Only AutomationCheck,GalleriaCheck,ClassicGalleriaCheck,TacticsCheck,ClassicTacticsCheck,CabinetCheck
.\Capture.ps1 -GalleriaOnly
python -B Art/GalleriaCompare.py Saved/Verification/GalleriaShots.log Saved/Verification/ClassicGalleriaShots.log --pixels Saved/Screenshots
~~~

Additional audit of 1,360 combinations measured at most 60 new components and 66,716 triangles per layout. The Blender contact pass reported no disconnected meshes. The 640-sector navigation fingerprint remains 8163915949400554676. The comparison uses Pillow and NumPy.

## Release validation

The full editor run passed 85 scenarios, covering 86 Unreal automation cases and 84 other gameplay checks. The endurance run reached wave 17 with 321 kills and four boss victories. A 640-sector survey covered all 80 layouts. Geometry checks covered 817 models and 2,206,641 triangles. Windows checks passed for the launcher, executable, prerequisites, pak hashes and 1,103 required resources. Both save files matched their original hashes. Testing used simulated controls in the editor. The physical gamepad and standalone executable stayed untouched.

