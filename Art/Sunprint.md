# The last tram

## Suri and Sunprint

The ice cut power to Frostharp with a tram still on the line. Suri had a brass survey ring, a map of the pass and twelve minutes of sun. She split the ring at its hinges and used two moving strips of daylight to mark the rescue route. The tram made it down. Her return signal never reached the station.

Choose Suri for a deliberate shot at a distance. Use D-pad Down or Z to unfold the heliostat. For six seconds a direct weapon hit can fire a ray every 0.88 seconds within 23 m. Repeated pellet or projectile contacts from the same release share a ray. Cover still blocks the shot.

While the lens is open, use either equipped spell. Hold LT and press LB or RB, or use 1 or 2. Each successful cast powers two bright rays. They deal 40% extra damage and can split to an additional visible foe within 6 m of the impact. Two spells can be banked. Each of the eight spell schools works. Missing a spell requirement leaves the reserve unchanged.

* Burning glass concentrates every ray on one foe for 20% more damage. Use this against a warden.
* Kaleidoscope adds one target to every ray. Each takes 70% damage. A bright ray can reach three enemies.
* Daymark is the optional follow-up in Paths. Open it with two rays or one spell. Aim at up to two foes within 25 m and use Down or Z again to attack and recover six mana per target. The lens stays active.

Ranks shorten the cooldown, extend range, strengthen the beam, quicken the shutter, keep the lens open longer or increase bright shots per spell. Expedition pairings suggest Quay and Loom with a volley weapon for groups, or Loom and Choir with a precision weapon for wardens.

## Kest and Ramjet

Kest was flying the escort when the collector iced over. The rules called for a landing with one working engine. He put the passengers down, stripped a pressure fan from the abandoned tram and took off again. Suri heard the fan long before the little rescue light came over the pass.

Choose Kest for close combat on the move. Use Down or Z to start the turbine. It starts full and holds its pressure until it can hit a visible enemy in front of you. The first wave can hit three foes within 11 m. Turn to bring enemies into the cone and circle or strafe to stay in range. Travel 8 m to recharge, or cast either spell. The starting duration is 6.2 seconds.

Walking, running and evading all work. Firing and aiming stay available. Pressure comes from distance traveled. Standing still and aiming into a wall will hold a charged wave. A spell can add a second banked wave. Waves are at least 0.8 seconds apart.

* Overdrive adds 35% damage and limits the fan to two targets. You need to get 3 m closer.
* Rescue trades 30% damage for a shield worth 3% of max HP on each wave that hits. It stops at a quarter of max health and preserves any stronger shield.
* Breakout is the optional follow-up. Open it with two waves or one dash. When a pack closes in, use Down or Z again to hit up to four visible foes around you within 7 m. You get 2.5 seconds of haste to build another wave.

Ranks shorten the cooldown, extend the reach, strengthen each wave, reduce the required distance, extend flight time or widen the cone. Expedition pairings suggest Gale and Kiln with a scatter weapon for a crowd, or Reef and Gale with a sidearm for a mobile duel.

## Editing the characters

Open Sunprint.blend. Each operator has a Flight Deck bust, a full-body Pursuit run and a planted Discharge action. The last scene contains both receiver pins. The front of the body faces +X. Z points up and one coordinate unit is one centimeter. In the Blender viewport, use the vertex groups to select details such as a magnifier, heat vent or retaining ring. The pressure turbine and optical lens hang from the left glove in both action clips. In combat the engine positions the same instrument beside the aiming line and hides it near cover.

SunprintModels.py contains the original figure construction, palettes and shell contours. It adapts the Firefly primitive kit and glove dimensions for the same eighteen-joint layout. Device, hand, panel and ankle pivots are in SunprintMotion.py. Flight Deck leaves the torso at its origin to keep armor previews aligned. The clips last 4.8, 0.84 and 1.32 seconds. Their 60, 42 and 44 samples are quantized to local transforms in Source/Flux/SunprintMotion.inl. The Blender project replays the packed tracks at 50 frames per second. Unit quaternions use signed 16-bit components and joint positions use hundredths of a centimeter.

Rebuild in a working copy. The exporters overwrite the two models, motion data, Blender master and portrait files. Keep any manual edits in a separate file. From the source project root with Python 3.11, NumPy and Blender 5.3, run the following commands.

```text
python -B Art/SunprintModels.py
python -B Art/SunprintMotion.py
python -B Art/SunprintPacked.py
python -B Art/SunprintFrame.py
blender -b --factory-startup --python-exit-code 1 -P Art/SunprintRig.py -- --full --strict
blender -b --factory-startup --python-exit-code 1 -P Art/SunprintStudio.py -- --render
```

For a readback of the saved studio, replace the last flag with --reuse. Add --render --study --all to produce low-resolution action and portrait studies in Art/Studies. The ordinary renderer writes two transparent 1008 × 1152 PNGs. The rig audit checks contact at the moving sockets, the full set of ten armor silhouettes and the clearances between hands, visor, wings and held device.
