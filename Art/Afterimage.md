
# Echo and Ferris

Open Afterimage.blend in Blender 5.3.1. The scene selector contains Flight Deck, Pursuit and Discharge for each operator, plus Hardware for the two pins, time dial, magnet and saw. Each animating rigid mesh uses its actual socket origin and parent, with named vertex groups for individual castings, lenses, plates and trim. Timeline markers identify key beats. The first frame repeats just beyond the scene end, preserving continuous playback at 50 fps. AfterimageBoard.png shows the four full-resolution Cycles exports reduced to one strip.

## Integration

Echo and Ferris use roster indices 12 and 13. Pins echo and ferris share the standard receiver offsets. See AfterimageRig.cpp for motion and AfterVisual.cpp for combat rendering.

FlightDeck's standard DisplayGun loads deck_echo or deck_ferris. The presentation uses Drive for the head and loads the remaining components on selection change. The static waist stand is confined to display mode. Disabled motion holds pose zero. Switching to another crew member or exiting display hides the parts. Trial FlightDeckTest schedules from Crew::Count and includes component registration, visibility, attachment, finite transforms and restored deployment checks. The expected offscreen views when using -FluxDeck -RenderOffscreen -FluxShots include DeckECHO, DeckFERRIS and DeckDetail (the last operator turned), plus DeckDeployed.

## Playback

Centimeters, X forward, Y right, Z up. Use Afterimage::Mesh(Pilot,Joint) without suffix. Allocate FTransform Out[Afterimage::JointCount] and call Afterimage::Pose(Pilot,Move,Seconds,Out) per figure. Each returned transform is already composed relative to the figure base. Attach each mesh to the same root or multiply Out[J] * Root exactly once. Avoid reapplying the parent chain. World figures start at ground level, scale 1, with 18 joints. Deck is a bust centered at collar height, using joints 0 through 10 and the stand.

| Joint index | Pivot | Parent |
|---|---|---|
| 0 | Body at collar | Figure root |
| 1 | Helmet | Body |
| 2, 5 | Left, right shoulder | Body |
| 3, 6 | Elbow | 2, 5 |
| 4, 7 | Wrist | 3, 6 |
| 8, 9 | Split cloak or induction banks | Body |
| 10 | Clock or levitating magnet | 4 |
| 11 | Belt | Body |
| 12, 15 | Left, right hip | Belt |
| 13, 16 | Knee | 12, 15 |
| 14, 17 | Boot | 13, 16 |

Deck runs 4.8 s with a read and pulse at 1.58 and 1.92 s. Run loops at .68 s, elbow and knee opposed, with the dial secured outboard during the stride. Cast takes 1.2 s, loads at .36 s, releases at .48 s and settles at 1.08 s. For one shot, stop playing at 1.2 s. All transforms use local translation hundredths and signed normalized quaternion keys with shortest-arc interpolation. Blender keys are sampled from the same quantized data. Full figures should use shared tint sections per joint for ghosts, with no geometry rebuild on tick. Standard separated section costs before any tint merging are below.

| Figure | Menu triangles / color sections | Full figure triangles / color sections |
|---|---:|---:|
| Echo | 10,708 / 81 | 12,604 / 127 |
| Ferris | 12,642 / 91 | 14,626 / 137 |

For skill emission, use the independent echo_dial (YZ face normal +X, radius 9.81 cm), ferris_orb (radius 9 cm) and ferris_saw (XY, radius 14 cm, spin +Z). They use #FF355C for a replaceable signal. Device 10 already includes the unmasked prop. Use its center as the launch origin, never overlay a duplicate orb. The blade ring is independent. The studio Discharge scene spins it three times per cast around the magnet. Echo lamp #35F2E1, Ferris #79F7E0.

## Reproduction and verification

Run scripts from the corresponding Art directory. Use Python with NumPy, SciPy and Pillow for QA. The review raster also uses HighlineReview in the project Art folder. The contact and rig scripts use Blender's BVH utilities. Staging checks search the containing project for existing plate meshes and staged receivers.

~~~text
python -B Afterimage.py
python -B AfterimageMotion.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P AfterimageContact.py -- --strict
blender -b --factory-startup -t 1 --python-exit-code 1 -P AfterimageRig.py -- --full --strict
blender -b --factory-startup -t 1 --python-exit-code 1 -P AfterimagePins.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P AfterimageStudio.py -- --render
python -B AfterimageQA.py --pins --icons
python -B AfterimageBoard.py
python -B AfterimageStudy.py
~~~

All meshes passed manifold edge parity, volume, nondegenerate triangle, duplicate and connected casting checks. Across 288 posed assemblies the sockets remained connected and the carried prop remained separate. No tested head, forearm or hand contacts with optional plates. Across 960 sampled world poses the maximum sole compression from interpolation was 1.12 mm. Sprint has intentional airborne phases. Both display cameras were checked at 41,472 total samples across 4:3, 16:9 and 21:9, 36 headings and both tilt or zoom limits. Flight Deck occupied x 692–1160 and y 97–520, fitting x 616–1127 and y 82–563 in 1280×720 units. Blender saved and reopened successfully with maximum socket position error under 0.000047 cm. The simple vertex probe misses edge-only contact on Diadem. Exact triangle overlap passed for all 192 combinations of 48 frames and pins from Echo, Ferris, Lyra and Beryl. These tests cover sampled geometry and projections. Final Unreal lighting, controller flow, runtime costs and occlusion depend on integration.

