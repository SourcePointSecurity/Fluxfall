# The third melee page

Open **Melee** with **LT + D-pad left** on Xbox or **B** on the keyboard. Step through families with **LB / RB** or **Q / E**. The final page holds six families, after which RB returns to the first Cutlass. Page Up and Page Down preserve the current column, skipping the last page when that column has no item.

Choose a weapon with the D-pad and press **A** to equip it. Use **Y** for Skills and **RT** for Techniques. Choose the technique with the D-pad and **A**. In Techniques, **X** toggles regular attacks only without losing the fitted choices. The default combat layout uses a right-stick click for melee, or **LT + right-stick click** with the quick weapon wheel active. The melee menu offers alternate D-pad and RB layouts.

The [offline trainer](../Previews/EdgeArts.html) has one entry for every weapon. Follow a name below to open that family's second technique with all branches available. This trainer has a separate controller layout. **RT** flips between pages, **LB / RB** switches families and a right-stick click inspects the cutout.

| IDs | Family | Technique A | Technique B |
| --- | --- | --- | --- |
| 288–299 | [Impact shunt](../Previews/EdgeArts.html#fit/24/11/6/127) | Compression pins a close opponent and can shield you. | Pile line drives a second wave up a tight column. |
| 300–311 | [Tide harrow](../Previews/EdgeArts.html#fit/25/11/6/127) | Wide furrow cuts hero recovery when both sides connect. | Drag net sends three soaking lines back toward you. |
| 312–323 | [Signal gaff](../Previews/EdgeArts.html#fit/26/11/6/127) | Cliff catch rewards a long opening thrust. | Snag line curves out and back through the group. |
| 324–335 | [Tether orrery](../Previews/EdgeArts.html#fit/27/11/6/127) | High tide restores mana for extra contacts. | Eclipse sends two charged weights around the first impact. |
| 336–347 | [Skate rotor](../Previews/EdgeArts.html#fit/28/11/6/127) | Skate cut adds critical chance and Haste. | Skipping teeth launches three bouncing blades. |
| 348–359 | [Pocket scythe](../Previews/EdgeArts.html#fit/29/11/6/127) | Reed bed opens strongly and heals on a kill. | Red moon sweeps two chilling crescents back through the group. |

Each family starts with one usable weapon. The remaining styles enter the drop pool at levels 3, 7, 14, 25, 45, 80, 135, 215, 360, 610 and 1,000. Skill and technique choices are tracked by family. Each of the 120 classes has four melee matches, including one of the six new families. Each match uses the class's existing damage bonus once.

## Animation and production checks

The [source scenes](ArmatureTide.blend) include one assembly and keyed first-person swing per weapon, with 241 samples covering inspection, contact, recovery, heavy attack and technique. The game uses the same transforms from [ArmatureMotion.h](../Source/Flux/ArmatureMotion.h). The 276 new moving pieces share authored grip and tip coordinates with the 72 inventory models. Sound files 2814–2837 contain the light and heavy wind-ups and contacts.

Run from the project root with the existing development tools.

~~~powershell
Art\ArmatureProbe.cmd
python -B Art\ArmatureDesign.py
python -B Art\ArmatureForge.py --tide
python -B Art\ArmatureFit.py --tide
python -B Art\ArmatureFit.py --portraits
python -B Art\ArmatureVoices.py --tide
blender --background --threads 1 Art\ArmatureTide.blend --python-exit-code 1 --python Art\ArmatureStudio.py -- --check --tide
python -B Art\EdgeArts.py --check
python -B Art\CheckEdgeArts.py
node Art\EdgeArtsTrainerTest.js
~~~

The non-shipping Unreal replay takes `-FluxTest -FluxTrial -NoGamepad -RenderOffscreen -FluxArmature -ArmatureStart=24 -ArmatureTake=6`. It injects the Xbox shoulder input that crosses into the new bank, checks the sixth weapon tab, inspects a rendered model, and exercises both techniques and three control layouts across the new gear. The test controls impact positions. The first ordinary strike also verifies that Rasp’s FANG drill marks the struck actor after a critical gun contact. Actual dodge timing and sight lines remain useful hands-on checks.
