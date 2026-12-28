# The Last Signal • Keeper Instruments

These three Expedition frames reuse the original grip, sights and moving actions. The source distribution includes the Blender files, mesh export scripts and instrument traces. The PNGs in Art are inspection views.

| Item | Active instrument | Triggered action | Fitted triangles | Extra sections |
| --- | --- | --- | ---: | ---: |
| 415 | Breaksong | Both ranks rise on the pressure stroke and settle after the pump | 30,040 | 9 |
| 431 | Northglass | The card indexes 45 degrees, overshoots, then swings during inspection | 26,292 | 8 |
| 447 | Twinflash | The leading mirror alternates, followed by the other mirror and a return shutter | 18,952 | 5 |

## Integration

BeaconBook::Worn is the sole eligibility check with matching item and family. Call RefreshSkin when changing the equipped item's mask. Call VectorView.Preview again if changing that mask while inspecting it. The Canvas cache uses separate entries for stock and transformed weapons. The shared Aurora rig keeps existing handling, iron and optical seats, coat shader profiles, trigger and magazine. Slot 4 drives the new tool and Twinflash also dresses the original forks. Incomplete collector assemblies fall back to the regular moving receiver on bind. The swap rebinds the receiver once when equipped. It does no per-frame mesh construction. Keep the Content/Models keys exact to retain the Aurora primary mask, the surface classifier and the static preview.

The disposable nonshipping test uses `-FluxTrial -FluxBeaconArt -RenderOffscreen -FluxShots`. Repeat with `-ClassicSights` for the iron option. Expect 15 images named BeaconArt415Stock through BeaconArt447Exchange. The trial changes disposable profile flags, verifies bench, hands-on weapon, aim center, instrument travel during real trigger input, reload and stock restoration. Run it through the existing isolated FluxTrial harness. The iron sight views use the BeaconIron prefix.

## Reproduction

Run from the project root with the Aurora art scripts, original exported models, Highline hand helpers and Prism assets in place.

1. Run `python -B Art/KeeperInstruments.py`. The exporter compares stock parts to the original Aurora library and writes 11 dedicated meshes.
2. Run `Art\KeeperProbe.cmd` with VS 2022 Build Tools. This checks 19,305 poses and regenerates the trace of two shots and a reload in each assembly. Only KeeperTrace.txt is used by Blender.
3. Run `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/KeeperClear.py`. The Blender BVH sweep isolates new geometry from stock. It compares 46 sampled poses per receiver against Aurora grip positions, moving bolt, magazine, trigger, pins, irons, four side modules and five optical seats. All passed. The smallest modern clear cone tangent was 0.07786, 0.09283 and 0.09635 respectively versus required 0.04638, 0.08160 and 0.04638. Attachments deliberately engage their original saddles, guides and the central pivot. This check does not simulate every sleeve or every cosmetic combination.
4. Run `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/KeeperStage.py -- --render --detail`. Blender 5.3 saves an editable three-scene project with tagged service islands, 60 fps animation and two cameras per receiver. It reopens it and checks 363 poses against the native trace at two points, maximum measured discrepancy below 0.000008 cm. Rendered plates use the authoring materials. Gameplay uses SurfaceFinish and its existing fallbacks.
5. Run `python -B Art/KeeperRead.py` with Pillow to check palette masks, exact face data, assembled preview ordering, triangle counts and 640 × 400 RGBA portrait margins.
