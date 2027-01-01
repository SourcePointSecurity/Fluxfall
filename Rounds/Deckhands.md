# Echo through Kest on the flight deck

[Operator planner](../Previews/Crew.html) · [Signal Crew checks](Operators60.md)

The hangar displays a complete figure on every tile. The ten pilots on tiles 13 through 22 use the original 18-joint Blender animations, with new thigh guards, greaves, footwear and platforms for close inspection. Their identity, powers, leveling, portraits, combat outfits and recordings still refer to the same pilots.

## Inspect a pilot

Use **D-pad left or right**, the **bumpers** or the **arrow keys** to choose a pilot. Leave the view at its starting distance to see a gesture, a power demonstration and three strides. A full cycle takes 13 seconds. Turn the right stick sideways or use **A / D** to inspect the sides. Move the stick up or down or use **W / S** to zoom. At close range the pilot holds the inspection pose instead of entering another demonstration.

The camera motion option also controls these animations. Turn it off for a still pose. **LT / J** opens the recorded power demonstration. **A on the controller / Space or Enter** accepts the pilot. Browsing and turning the figure should leave the profile untouched.

| Tiles | Focus for inspection |
| --- | --- |
| 13–14 · Echo and Ferris | Echo's timing wheel sits between two swept guards. Look for the two terminals on Ferris's magnetic yoke. |
| 15–16 · Kora and Vale | Kora holds her elbows clear of the layered skirt as she runs. Vale's twin tanks carry a diamond-shaped gauge. |
| 17–18 · Juno and Cairn | Juno pushes off the outside wheels onto wider platforms. Cairn's tow links, roller hubs and leg vents sit beside the tracks. |
| 19–20 · Rill and Orris | Rill has three toe guards and swept fins. Orris carries chimes on the greaves and graduated pipes on the thighs. |
| 21–22 · Suri and Kest | Suri's sun disk repeats on the calf guard. Kest wears reflective rescue tabs, oxygen bottles and a heel thruster. |

## Compare the earlier presentation

Start a development copy with `-ClassicDeckhands` to return only these ten hangar tiles to their upper-body view. `-ClassicPortraits` also selects the earlier view as part of its wider fallback. The clothing preview keeps its close fitting view. The separate armor mannequin, combat animations and third-person weapons do not use the extra display pieces.

The pilot's wearable finish uses the shared 4K weave when that material is installed. A legacy material switch or a missing texture can give a simpler finish. Run the material assertions below with standard textures.

## Reproduce the art checks

From the source tree, run these commands in PowerShell with Python, NumPy, SciPy, Visual Studio C++ and Blender available. The first two are read-only. The last command rebuilds the portable test in the project's Saved directory, exports sample transforms there, then checks the existing Blender scene on two CPU threads.

```powershell
python -B Art/Deckhands.py
python -B Art/DeckhandsAudit.py
python -B Art/DeckhandsAudit.py --blender "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"
```

The [mesh recipe](../Art/Deckhands.py) retains the original combat parts and generates 70 additional models, their binding table and the two support hulls for each pilot. Use its `--write` flag only to regenerate those files. Run [the native probe](DeckhandsProbe.cpp) again whenever the keyframes or support hulls change. [The Blender script](../Art/DeckhandsStudio.py) takes `--write` to rebuild the ten animated scenes from the probe output.

The portable probe checks 124,880 poses at several zoom levels and clock offsets. It compares 6,260 visible boot surfaces against the support hulls and tests each planted foot against the platform's actual top faces. It projects the displayed vertices from 27 headings and three window shapes, checking the whole figure at normal distance and the head at full zoom. That covers 507,060 views. The Blender audit checks all 313 samples per pilot for a total of 56,340 joint transforms, plus glove clearance, instrument clearance and leg connectivity. This is sampled collision coverage. Inspect the real-time transitions as well.

## Rendered regression

Run `Flux.Studio.Deckhands` for the [native loader and pose tests](../Source/Flux/DeckhandsTrial.cpp). Expect 190 bound pieces and 227,428 triangles across ten figures, with the original deck, run and cast still available.

Use the standard isolated development test profile with these flags. Add `-ClassicDeckhands` on a second run, writing into a different screenshot directory.

```text
-FluxTrial -FluxDeck -FluxDeckReview -FluxDeckHands -RenderOffscreen -UseFixedTimeStep -FPS=30 -FluxShots
```

The controller replay starts at Vega and browses through Kest. Check the real parts for registration, visibility, attachment, material detail and movement. The full view expects 30 clips, 570 mesh inspections, 31 captures and a still-pose check. The earlier view expects 10 clips, 120 mesh inspections and 11 captures. Both zoom before accepting Kest and check preview cleanup after deployment.

Pass each log and screenshot folder to [the audit](../Art/DeckhandsAudit.py) with `--log`, `--shots`, `--classic-log` and `--classic-shots`. It rejects missing clips, duplicate captures, conflicting completion reports and incorrect lower-body coverage. Add `--gallery` to compare the guide's two images byte for byte with the corresponding full-figure captures.
