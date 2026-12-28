# Hanging Estuary · the three ward machines

The original wardens are assembled from 45 triangle files. Their swinging shutters, gimballed pressure buds and joint motion sample the same C++ transforms in Blender and in the game. All distances here are centimeters. Local +X faces the player, +Y is starboard, Z0 is the event floor. The avatar can dash through the assembly as in Summit.

## Integration

Apply TideGarden.patch to normalized LF source under Source/Flux. It passed a clean application rehearsal over both Rivet/Runtime and Estuary/Outpost/Runtime. Install all Content/Models/terrace_*.tri files. No existing mesh is overwritten. Stage.py reproduces the patch in the private staging tree.

For the artist source include Art/TideWardens.blend, Tide*.py, Tide*.cpp, TideProbe.cmd, TideSamples.z, TideWarnings.txt and this document. The image studies are optional. Exclude *.exe, *.obj, the uncompressed trace, intermediate studies and scratch files. The Blender scene opens with three named collections and camera markers. Materials, mesh vertex groups and signal lamp tracks remain editable. Artwork revisions belong in TideForge.py and motion revisions in TideMotion.h. Rebuild both game meshes and animation from source to preserve parity. A direct mesh edit in Blender does not update the game.

The event owner must provide F.Estuary.Active() before AddBot(33+I), and F.Estuary.Hard() for the boosted variant. Supply B.Pos from Ward[I].Elite prior to Nav.OnFloor, with HasBoss false. Preserve the regular district health multiplier of .48. Start then applies x1.25 only for boosted. The actors keep their spawn positions and pivot to follow during free movement, smoothly turning into a locked heading after the first quarter of the charge. Each uses B.Scale=1. The original three wardens in other modes and the bell keeper use the unchanged fallback path.

B.CrownFight->Estuary identifies the event. B.CrownFight->Grown means the new artwork bound. A missing piece falls back to the corresponding original Summit shell but keeps the Estuary encounter clock. The moving core is B.CrownRig->Part[1]. B.Core stays null only on this encounter so generic point tests cannot award critical hits on a closed shutter. Aim assistance and the actual hit spheres follow SummitVisual::Target, Body and Muzzle using the existing Wildhunt samples. Slots 1 and 2 are independently interruptible, slot 0 opens on a successful full cut or after the special attack. No new inventory, loot, campaign RNG, control, audio registration, navigation or save code is required here.

## What the player sees

* **Tiller, Rainharp Beds.** Six tripod braces carry an intake, two pressure claws and a spinning waterwheel. Jump the low advancing crests, or leave the indicated strip. Double Wake sends a second surge 0.68 s after the first. Each broken claw cancels its entire side of both surges.
* **Nectarion, Honeyglass Exchange.** A rooted pitcher opens its hood, shakes its stamens and articulates two pollen hoses while two articulated pollinators circle it. Leave filled circles before the seed arcs land. Hollow Bloom has a cyan safe center and two independently interruptible half-rings.
* **Thundersilk, Stormcrown.** A pulsing bell suspends the lantern, tuning sails and six three-link curling tendrils. Oblique discharges alternate, then form a cross. The parallel Storm Rake leaves a 202 cm safe path. Electricity reaches above jump height.

Shoot the gold buds to interrupt. A successful interruption exposes the center and grants the existing +46% damage window. A single trigger report can cut only one bud even with multiple pellets. Damage can still be dealt to the closed machine. Reaching a phase threshold cancels the committed motion. A cast can deal damage once, including split or repeated pulses. Existing wall checks, evade and invulnerability windows remain in effect. The warning and damage queries read the same TidePhrases.h spatial function. Warning strips come from the existing PaintHunt pool and reuse its flash setting. No new VFX actor per attack.

Sound calls use base 590 for Tiller, 596 for Nectarion and 602 for Thundersilk. Within each bank, offsets 0 through 5 are awakening or regrowth, ordinary wind-up, release, major wind-up, break, and death. Audio content and range registration are owned by the event integration.

The wardens begin attacks when the player is in sight within 65 m and on the same effective floor. Tiller waits for feet below +76 cm. The others can target platforms up to +272 cm. The limit keeps attacks off adjacent levels spaced 512 cm apart. A distant or elevated shooter may consequently hit a rooted warden from a favorable angle without receiving a new attack. There is no invulnerable, mandatory-shot or healing gate. Very close dashes can cross the artwork. The wake starts directly at Tiller's intake to close the old central gap.

