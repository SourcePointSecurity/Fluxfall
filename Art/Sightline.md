# Sightline • first-contact hostiles

[Before and after](Sightline.png) · [20 m read study](SightlineRead.png) · [Motion samples](SightlineMotion.png) · [Blender source](Sightline.blend)

## Design

The base asset audit used charger, ranged and tank meshes with the original five-part Bind/Anim transforms from Field.cpp and Encounter.cpp. Gameplay references included Saved/Screenshots/GripHeal.png, HighlineShock.png, VectorCharge.png and VectorRecurve.png, with Previews/Strike1.png through Strike4.png as arena lighting and screen composition references. The clearest original close-up views showed the orange Vanguard. The other families were compared directly using the game meshes. Existing long-range cues were color, eye shape, crest and forearm silhouette. The original torso carried the head through full lean, and the launcher's authored forward bores rotated upward another 55 degrees in the resting animation.

- [Vanguard](SightlineVanguard.png) keeps orange forked ears and sharp running greaves. A broad red visor follows the target. Hooked knuckles and point claws alternate into the leading strike.
- [Lancer](SightlineLancer.png) keeps violet fins and an enlarged cyan cyclops lens. Charged twin forks converge toward the projected aim line. A circular power aperture sits at nominal B.At(128), matching the existing projectile height. Gameplay still fires from the center of the body.
- [Bulwark](SightlineBulwark.png) keeps amber armor, a slotted optic and the six-port hammer faces. Tall stack shoulders and a heavy shielded lower leg broaden the silhouette. Both fists raise, snap their shock cells down and rebound during the existing strike. The ground zone remains a separate gameplay effect.

Layered plates, inset vents, keyed pivots, exposed rams and repeated chest hardware connect all three. Colored greaves and boots carry through the distant meshes. The activation signal uses the existing material and quantizes brightness to limit updates. No additional point lights or particle systems.

## Runtime contract

Copy the 39 sight_*.tri assets into Content/Models and the three Sightline source files into Source/Flux on the Proofroom runtime. Include SightlineVisual.h before Field.generated.h and add SightlineVisual::FRig Sight to FHostile. The integrator owns selection, throttling, hysteresis, culling and fallback. No default thresholds are imposed.

1. Use SightlineVisual::Bind(B,Tier) after the hostile actor root exists and its uniform scale and yaw are set. On true skip the legacy mesh loop. On false keep the legacy path. Call this for the ordinary type 0–2 enemies only. Leave the type 0 Proofroom training dummy unbound.
2. At the start of Anim use if(SightlineVisual::Pose(B,Dt,Speed,Age,GetActorLocation()))return. The method ignores all unbound units. Set B.Sight.Tier only through the API. INDEX_NONE indicates an unbound unit.
3. SightlineVisual::Retier(B,Tier) returns true on a successful change or if already at that tier. Missing asset files cause a false return before replacement. The previous rig remains intact. The file probe caches availability per process and family/tier, so restart after installing new files. It checks existence only. Run the file validation before deployment to catch malformed content.
4. Enumerate B.Sight.Part[0..SightlineVisual::Count(B.Sight.Tier)-1] for custom visibility. Hiding or destroying the whole actor covers all parts. Every component attaches directly to the root, has no collision and does not affect navigation. B.Limb[0..3] aliases the first four stable components at all tiers. B.Core remains untouched. The actor owns the components, including through the legacy wreck handoff.
5. Existing FluxLoadMesh caches parsed geometry. The adapter loads only on successful binds and actual tier changes, copies paired sections and materials once, and retains the last aim and animation clock for re-posing. Transitions still create or remove seven close components and replace sections, so avoid oscillating across thresholds. Distant rigs retain body shadows only. Three or four close rigs are the intended budget.

|Role|Legacy triangles|Close triangles / sections|Medium triangles / sections|Far triangles / sections|
|---|---:|---:|---:|---:|
|Vanguard|4,872|9,696 / 60|2,568 / 16|1,224 / 11|
|Lancer|5,260|10,668 / 61|2,836 / 18|1,248 / 11|
|Bulwark|6,268|11,260 / 58|3,680 / 18|1,216 / 11|

Close uses 12 components, medium and far five. Distances are unscaled centimeters. The actor yaw and origin stay at B.At(85), nominal hip Y ±17 and shoulder Y ±36 at Z 53. The motion solver places all parts in actor-local coordinates. Slot 4 carries the torso. At close range, slot 5 pivots the neck at approximately (1,0,67), slots 6–7 the shins, 8–9 the feet and 10–11 the forearms. Femur and tibia lengths are 40 and 42. The elbow is 29 below the upper arm. Lower tiers bake these joints into the hips and shoulders. All scales remain positive. No gameplay hit boxes, target samples, fire timings, navigation or damage values were changed.

## Reproduction and checks

Run the commands below from the Art folder in staging. SightlineProbe.cmd expects Windows VS 2022 Build Tools and compiles just the dependency-free motion solver. SightlineSamples.z contains those samples, so rebuilding the probe is necessary only after a motion change. Python reads the optional uncompressed output first. Python image studies require Pillow and NumPy. Use single-thread Blender background mode for generation and re-open checks. Save manual edits separately before regenerating.

```
python -B Sightline.py
.\SightlineProbe.cmd
python -B SightlineQA.py
python -B SightlineAudit.py
python -B SightlineRead.py
python -B SightlineStudy.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P SightlineStudio.py
blender -b Sightline.blend -t 1 --python-exit-code 1 -P SightlineQA.py
```

The 150-frame Blender study exposes camera views from the front, back and raised angle. Enable the hidden medium and far collections to inspect alternatives. Select groups by part name or edit mesh islands. Paired limbs share data. Frame 1 is neutral, 22 advance, 58 sidestep, 107 warning, 111 release, 124 flinch and 132 stagger. Actor poses use the actual portable C++ solver samples. Workbench uses study colors. Signal brightness is stored as the animated signal_power property for comparison with the runtime.

- Reimported all 39 exports. Verified directed edge balance, positive aggregate volume, finite vertices, unique nonzero triangles, palette, limits, exactly one head signal swatch and re-opened Blender triangulation. Each part passed the conservative solid-connectivity and axis-aligned different-color coplanar checks. Neighboring armor and hinge pieces deliberately overlap at their joints.
- MSVC standalone tests ran 54,000 randomized stress states and 1,350 scripted poses. Maximum measured near joint separation was 0.000027 cm. The representative forward optical-axis point stayed within 26.46 cm of the existing 28 cm critical sphere. This check concerns the optical center, not every edge of the helmet. An earlier 37 cm extreme was corrected by constraining the head and distant torso lean.
- Blender 5.3.1 reopened the scene and verified 9,900 component transforms plus signal samples. The three-quarter comparison and turnarounds use individually framed views. The read sheet uses fixed-scale perspective at 20 m, 94° horizontal FOV, 1920 × 1080 and the existing scale multipliers 1.0, 0.95 and 1.22. Approximate projected head-signal coverage at neutral rose from 15.6 to 34.6 pixels² for Vanguard, held near 49 pixels² for Lancer and stayed above 56 pixels² for Bulwark. The distant variants retained visible emitters through load and release. These are offline opaque depth-buffer samples, independent of Unreal bloom, fog, post-processing and live dynamic lighting.
- No Unreal process, UE build or game save was used. The integration owner should verify live material brightness, transitions, hit response and budgets on the target machine.
