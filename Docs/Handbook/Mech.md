# The machine crews

Watch the center lens as the body changes shape. A critical hit during the warning stops an ordinary attack. Gravebell and Red Headsman take two lens hits during their third attack. A broken windup leaves the plating open for 1.17 seconds and raises the damage you deal by 21 percent. A stun or disruption can stop a windup too.

| Enemy | First and second warnings | Third attack | Safe response |
| --- | --- | --- | --- |
| Raspjaw | It spreads its mandibles and draws a straight charge lane. | Fire marks flank the landing. | Step across the arrow early. Keep moving past the flanking marks. |
| Gravebell | A single mortar ring gives way to a split salvo. | Four marked blasts surround the original target point. | Leave the first ring. Hold the gap between the later marks. |
| Dreadwing | The wings fold before one bolt or a pair of bolts. | Five shots fan out from the two pods. | Move sideways after it commits. Hard cover stops the bolts. |
| Blind Sun | One beam, then two, follow the lines from the rotating eye. | Three heated rays span the firing lane. | Reach the space between the lines before the flash. |
| Red Headsman | A wide cut alternates with a narrower overhead chop. | A broad sweep reaches nearly behind the shield. | Get behind the back plate or step beyond the arc. |

The five machines enter ordinary reinforcement slots in Campaign, signed Expedition rooms and Swarm. They leave the opening formation, reserved specialists, named encounters and final boss seat intact. Their health follows the district, variant and challenge rules of the original slot. Their warning colors, silhouettes, timing and hit locations remain available with reduced effects.

## Rebuild and inspect

- Run `python -B Art/MechCheck.py --pose` to compile the standalone C++20 rules study and export 120 frames of production motion for each family.
- Run `python -B Art/MechPlate.py --verify` to inspect the 4096 by 4096 packed surface. Omit the flag to regenerate the source. The Unreal PythonScript commandlet `Art/MechBake.py` imports it into the Finish folder and creates M_MechPlate in a clean project.
- Run `blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python Art/MechFoundry.py -- --proof` to rebuild the source scene, animation and both mesh levels. The output includes 192 moving mesh files. Run `python -B Art/MechCheck.py --art` to check each triangle, joint, eye, firing socket, model bound and temperature lamp against the native poses.
- Run `blender --background --disable-autoexec --python-exit-code 1 Art/MechFoundry.blend --python Art/MechGallery.py -- --final` for a full-resolution studio render of the production meshes and surface.
- Run `python -B Art/MechSounds.py --verify` for all thirty 48 kHz mechanical effects. The preview flag `--preview` also writes a local audition file.

For an isolated development trial, add `-FluxTrial -FluxMech -FluxSiege -RenderOffscreen -NoGamepad -UseFixedTimeStep -FPS=60` to the existing trial launch. Use `-FluxShots` for approach, super, strike and wreck frames. Repeat with `-FluxQuietContacts` for lower motion. The trial checks the live 4K finish, moving Chaos bodies, lens traces, wall and ceiling obstruction, committed targets, the three attacks per family, interruption counts and detached armor physics. It uses a transient player profile.
