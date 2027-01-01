# Signal Crew

The title deck now offers 60 operators. The last two groups of six are the Signal Crew. Your operator, class, pet and equipment remain independent choices. Existing operator IDs 0 through 47 retain their positions.

## Xbox and keyboard controls

Use LB and RB, the left stick, or the left and right arrow keys to browse. Click any of the two rows of numbered tabs for direct selection. Move the left stick vertically or press Q and E to inspect the six operator upgrades. Selecting a preview leaves the saved operator alone until deployment.

During play press D-pad Down or Z to use your personal power. Train a path, meet the trigger on its card, then press the same button again when the follow-up is armed. Each row has two alternatives. The follow-up spends its own window and leaves your power recovery running. Cast a path art with Y plus LB, X or RB, or with 4, 5 or 6.

## Hangar positions 49 through 60

| Tile | Pilot | Power | How to use it | Follow-ups |
| --- | --- | --- | --- | --- |
| 49 | Aris | Dawn fan | Start low and steer the widening spread. Shoot exposed targets. | Daybreak or Flare line |
| 50 | Beck | Bell return | Send the hammer past the group, then sidestep to redirect its return. | Rebound or Deep chime |
| 51 | Ceto | Wellspring | Move between erupting springs to recover health. | Wet season or Mineral bed |
| 52 | Dian | Scissor rail | Face a long corridor and track where the two rails cross. | Blue shears or Flux nail |
| 53 | Enzo | Bathysphere | Draw enemies into the shrinking pressure field. | Dry chamber or Sea vent |
| 54 | Faye | Outriders | Trace a lane for the paired drones and use their speed boost. | High draft or Paired flares |
| 55 | Goro | Breakwater | Face incoming bolts. Keep the shield between you and the volley. | Backstop or Iron spray |
| 56 | Hali | Wake drum | Push a crowd along the advancing shock front. | Foam line or Carry wave |
| 57 | Ivar | Pin rain | Mark a formation and move while the pins ignite it. | Watch flag or Signal flare |
| 58 | Lumi | Moon pool | Move near enemies. Hits from the two orbiting lights restore health. | Quiet glow or Refuge |
| 59 | Pax | Long convoy | Advance with the moving screen and collect ammo as it connects. | Pit lane or Supply run |
| 60 | Yara | Vortex | Reel a crowd toward the center of the tightening spiral. | Inner eye or Whirlpool |

## Development checks

- `Art/Operators60.blend` contains the 12 editable rigs. `Art/Operators60Foundry.py`, `Art/Operators60Motion.py` and `Art/Operators60.py` define the models, articulation and colorways.
- `Art/Operators60Sounds.py` creates the 36 original sound effects from 2900 through 2935.
- `python -B Rounds/Operators60Check.py` checks all 252 generated meshes, fitted head sockets, portraits, registrations, sound levels and unique outputs. This check reads the installed data and writes no profiles.
- `python -B Rounds/OperatorContrast.py` samples all 1,008 frames from the twelve installed movies and flags broad areas of bright color across the view or the center of the frame. Check any flagged clips at full resolution. The test measures these scenes and does not assess physical comfort.
- Open the Blender file in background mode with `--python Rounds/Operators60MotionCheck.py` to compare all sampled joint poses.
- The Unreal automation group `Flux.Operators48` retains its historical name so older launchers can run all the added coverage. It includes a 48-operator profile round trip, a clean expansion to 60 and checks of cue timing, target caps and defenses.
- In a development build use `-FluxTrial -FluxOperators48 -FluxShots` at 60 Hz to inspect the real title selection, performances, loadouts, casts, follow-ups, cancellation and equipment transitions.

The operator models use the game's jointed rigid parts. The preview stage and the shoulder camera use different camera framing. The stage, stand and small title badge are presentation pieces only.
