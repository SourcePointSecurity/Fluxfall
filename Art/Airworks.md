# Airworks

These extractors fit solid wall returns on public streets and inside campaign rooms. Each one has a stationary casting, a separate axle and a fully modelled safety screen. Larger pockets also take a junction box, battened trunk and three transfer lines. They are visual furnishings. Nothing can be bought, repaired, attacked or opened on them.

## Three trades

* **Smelter** has red enamel, seven annealed steel blades, a broad cream manometer, a brazed return line and four hot ceramic slits.
* **Dynamo** has petrol green paint, five silver scoops, a pair of insulating stacks, bridged copper and a stepped load meter.
* **Brine** uses nine narrow blades, blue lacquer, a cryogenic sight column and twin finned condensers.

The pressure hands and the steel guards stay fixed. A narrow broken strip at each blade tip shows the direction of the impeller. The scripted scene includes the real rotation rates, 49, −35 and 24 degrees per second in family order. Reduced motion parks the rotors at their current angles. Two steady wall washes fade down before moving to another casting.

## Editing

Open `Art/Airworks.blend` in Blender 5.3.1. The scene contains named collections, separate editable solids, non-destructive bevels, keyed impellers and a CPU photography setup. Frame 41 is a useful study frame. All geometry and procedural materials are original. There are no linked libraries or external textures.

The source of the game geometry is `Art/Airworks.py`. It builds the same solids in centimetres and emits the visible-wall version in Fluxfall triangle order, with positions rounded to three decimals. Only axis-aligned rear polygons that face the wall are removed. The full closed solids are kept in the Blender project. Changes made directly in the Blender study must be reflected in the Python generator to change the runtime meshes. Save a separate copy before rebuilding the master.

The coordinate convention puts the backing plate on local X zero. Positive X projects into the room. Local Y spans the surface and Z is up. The impeller pivot is (5.37, −66, 0) in the casting. The extension is already positioned in casting coordinates. The deployed assembly uses positive scale only. The allowed depth is 15.51 cm, the maximum half-height is 85 cm and the regular half-width is 156 cm. Extended units reserve 286 cm on either side of the combined centre, 130 cm toward the extension from the casting origin. The deployed depth never scales above 1. The swept blade radius is under 57.01 cm in the casting.

`Airworks.cpp` reads the nine files in `Content/Models/airworks_*.tri` through the shared FluxShapeData parser. RGB uses the established sRGB convention for this source format. Red 255 marks lit glass. Lamp exceptions are translated from the blue and green reserved slots, then packed as linear component colours for M_Galleria. The material's tile size is 150 cm in scaled mesh space. The low portions of the frame receive a patina gradient. The motor uses a small amount of uniform fill to separate the vanes from the dark cavity. Update both the per-part guard in FMould and the budget in AirworksLayout.h if mesh counts change. Increase the budget only after checking the placement and performance study.

## Rebuilding

Run from the project root. The example assumes `blender` points to Blender 5.3 and `python` points to Python 3.10 or newer. The probe uses the x64 MSVC Build Tools 2022. Its command file reads the installed project code for the survey and writes scratch files under `QA`. It is independent of UnrealBuildTool.

```text
python -B Art/Airworks.py
python -B Art/AirworksSeams.py --strict
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/AirworksInspect.py -- --strict
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/AirworksStudio.py -- --save --render
blender -b -t 1 Art/Airworks.blend --python-exit-code 1 -P Art/AirworksStudio.py -- --check
Art\AirworksProbe.cmd --strict
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/AirworksCourt.py -- --check
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/AirworksCourt.py -- --render
```

The checks compare exported vertices with source, reject disconnected details and sweep each rotor against its chamber and guard. The seams pass tests same-facing coplanar surface overlap between different pieces. The Blender reopen check evaluates every frame for all three drives. The native probe reads the actual game files through the extracted decimal parser, tests incomplete or oversized face counts, checks socket clearance and verifies distance and motion bounds.

`AirworksSurvey.py` extracts wall calls from C++ source. If a room generator changes its signature or layout, update the extraction, the socket clearance study and the runtime lookup together. Some deeper furnishings are omitted from the native study. The live builder separately checks all eligible generated boxes in the district, including props. A new obstruction can remove a fitting. Never expand an opening or relocate existing art to force a fit.

The Copper comparison uses the historical Furnace Mile camera, the generated stock CSV and the exported triangle files. Its lighting, surrounding door and material responses are illustrative. `--draft` requests a quick 960 × 540 plate. The full-size plates are 1440 × 810. This study does not simulate Unreal materials, navigation, controller input, culling or character exposure. For that check, use the nonshipping game trial described below.

## Integration checks

Use `-FluxTrial -FluxAirworks -RenderOffscreen -FluxShots` in a disposable development run. Repeat with `-ClassicAirworks` on the same executable. The prefix switches from Airworks to ClassicAirworks. Compare the paired layout, seed and eye entries before interpreting the images. The nine views are Shop, Street, ColdHall, ColdStill, Rail, Sky, Power, Copper and Firebox. ColdStill repeats the ColdHall setup with the motor parked. The complete lens sequence must finish on the nine-frame pass line.

`Flux.Art.Airworks` checks a bad fit and the motion override. `Flux.Art.AirworksCoverage` surveys the current 162-card deck through the real layout generator and checks distribution, accepted budgets and layout RNG stability. No tests are required in shipping. The old-building flag also omits these fittings.
