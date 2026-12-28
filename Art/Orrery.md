# ORRERY · mariner's celestial automaton

ORRERY is the walking astronomical instrument from Drift. Its indigo pressure hull, gilded scale, maritime rank bars and split solar sails connect the Parallax chart, Choir bell and Tideglass skiff. One hot pupil leads the player's aim. Cold blue lamps distinguish the two telescope muzzles and three satellite launchers.

## Integration

Stage the 11 orrery_*.tri files from Content/Models and both DriftOrrery source files. Include DriftOrrery.h before Field.generated.h and give FHostile the member `DriftOrrery::FRig Orrery;`. No actors, components, sounds or persistent effects live outside the boss actor. New cameras and lights are unnecessary.

- Type 30 is a walking boss. Use uniform scale 1.66 as a starting point. Allocate a standing pad at least 4.6 m across. Its silhouette reaches approximately 4.05 m high at this scale. Reserve additional clearance for turns beside architecture.
- Call `DriftOrrery::Bind(B)` once after setting the root component and uniform scale. Skip the generic mesh loop for this type.
- At the top of Anim, return on `DriftOrrery::Pose(B,Dt,Speed,Age,GetActorLocation())`. This handles facing, stride, pressure-hull motion, pupil tracking, armillary phases and all local transforms. The root uses B.At(85), Lift 0.
- During wind set B.Lock to the desired target. Keep B.Pattern stable until fire. Pose caches the last charging slot while B.Strike > 0. Use a 0.34 s strike pulse at release. Slot 0 lifts the telescope pair for a broadside. Slot 1 holds those barrels up and warms their lamps and the middle ring for a horizon sweep. Slot 2 spreads the solar sails and accelerates the outer satellite carriage. Exposure or stun brakes the three rings, lowers the chassis and lights the eye. Gameplay owns timing, damage, projectiles, tell geometry and audio.
- Forward Wildhunt::Sample for this type to `DriftOrrery::Sample(B,Slot)`. Slots 0, 1, 2 and 3 cover keel, port shoulder, starboard shoulder and live pupil. Their radii are 60, 40, 40 and 25 cm before scale. Only the pupil counts as critical. The broad shoulder and torso proxies intentionally omit the silhouette tips. For aim assist, `Eye(B)` returns the real tracked pivot plus its transformed forward offset.
- Use `Muzzle(B,-1)` for port and `Muzzle(B,1)` for starboard. `Satellite(B,I)` returns the three orbital lamp tips for I=0..2. These return world positions from the latest pose. Capture a locked targeting segment once in gameplay if the attack must hold its exact location.
- Optional `DriftOrrery::Release(B)` dims the lights and drops all borrowed pointers before moving the actor to the existing wreck list. Actor destruction normally owns cleanup. Release is terminal for that actor.

## Mechanics

The common armillary center is (46,0,57) relative to the root in local cm. The pupil's center target is 32 cm ahead and moves with its damped yaw and pitch. Its housing recoils 3 cm and the telescopes travel 9 cm. Independent precession and counterrotation separate the dials. Each ring uses a disjoint spherical shell so even arbitrary relative rotation leaves room for the other two. The thigh and shin link lengths are 37 and 38 cm. A two-link solve sets the knee and maintains the sole's ground height beneath the moving hull.

The assembled model uses 15 movable components, 14,564 triangles and 69 color sections. Both legs reuse the same three sets of mesh data and material instances, while both telescopes have separate signal instances. Only the pressure hull casts dynamic shadows. The animation path updates transforms and quantized signal intensities. It performs no mesh generation or file access.

## Authoring and tests

Orrery.blend has editable components, linked copies for repeated parts, pivots with slot and file labels, and 193 frames at 24 fps. Its timeline runs from patrol to the three windups and brake recovery. The preview sheet Orrery.png comes from the geometry rasterizer in OrreryStudy.py. It uses a separate illustrative lighting model. Unreal lighting and the gameplay state machine still require in-engine review.

The following checks passed in the staged Art directory with Blender 5.3.1 and Python with NumPy and Pillow installed.

```powershell
$Blender = 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe'
& $Blender -b --factory-startup -t 1 --python-exit-code 1 -P Orrery.py
& $Blender -b Orrery.blend -t 1 --python-exit-code 1 -P OrreryQA.py
python -B OrreryQA.py
python -B OrreryStudy.py
```

- Blender reopened all 15 pivots. The per-material geometry and 240 transform snapshots matched the source. Its exports were byte-identical to standalone Python.
- Triangle checks covered winding, directed edge pairing, finite coordinates, duplicate faces and RGB. The radial shells span 35.437–43.673, 46.724–61.018 and 64.063–84.381 cm. The minimum eye-to-iris separation across sampled tracking and recoil endpoints was 1.084 cm.
- All 193 stance samples kept at least one foot on the floor and both ankle and knee connections continuous. The animation's local envelope relative to the root measured X −94.3…96.8, Y −135.2…135.2 and Z −85…158.6 cm.
- All 2,940 occlusion probes across 49 animation frames, 12 viewing directions and 5 target locations passed. This is a geometry check around the pupil. It does not test map occluders, latency, gameplay hit resolution or an Unreal build.