## Mesh and rendering checks

| Actor | Unique models | Posed parts | Triangles | Batched sections | Fallback sections | Height envelope | Swept radius |
|---|---:|---:|---:|---:|---:|---|---:|
| Tiller | 14 | 32 | 25,174 | 38 | 172 | 0–433 | 304 |
| Nectarion | 17 | 30 | 27,006 | 36 | 143 | 0–457 | 275 |
| Thundersilk | 14 | 32 | 26,666 | 38 | 168 | 22–535 | 295 |

The three kits total about 4.08 MB on disk. Each uses eight opaque colors plus #FFF0FF static and #FF355C moving masks. Only six dynamic lamp surfaces per actor update their values, when the quantized state changes. RailArt uses its existing vertex color, UV and weathering path. Keep M_Galleria available because the individual color fallback has materially more sections. The nominal envelope fits the r700 yard and 580 cm clear sky measured from the floor. The widest shells extend beyond the main target volume. The existing sphere tests prioritize the player-facing buds and body.

A single-worker MSVC optimized microprobe measured medians of 0.725, 0.535 and 0.934 microseconds for a pose including lamp calculations, and 0.067, 0.386 and 0.072 microseconds to generate the major warning coordinates. Peak strips were 76 of the available 96. These numbers exclude engine transforms, material updates, traces, GPU submission and actual frame pacing.

## Reproduction

Run from the project root. Use a single worker. The game headers SummitAct.h and SummitDuel.h and an installed Python with NumPy are needed. Pillow is used by the galleries. These commands write to the Art and Content/Models folders adjacent to this source.

1. `Art\TideProbe.cmd` builds four portable C++17 checks using Visual Studio Build Tools. It emits TideSamples.z and TideWarnings.txt. The Linux equivalent can use any conforming C++17 compiler with Source/Flux on the include path, zlib compression of TideProbe's stdout, and TideAdapters stdout as the warning table.
2. `python -B Art/TideForge.py --generate-header` writes the native files and TideParts.h. Omit --generate-header to leave C++ alone. Follow with `python -B Art/TideCheck.py` and `python -B Art/TidePlanes.py` for byte format, colors, winding, budgets, poses, swept data, feet and coplanar finishes.
3. Run `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/TideContact.py -- --strict` and repeat for TideSight.py. Only the two hovering pollinators are isolated from the main bodies. Contact checks measure joined assemblies at three poses, without claiming every intersecting decoration is collision-free.
4. `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/TideStudio.py` writes the project from the 1,080 frame samples. Reopen with `blender -b Art/TideWardens.blend -t 1 --python-exit-code 1 -P Art/TideReopen.py`. The reopen checks passed 2,068 joint and lamp samples with peak channel error below .000039.
5. `blender -b Art/TideWardens.blend -t 1 --python-exit-code 1 -P Art/TideCinema.py -- 0.290 1.290 2.290 0.332 1.332 2.332` renders 1120-square transparent CPU stills. `python -B Art/TideGallery.py` lays out these frames in TideLineup.jpg. Run the gallery with --warnings to plot the exported strip endpoints. `python -B Art/TideRead.py --distance` produces independent 94-degree horizontal FOV projection studies cropped from the 1920-pixel view at 17.5, 27 and 42 meters.

## Validation scope

Portable checks passed 56,808 pose states, 576,450 nearest-socket hit rays, 14,400 committed patterns, 8,640 fully interrupted branches and 4,320 runs of the two actual adapter includes with stand-in terrain and engine calls. The movement study simulates waiting 300 ms after tracking stops, then steering in one direction at 305 cm/s on level, unobstructed ground. All 1,310,912 sampled steps avoided damage. Wall, floor change, turn, dodge and interrupted-path stubs are independent tests. Blender BVH checks passed 5,580 projected socket views at 4.35 to 64.99 m across ±27 degrees. At least 34 of 81 rays hit the active emissive center, with no sampled centerline leaks through the shut shutters.

The Unreal automation name is Flux.Estuary.Garden. The integrated operator owns the actual encounter trial. Confirm both settings, missing-art fallback, capsule crossing, stun, shield behavior, transient FX and frame cost in-engine. No Unreal executable or game was launched during staging.
