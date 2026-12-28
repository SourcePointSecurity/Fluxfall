# Pursuit | Vanguard and Reaper

Vanguard is a compact walking pressure plant. Orange enamel, two short chimneys and valve-faced piston fists identify it at range. Reaper has a white ceramic swallowtail mask, pink edge lamps, triangular pauldrons, paired long sabres and swept buckles. Both use real cut edges, overlapping plates and mechanical linkages. Surface shading comes from the game's existing Galleria finish and Signal lamp. The offline Cycles materials and lights are a studio approximation.

## Source

Open PursuitDuel.blend in Blender 5.3. The two near collections are visible. To inspect a cheaper assembly hide the near collection and enable its mid or far counterpart in both viewport and renderer. Every piece has vertex groups named for individual castings. Left and right use identical geometry under separate keyed transforms. Local units are centimetres, X forward, Y right, Z up. Timeline frames 1 through 210 run at 30 Hz. Advance begins at 12, side movement at 34. Scrub between 71 and 79 to see the planted weight transfer and first blow. A second release at 133 carries Reaper into a lunge. The impact response begins at 157, with a stagger at 178 and recovery by 206. The study is in place. Actor translation, AI and player targeting remain in Unreal.

PursuitForge.py is the authoritative design source. Modify its per-family profiles, palette or detail grades for exported changes. Blender-only edits do not feed the emitter automatically. Slot pairs share the same positive scale mesh. No duplicate left or right files are needed. Near has separate hip links, upper arms, body, mask, shins, boots and weapons. Mid and far bake the mask into the body, weapon into arm and boot into leg. Keep local components within 100 cm per axis. Emit body faces on every part. Red 255 is reserved for the one shared dynamic lamp swatch FF355C. Only head and fists have lamp faces at near, and torso and arms at mid or far.

## Rebuild in a development copy

Run from the source project root containing Art, Content/Models and the patched Source/Flux. Use system Python 3 with NumPy, Visual Studio 2022 Build Tools and Blender 5.3. For an isolated staging copy pass the absolute frozen Source/Flux path as argument 1 to both CMD scripts for missing headers. The read comparison needs the original sight_vanguard and slip_reaper .tri files. It looks in Content/Models first. Use one Blender process at a time.

```
python -B Art/PursuitForge.py
Art\PursuitProbe.cmd
Art\PursuitBindings.cmd
python -B Art/PursuitLand.py
python -B Art/PursuitRead.py
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/PursuitSight.py -- --fit --shell
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/PursuitStudio.py
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/PursuitStudio.py -- --verify
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/PursuitStudio.py -- --render --both
```

Forge writes all 26 parts and the face-count manifest in Source/Flux/PursuitParts.inl. The native probe compiles the actual solver and writes the compressed motion table PursuitSamples.z, which also ships with these art sources. Binding checks run real parser, preparation, Populate and Apply code on host test doubles. A test double counts a face as one index and omits actual GPU uploads, tangent math, garbage collection and world rendering. The fall checker uses the exported footprint against the final planted support pose. If a replacement changes the ground contact of the arms or chest, refit Pistons in ImpactMotion.h and check the computed gaps after the native probe. The sight test additionally enforces real projected lamp placement and measures self-occlusion. It uses simple front cameras with plus or minus 32 degree orbits and two different heights. It excludes environmental occlusion. The independent pose study compares native transforms to reopened Blender matrices.

## Playback and review

PursuitRead.png shows near, mid, far, profile and back. PursuitStudy.png alternates stock and revised rows per family. Columns use the same clock inputs for both versions and include wind, contact and recovery. PursuitClose75.png and PursuitClose79.png show winding and release from two different camera-relative headings, with no material postprocessing beyond the studio color transform.

Use the nonshipping disposable Unreal trial with -FluxTrial -FluxPursuit -RenderOffscreen -FluxShots. Add -ClassicPursuit for the stock comparison. Each pass captures Advance, Tell, Contact and Hurt for 0 and 4. The trial additionally cycles through every tier and checks attachment reuse, signal, section budgets and the four original body samples. The Unreal automation name is Flux.Pursuit.Contact.
