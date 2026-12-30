# Skyvault • four civic trades

The file Skyvault.blend holds 56 editable meshes with named vertex groups, palette slots, 150 cm UVs, cameras, 24 fps turn studies and hidden far collections. Enable only one tier per region in Blender. Both tiers share origins and angles. Region spacing on the contact sheet is for viewing. Export vertices stay object local. The build does not consume external artwork.

![The moving landmarks](SkyvaultHero.png)
![Entrances and console studies](SkyvaultGate.png)

## Region language

- Vermilion Fair. The paper skins, span ribs and tails are informed by [the Smithsonian kite collection](https://www.si.edu/object/kites%3Anmnhanthropology_8452645). Three tension spars pivot above a festival pavilion. A striped awning and apricot silk repeat the canopy motif.
- Limestone Baths. A shell with alternating stone vanes, pressure column, falling droplets and turquoise pearl. Rhythm and stepped reveals draw on the [Roman bathing complex](https://www.romanbaths.co.uk/roman-bathing-complex-0) and [site walkthrough](https://www.romanbaths.co.uk/walkthrough). The atrium has incised tile patterns and keyed blocks.
- Cloud Orchard. [Kew's Ficus benghalensis](https://powo.science.kew.org/taxon/urn%3Alsid%3Aipni.org%3Anames%3A852482-1/general-information) inspired a second tier of aerial roots. Six clusters of hanging fruit energize a canopy of folded leaves, warm timber and lime growth.
- Ink Observatory. A planetary shutter assembly uses interrupted gold scales, radial brass pointers and a displaced inner lens. The [Arsenius astrolabe](https://collection.sciencemuseumgroup.org.uk/objects/co56288/planispheric-astrolabe-by-gualterus-walter-arsenius) informed the superposition of rings and engraved divisions.

## Placement

Use RailArt::Load without suffix. The only adapter change is the exact case-sensitive allowlist in SkyAllow.patch against the Skyvault baseline. The world module owns motion, LOD selection, lights and wall seating. Prefixes are sky_fair_, sky_bath_, sky_pear_, sky_ink_. Each has 14 parts. All dimensions below are centimeters. +X faces out of the wall, +Y right, +Z up. Preserve positive scale.

|Part|Envelope|Purpose|
|---|---|---|
|base, base_lo|R350, Z0 to 469|Stationary pedestal|
|rotor, rotor_lo|R350, local Z0 to 470|Parent to pedestal at (0,0,470), yaw only|
|portal|X0 to 85, Y ±340, Z0 to 410|Keep central Y ±245 through Z315 open|
|facade|X0 to 95, Y ±320, Z0 to 540|Opaque building side|
|awning|X0 to 240, Y ±340, Z0 to 180|Mount above passage only|
|console|R55, Z0 to 160|Front ring center (36,0,123), rear lamp and stem pulse together|
|story0 through story5|X0 to 85, Y ±225, Z0 to 295|One per district, lit diamond in lower rail records the district number|

Rotate Fair and Pear through 360 degrees. Oscillate Bath and Ink ±35 degrees toward the audience. Both LODs share a positive gap between base and rotor for every yaw. Add effects sparingly at these **rotor-local** sockets, after applying its yaw and +470 offset.

|Family|Local detail anchors|Static lamp tint, sRGB|
|---|---|---|
|Fair|Three lanterns (191,0,81) at 120 degree intervals, finial (0,0,408)|#FFDE6E|
|Bath|Pearl (98,0,76). For k from 0 through 2 use (97+41k, ±(141+25k),48) for foam drops|#82FDF1|
|Pear|Fruit (221,0,138) at 0,120,240°. Fruit (221,0,107) at 60,180,300°|#DCFF7D|
|Ink|Aperture front (82,0,238)|#9CE1FF|

The normal loader merges physical and static luminous surfaces into a single draw via /Game/Finish/M_Galleria. Vertex wear and mineral runoff are applied by RailArt.cpp. Static #FFF0FF uses the supplied light, linear RGB with vertex alpha controlling glow. Console-only #FF355C uses a separate /Game/Finish/M_Signal instance, parameter Color. Other swatches have R below 255. BasicRailArt fallback uses individual color sections. Cycles bevel, noise, key and fill are studio materials. Game lighting must be checked independently.

## District order

![Local trades by district](SkyvaultStories.png)

|Story|Fair|Bath|Pear|Ink|
|---|---|---|---|---|
|0|Spice Ribbon|Mosaic Spring|Graft Terrace|Orbit Index|
|1|Dumpling Steps|Riven Cistern|Sky Apiary|Indigo Meridian|
|2|Juniper Stage|Marble Stoa|Windfall Press|Glass Eclipse|
|3|Kite Race|Sunken Calder|Lantern Pear|Nebula Atlas|
|4|Lantern Loom|Chalk Cascade|Root Market|Sable Refractor|
|5|Ember Arcade|Pearl Arcade|Nectar Exchange|Zenith Folio|

Each station emblem has a matching transparent 512 square icon Skyvault0.png through Skyvault3.png in Content/Portraits. SkyvaultArchitecture.png groups facades, gates, awnings and consoles.

## Measurement

![Perspective and LOD study](SkyvaultCamera.png)

Rows above show a street view, a gallery view, then detailed and distant versions at 30 m. The raster study uses a 94 degree horizontal camera with explicit center crops. For the first two rows the full view widths are 288 and 407 pixels. At 30 m they are 1280 pixels. Sight line points at Z450. Eye heights are 166 and 526. Additional 60 m sweeps alternate these heights across eight azimuths. IoU is occupied pixel intersection over union for identical camera and animation pairs. These tests measure silhouette only, excluding map occlusion and Unreal post-processing.

|Family|Near / distant triangles|30 m IoU|60 m minimum / mean|
|---|---|---|---|
|Fair|9762 / 1510|.881|.844 / .867|
|Bath|9600 / 1564|.937|.885 / .912|
|Pear|9242 / 1588|.820|.820 / .848|
|Ink|9408 / 1368|.883|.856 / .893|

Other kits span 668 to 1980 triangles per mesh. Total disk payload 97,780 triangles, 6,261,009 bytes including both tiers and all regions. The pilot sheet precedes the luminous far lens, fruit inlays and gold bands. SkyvaultStudy.png shows current tiers.

## Reproduction

Run from a staging or project root with Python 3.11+, Pillow, the project's Art/HighlineReview.py available on the parent path, and Blender 5.3. The generator rewrites its own exports and studio saves over its own master. Preserve any hand edits before regeneration.

~~~text
python -B Art/Skyvault.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/SkyvaultCheck.py -- --strict
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/SkyvaultStudio.py
blender -b Art/Skyvault.blend -t 1 --python-exit-code 1 -P Art/SkyvaultRead.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/SkyvaultMedals.py
python -B Art/SkyvaultQA.py
python -B Art/SkyvaultStudy.py
blender -b Art/Skyvault.blend -t 1 --python-exit-code 1 -P Art/SkyvaultCinema.py -- hero0 hero1 hero2 hero3 gate0 gate1 gate2 gate3
python -B Art/SkyvaultContact.py
~~~

Check validates one connected assembly by primitive BVH intersection per part and tests unlike-color coplanar overlaps. QA re-parses each exported native triangle, validates numeric syntax, loader limits, reserved swatches, winding and bounds, clips portal polygons against the passage and checks portrait alpha. Read reopens the master, exposes far collections in memory and verifies mesh coordinates, winding, color slots, UV polarity, projections, pivots and all 2,312 rotor samples including loop closure. The scripts do not start Unreal. In game, compare all four families on both sides of the LOD boundary, check chart icon tint and console state changes, and approach each portal from street and upper gallery.

