# Cistern • The counterweight and the clepsydra

## Visual rules

The underground works use paired teal castings over ink-blue pressure cases, reinforced gunmetal and copper mains. Three chained sounding floats turn overhead. Six flying struts transfer the load around the luminous gauges. The baths use warm limestone, aquamarine lining and a ceramic feed bowl. Above the water channels a twelve-division dial and two weighing cups move together. At long distances both keep their bright moving extremities, gold bands, foundation profile and face markers. At eye height a brass and enamel handwheel repeats on both sites with a distinct spoke count and a rotating crank.

The decorative ironwork framing working machinery draws from [Historic England’s Crossness archive](https://historicengland.org.uk/images-books/photos/volume/BF112639). Copper timing cups and dial divisions draw on the Science Museum Group’s [sinking-bowl clock](https://collection.sciencemuseumgroup.org.uk/objects/co8558057/sinking-bowl-water-clock) and [Egyptian water clock](https://collection.sciencemuseumgroup.org.uk/objects/co454/egyptian-water-clock). The stepped pool motif draws from [UNESCO’s Bagh-e Babur description](https://whc.unesco.org/en/tentativelists/5469/). Original geometric models, no imported scans, external imagery or texture files.

Cistern.blend is the editable master. The first scene has loose assemblies with named vertex groups, origin sockets and far collections hidden. The two additional scenes are linked lighting studies. Their floor, ceiling, scenery blocks and light placements stand in for the game architecture. These do not enter the 32 exported meshes. CisternBoard.png is a CPU Cycles concept sheet. CisternHero.png, CisternCamera.png, CisternWorks.png and CisternSigns.png show the palette and software projections. Neither type is an Unreal screenshot.

## Integration

Apply Mills.patch to the frozen Cistern Base. It adds Source/Flux/CisternBatch.inl and the two small RailArt changes. Copy the 32 cis_*.tri files to Content/Models. Load on the game thread. Prefix cis_reservoir_ or cis_clock_ with no extension. RailArt::Load retains its signature and returns a dynamic signal MID only for the console. Inspect GetNumSections() to detect missing static geometry. RailArt::Batch accepts only rail, endpost and rib. Pass positive component-local FTransforms in a TArray, between one and 128 copies, at most 32,768 transformed triangles per call. Instances bake into a single static component so keep groups local for culling. Batch returns false before committing changes on validation or material failure. No ticking, material creation per frame, collision or navigation. Existing district boxes own blocking, traversal, sky, liquid FX, dust and gameplay. Keep their r245 solid support invisible behind the actual columns. A visible cylinder there hides much of the ornament.

The shared parser validates positions, colors, finite triangle size, 1 MiB and 9,300 triangles per part. Retained CPU data contains no scene references. M_Cistern at /Game/Finish/M_Cistern, then M_Galleria, then engine BasicShapeMaterial per color. Use -BasicRailArt to force the last mode. 150 cm tiling and face-relative tangents, linear RGB in vertex color, baked local wear only on paint. Static lamps #FFF0FF become Light with alpha 232/255. The console’s #FF355C alone gets M_Signal or a default MID with the Color parameter. Suggested static lamp sRGB #77F7E4 and #FFE58A. With either painted material each piece or merged batch is one section except a two-section console. The basic path takes 6–9 sections by swatch. The only new runtime hook is the cis_ dispatch. All other content continues through the previous loader.

## Sockets and silhouettes

Centimeters, +X front, +Y right, +Z up. Z0 base center for freestanding pieces and wall-bottom center for reliefs. Mirror by rotation and positive scales.

| Suffix | Reservoir triangles | Clock triangles | Seat |
|---|---:|---:|---|
| base | 7,896 | 9,016 | fixed Z0..468, R340 envelope |
| rotor | 5,792 | 4,916 | Z470, yaw, R340 |
| base_lo | 954 | 792 | matched fixed housing |
| rotor_lo | 698 | 908 | same pivot and angular phase |
| console | 1,388 | 1,388 | X/Y ±50, height 135 |
| valve | 560 | 512 | (22,0,106) from console, roll X, r28 |
| rail | 204 | 204 | X±8, Y±128, H88 |
| endpost | 196 | 204 | X/Y±18, H127 |
| rib | 928 | 928 | X±44, Y±512, H448 |
| facade | 2,696 | 2,192 | +95 X, ±320 Y, H540 |
| portal | 2,012 | 2,064 | +85 X, ±340 Y, H410 |
| story0..4 | 1,316–1,824 | 980–1,408 | +86 X, ±255 Y, H300 |

Rotate left and right about Z on the clock. Authoring loop sweeps ±45°, and the swept volume permits a full revolution. Reservoir turns continuously. The near and far models share the pivots. Blender frame 1..289 samples a 12 s loop at 24 fps, rendering 1..288. Valve crank uses a cubic smoothstep and one revolution with held endpoints. The spindle intentionally penetrates its bearing. Every other valve surface clears its housing. The near rotating head sits 2 cm above the fixed race, minimum 1.5 cm across tiers.

Clock spout sheets from (264,0,304) to (243,0,132) at 60° intervals. Reservoir drains (296,0,88) at 30° + j × 60°. Reservoir counterweight lamps around radius 267 at 120° phases and local heights 133,191,117. Beacon local (0,0,382). Clock dial (82,0,240), twin bearings (54,±256,202) in rotor space.

Doorway art keeps ±245 clear below 315 cm, scale (1,1.033,1.020) on ±254 by 324 structural apertures. Rib feet stay outside ±450 through 290, and ±245 center clears to 350. Rails are intentionally open between diagonals, with 42–44% projected gaps before the separate solid handrail bars. Lower eye height 166 cm. Deck at 512 and upper eye at 678.

The five reliefs per district are indexed locally from zero. One of five illuminated marks at the top repeats the route sequence. Reservoir uses sounding floats, chain winch, emergency medicine, a ferry with crossed oars, and flood gates. Clock uses a winged gnomon, stepped spillways, hydria shop, plumb-line stairs and a fountain shell.

## Verification and rebuild

Run from the directory containing Art and Content. Python 3.10 or later, Pillow, and Blender 5.3.1 used. Software projection uses the project’s Art/HighlineReview.py in the same project tree.

```powershell
python -B Art/Cistern.py
python -B Art/CisternQA.py
python -B Art/CisternStudy.py
python -B Art/CisternSight.py
$blender = 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe'
& $blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/CisternCheck.py -- --strict
& $blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/CisternMotion.py
& $blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/CisternStudio.py
& $blender -b Art/Cistern.blend -t 1 --python-exit-code 1 -P Art/CisternRead.py
& $blender -b Art/Cistern.blend -t 2 --python-exit-code 1 -P Art/CisternCinema.py -- hero0 hero1 Walk0 Walk1 Gallery0 Gallery1 Station0 Station1
python -B Art/CisternBoard.py
```

The following independent C++ probe is a staged development tool. Run in Saved/Cistern/Mills with sibling Base present. It builds an ordinary local executable in Art, never launches Unreal and does not read player state.

```powershell
python -B Art/MillsPatch.py
cmd /c Art\MillsProbe.cmd
```

- All 32 ASCII files passed readback. 3,908,877 bytes and 60,416 triangles total across both regions including both LODs and every variation. Per district, one near landmark uses 13,688 or 13,932 triangles and its far tier 1,652 or 1,700.
- No detached islands or conflicting coplanar colors within an asset. Door and rib apertures clipped against every exported triangle. Tested 8,208 radial support rays and all 720 valve positions at one-degree increments. Only the intended journals touched, sampled non-journal clearance 4 cm.
- Reopening Cistern.blend verified 32 named meshes, all face positions, winding, color, UV loops, 1,734 keyed motion samples and two linked studies. CPU renders passed size, border and contrast checks.
- Software silhouette intersection over union at 30 m was 94.1–94.9% over four angle pairs. Across 24 views at 60 m the minimum was 90.5%. Projection assumes a 94° horizontal field on a 1280-pixel canvas. This measures projected shape before lighting and atmosphere.
- MSVC /W4 /WX standalone probe compiles the staged loader implementation with a minimal test facade in place of Unreal types. Tested each of the two quality modes on 134 submissions, 294,944 faces, 632,338 UV and tangent checks per run. Verified missing or malformed inputs, invalid transforms, forced material fallback, dynamic signal lookup and no partial replacement on failure. A real Unreal build, material render and player traversal are separate integration tests.

