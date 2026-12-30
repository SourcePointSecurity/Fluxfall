# Shell-beast development notes

[Player instructions](../ShellBeasts.md) · [Behavior and pose](../Source/Flux/ShellBeasts.cpp) · [Rules](../Source/Flux/ShellBeastRules.h)

## Reinforcements

The seeded selector uses only the district layout seed, sector, journey and siege round. It chooses opposite families on waves two and five and a seeded third encounter on wave eight for the first five districts. Later ordinary districts select one of these waves. Override seats, variants, bosses and other specialist slots keep precedence. If every eligible unit has been taken, no new hostile is added. Each successful replacement preserves the stock health scalar, consumes exactly one seat, enters the same attack budget and applies the same normal reward policy.

Kiln Crab uses six articulated legs and a 1.26 second minimum tell. Needletail uses four legs, checks floor and line of sight before moving between lanes, and has a 1.08 second minimum tell. The first windup locks the aim point. The warning and release share the same muzzle and trajectory calculations. The release checks for new cover and player proximity before launching any damaging bolts. The two preview pulses use the existing light pool.

## Targeting

Keep the lit aperture in slot 3. All six Wildhunt samples use the live actor or the current articulated parts. Aim returns the moving aperture. The damage multiplier changes only after an interrupt, so body hits, spell bursts, pet attacks and unmodified rifles remain useful at every stage.

During a windup, one critical hit, stun or disrupt opens the shell. Accumulated fire equal to 21.5% of a crab’s maximum health or 17% of a Needletail’s maximum health also opens it. A pet mark, operator mark or elemental status increases this stagger contribution by 85%. The interrupted attack cannot discharge. The machine pauses for 0.57 s and takes 35% more damage for 1.48 s.

## Checks

- Build [ShellBeastsProbe.cpp](ShellBeastsProbe.cpp) as C++20 with assertions enabled. It covers 102,400 synthetic routes, 1,116,800 wave slots and 80 cancel/recovery sequences across eight frame rates.
- `python -B Art/ShellBeastsCheck.py` validates all 16 unique runtime meshes, the moving color key, per-piece limits and non-degenerate triangles. In Blender the same script reopens [ShellBeasts.blend](../Art/ShellBeasts.blend), checks the 22 crab and 18 Needletail components, samples aperture motion and verifies loop closure. The optional Blender script argument `--render` produces an inspection view.
- Unreal automation `Flux.Arena.ShellBeasts` covers eligibility, campaign cadence, counterplay and suppression of canceled projectiles.
- `Verify.ps1 -Only ShellBeastsCheck` uses a temporary profile to roll both ordinary journey IDs through AddBot, check seat accounting, land a live rifle critical on each moving aperture, test mark and arc assistance and count five real projectiles after recovery. Add `-FluxShots` and a renderer in an isolated editor run for both warmups, openings and releases.

