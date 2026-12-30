# Fluxfall 1.2.1 receiver fittings

## Working charms

The pin sits on the left of the receiver below the sight. It stays with the receiver when the magazine is out. The preview has its own moving assembly, so rotating the display gun leaves the equipped pendant untouched. Every charm shares the same attachment pin and adds a body plus two driven parts.

| Charm | Detail |
|---|---|
| Nightwick | A floating wick rises within a spinning light cage. |
| Fresnel | Two facets rotate in opposite directions. |
| Iron Talon | Two jaws open under charge and recoil. |
| Snake Eyes | The two dice turn at different rates. |
| Redline | A moving needle follows recoil and charge. |
| Storm Jar | Two storm bands rotate around the core. |
| True North | A compass needle follows the weapon heading. |
| Last Bell | A small bell and clapper swing in counterpoint. |

The hinge travels up to 16° at the hip and 6° while fully aimed. It reacts to turning, gravity and firing. The lamp brightens with the equipped ability and dims when aiming. Reduced motion suppresses the free swing. The carousel uses eight 300 by 160 cells in the transparent Trinkets atlas.

## Receivers and fitted parts

All positions use centimeters. Positive X points along the bore, positive Y to the operator’s right and positive Z upward. The 61 receivers have six physical module stations with eight options each. Thirteen factory vertical handles accept a fitted split clamp when Vertical is chosen. The hand keeps its original grip. Eight angled magazines carry the heel attachment along their own floorplate plane through reloads. The same sockets serve first-person and inspection models. The 17 additional machined receivers preserve the original cut positions. See [optics](Oculus.md) for zoom controls and the movable power scales.

## Rebuild and review

Run tools from the project root. Execute only the export steps for geometry you intend to update. Changing a generated .inl file requires a fresh Unreal build. Include the Unreal content, editable .blend files, art scripts and generated tables in the source package.

```
python -B Art/WorkshopForge.py --export --check
python -B Art/WorkshopSeat.py --export
python -B Art/Trinkets.py --export
python -B Art/TrinketSeat.py --export
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/WorkshopStudio.py -- --render
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/Trinkets.py -- --render
```

Read-only checks cover watertight parts, attachment contact, optical clearance, image boundaries and archive inputs. The Blender tests check 5,694 physical module contacts at rest and recoil limits and read the pendant keyframes. They sample 18 poses per pendant on each receiver against the surrounding assembly, laser modules, both Weather Tally shapes, Prism hardware and Caravan hardware. The optional hand pass adds seven hand styles in the firing pose. Sampling can miss transient contact between poses.

```
python -B Art/WorkshopInputs.py --source
python -B Art/WorkshopForge.py --check
python -B Art/WorkshopSeat.py
python -B Art/WorkshopFitCheck.py
python -B Art/Trinkets.py
python -B Art/TrinketSeat.py
python -B Art/ChasingCheck.py
python -B Art/LensQA.py
python -B Art/OculusQA.py
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/TrinketFit.py -- --hands
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/WorkshopContact.py
```

Use the isolated offscreen trial harness with `-FluxTrial -NoGamepad -RenderOffscreen`, a disposable user directory and one trial switch at a time. The `-FluxCharmRigCheck` pass checks 61 receivers, an independent display assembly, reduced motion, charge illumination, simulated fire, aim and reload, and return to an empty charm slot. The `-FluxGlass` pass checks both zoom stops, physical indicators and sight changes. The `-FluxShots` switch requests inspection frames when using a graphics backend. NullRHI verifies game logic and component setup only.

For a completed source archive, run `python -B Art/WorkshopInputs.py --archive Fluxfall-1.2.1-Source.zip` to compare the source inputs byte for byte.
