# Aether Expedition lieutenants

These three original machines wear the marks of their existing Vanguard guild. Their faces, color accents and moving equipment distinguish the family at range. The centered face is the weak point. Hit it while they prepare an attack or use an interrupting stun or disruption to cancel the move. The light dies, the arms collapse and the lieutenant is stunned for at least 1.08 seconds.

| Rank | Guild and underlying host | Windup | Attack in clear space | Health multiplier |
| --- | --- | --- | --- | --- |
| 1 Vesper | Loom, type 1 | 1.43 s | Alternating ivory forks wind up and extend a gate up to 932 cm long. It lasts up to 3.12 seconds. Watch for the ends. | 1.29 |
| 2 Piledriver | Kilnback, type 2 | 1.56 s | The red shoulder blocks rise, the two hydraulic rams strike and a front up to 508 cm across advances at 765 cm/s. Move sideways early. | 1.32 |
| 3 Harrier | Zenith, type 8 | 1.46 s | The violet canards spread, then the talons swing ahead for a 0.79-second run over up to 18 m. Leave the locked lane. | 1.26 |

The existing guild scheduler still chooses at most one appointment. At sector 13 or later, Expedition journey 1 upgrades only eligible Loom, Kilnback and Zenith appointments. The first opportunity depends on seed and room suitability. The standard Haven remains. No change to ordinary campaigns, Swarm, warden scheduling, kill credit, save fields, random rolls or encounter count. Existing safe-lane tests shrink or reject obstructed casts. The standard bolt fallback and damage amounts remain. `-ClassicLieutenants` restores the ordinary patrols. `-ClassicPatrol` still disables ordinary scheduled appearances.

## In the project

The 72 Content/Models/aegisguard_*.tri files are the three actors at two distances. The Route Atlas uses the three 512px transparent portraits Content/Portraits/Aether1.png through Aether3.png. The animation solver is AetherKinetics.h and the pose test is in AetherGuardTrial.cpp.

The external cue hook is `void AetherSignal(AField&,FHostile&,int32 Event)`. It runs once per tell, release or successful counter with event 1, 3 or 6 respectively. Read B.Patrol.Rank, B.Patrol.Bolts and the locked endpoints B.Patrol.Left and Right. For local effects use VanguardVisual::Tip(B,0/1), VanguardVisual::Muzzle(B) or B.At(164). The release hook executes before area lifetime setup. Counters use B.At(164). Static accent swatch RGB 255 240 255 and dynamic RGB 255 53 92 drive the shared Galleria and Signal materials. Malformed or unavailable commission meshes retry the standard guild rig and stats.

## Runtime budget

The actor reuses the 21-component rig. A shared material controls the face and a separate one controls the tools. Surface detail uses existing tiled tangent UVs. Both tiers are resident on the same components. The transition hides the extra hinges and combines the optical and body surfaces, preserving independently articulated paws and tools. No per-frame section rebuild. Shadows on the three main pieces turn off at distance. The existing 17–20.5 m hysteresis applies.

| Family | Near triangles | Far triangles | Sections near / far |
| --- | ---: | ---: | ---: |
| Vesper | 13,138 | 1,276 | 25 / 20 |
| Piledriver | 16,632 | 1,600 | 25 / 20 |
| Harrier | 13,488 | 1,368 | 25 / 20 |

Models total 2,596,350 bytes on disk. Body coordinates are centimeters, nose +X, right +Y, up +Z. Body-space keyframes stay within 201 cm high and 80 cm each side. Harrier gets its separate lift from the host. Armor and weapon projections are cosmetic. The existing hit samples and capsule are authoritative.

## Edit and verify

Use a scratch project copy containing Art and matching Source/Flux. The Python files are original procedural source. GiltCourt.blend is the editable three-scene master with named vertex groups, 210 frames at 30 fps and switchable near/far collections. It is generated from those scripts. Authoritative game exports come from GiltGuard.py. Direct Blender edits need to be carried back into the scripted model to survive regeneration.

1. Run `python -B Art/GiltGuard.py` to regenerate the game rows and C++ manifest.
2. Run `Art\GiltProbe.cmd` on Windows with MSVC 2022 Build Tools to regenerate the trace from the native motion solver. GiltTrace.z is included for portable use. Local probe objects, executables and the uncompressed trace may be omitted from distribution.
3. Run `python -B Art/GiltRead.py` using NumPy to check authoring parity, both tiers, face precision, sections, area and motion envelopes. `python -B Art/GiltStudy.py` uses the project's HighlineReview.py rasterizer to reproduce the five-column study. It shows walk, warning, strike, interruption and distant warning.
4. Run `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/GiltVisibility.py` for camera occlusion checks. Then use `blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/GiltStudio.py -- --reopen --render --large` with Blender 5.3.1. This rebuilds the master, reopens it, checks native matrix parity, and renders the portraits and three optional close studies on CPU.

The standalone probe checked 122,880 appointment slots, 96,000 animation inputs and 26,499 grounded stance positions. Straight constant-speed planting error was at most 0.000008 cm at 73 bearings per family. Eased starts, sudden direction changes, slopes and extreme acceleration can produce some slide. Reopening checked 23,310 joint poses across both tiers. The Blender camera study cast 66,150 rays into the 12 cm central face region at sampled distances from 3.3 to 30 m and yaw offsets up to 32 degrees. All center rays reached the optical component. At least 30.6 percent of each sample reached dynamic emission geometry. The check excludes walls, external effects and live renderer differences.

Run a nonshipping disposable session with `-FluxTrial -FluxAetherGuard -RenderOffscreen -FluxShots` after integration. Repeat with `-ClassicLieutenants` for a baseline. Look for `AetherGuard complete PASS` and 21 views per run, named Aether[Old]1 through 3 plus Guild, Watch, Walk, Tell, Cast, Broken or Far. The test uses the existing forced host path, checks pre-13 exclusion, tier hysteresis, tool and face visibility, counter resolution and valid release or fizzle. The staged views isolate pose keys. The automated matrix test is Flux.Aether.GuardMatrices.
