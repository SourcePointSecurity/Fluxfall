# Windstep effects

Gunner vents copper and ice jets opposite the horizontal impulse. Flashing past the two small chevrons reveals the throttle side. Landing leaves two separated pairs of arcs.

Medic opens four jade brake petals in free air. The moving pair of edges curl upwards around plus-shaped vents. The petals open against the surface upon contact.

Arcanist winds two helical strands around each side of the frame and releases hollow diamonds. The third-person wake and floor traces are triple spirals.

## Hooks

Include Airware.h. The caller owns permissions, cooldowns, physics, time, controller input and sound.

- Call Airware::Launch(F,Spec,Velocity) once on the accepted second impulse. Velocity is the intended world-space launch vector in cm/s.
- Call Airware::Step(F,Spec,Since,Dt) after camera FOV and relative location are set, before Simulate, while airborne for the first 0.42 simulated seconds. Since is elapsed time in seconds.
- Call Airware::Land(F,Spec) once on landing after this jump. The floor settles on the measured surface normal. A missing or too-steep contact omits the splash.

These effects only use existing helpers. F.Ribbons owns two disposable records during flight or one on landing, releasing them via its usual timeouts and sector reset. The camera stroke lasts less than one simulation step unless refreshed. The world wake lasts up to 430 ms and a landing up to 420 ms. Pulses with attack handles always draw first. New pulses leave six slots free and the pen checks for 192 free strokes before each contribution. No new persistent component, mesh, light, postprocess, collision channel, asset import or save data. Aether's existing budget may accept one off-axis launch burst with an unobstructed path to the underside of the wake. Its own priority and lifetime limits apply.

Tune[6] off or Flash below 100 gives four short stationary world lines and no new edge motion or Niagara. Flash at or below 25 and -ClassicAirware skip the effects. ADS over 0.20 suppresses the edge geometry. Camera-edge ribbons are world geometry, naturally occluded by nearby walls. The projection follows UE 5.9's normal FOV rules including the current viewport and camera override. It assumes a single local viewport and the standard modern MaintainYFOV setting. Nonstandard legacy projection console overrides are outside the test matrix.

## Reproduce the checks

Use MSVC 2022 Build Tools, Python 3, NumPy and Pillow. Run in a working copy with Source/Flux already populated. The optional first argument to AirwareNative.cmd is the absolute path of the baseline Source/Flux directory if separate.

~~~powershell
& .\Art\AirwareNative.cmd
python -B Art/AirwareStudy.py
~~~

AirwareNative.py compiles the production Airware code with the original FFluxPen tessellator, queue and Niagara budget declarations. The host harness supplies camera, world and vector test doubles. It exercises changing yaw, extreme pitch, 24 to 240 fps, 5:4 to 3.2:1, three fields of view, four axis configurations, invalid commands, comfort and budget gates, interrupted flight and tilted landings. The software study projects the generated triangles into a 1280 by 720 frame and measures colored coverage. The center and right columns use illustrative oblique projections. The board estimates bloom and omits Niagara and the weapon. It cannot certify Unreal materials, occlusion or final frame timing.
