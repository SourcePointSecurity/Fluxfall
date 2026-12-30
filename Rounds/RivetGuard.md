# Rivet Guard presentation

## Data and budgets

The figures below describe the armor fitted over the original arm castings. The default game also equips [Signal Works](SignalWorks.md), which replaces those wrist parts. That page includes complete counts for the armed rigs.

The artist source reads the existing Sightline, Pursuit and Battalion parts without rewriting them. The new embossed cheek pieces, pressure vanes, shoulder tags and edge wear are local to a head, shoulder or torso. They follow the same transforms as the original part. A single vertex-colored body section on each joint uses the existing Galleria 2K surface tile. The visor, hand emitters and other active indicators get a separate signal section. The palette map accepts only the known source swatches, expected triangle count, expected lamp channels and a bounded local volume for each piece. If a component is missing or invalid the original rig takes over.

A spawn chooses one of four workshop finishes and a separate motion phase from its existing sector seed, role, initial stride phase and remaining count. That choice stays in the live visual rig. No additional loot, layout or profile RNG calls are made. The palette cache stores one CPU mesh and two bytes of paint metadata per solid vertex. A copy goes to a component on assembly or a tier change. Repainting another enemy never writes to an existing component. There are no additional texture samples per Galleria pixel or per-tick mesh rebuilds.

The four nearest eligible enemies may use 12 joints. A maximum of 11 use close or medium art. Medium and distant rigs use five joints individually posed. No extra collision, shadows or game-thread actors are allocated for the fits. Motion changes affect the near tier only. New guard poses fade in over about a third of a second and relinquish the arms on a telegraph, flash, strike, recoil, stagger, dash, active guard or fall. The elbow socket is solved after the shoulder moves. Core locations, strike timing, projectile directions, foot contacts and the ramp solver stay under the existing combat systems.

| Role | Near faces | Medium faces | Distant faces | Body and lamp sections at close range |
| --- | --- | --- | --- | --- |
| Vanguard | 13,382 | 1,776 | 1,124 | 15 |
| Lancer | 11,970 | 2,836 | 1,248 | 20 |
| Bulwark | 12,464 | 3,680 | 1,216 | 18 |
| Reaper | 13,099 | 1,428 | 888 | 15 |
| Sentinel | 8,402 | 2,496 | 732 | 16 |
| Harvester | 8,282 | 1,920 | 756 | 16 |
| Mender | 8,426 | 2,324 | 820 | 16 |
| Bastion | 8,478 | 2,228 | 788 | 16 |
| Scorpion | 8,466 | 2,312 | 804 | 16 |
| Sapper | 8,398 | 2,436 | 844 | 16 |
| Monk | 8,391 | 2,496 | 872 | 16 |

## Art and animation verification

1. Build and run `Rounds/RivetGuardProbe.cpp` as C++20 from the project root. The optional `--poses` writes the keyed close poses for the artist workbench to `Saved/Release13/RivetGuard.csv`. It verifies seed stability, front-on sight coverage, central critical aim points, elbow attachment and exact interrupt, reduced motion and distance behavior. The wide corners of some visors extend past the critical sphere in depth. Every tested frontal line through a facing lens still intersects it. The rear tips of Lancer antennae are navigation lights.
2. Run Blender 5.3 in background with `--factory-startup --threads 1 --python Art/RivetGuard.py`. Supply `-- --refresh-poses` to ingest the new probe samples or use the maintained samples. The optional `--render` writes the studio comparison sheets under the release work directory.
3. Run `Art/RivetGuardCheck.py` with Python for an exact source, mesh, palette, budget and motion audit. Run it in Blender for a second check of UVs, saved geometry and 25 sampled poses per costume.
4. Run Unreal automation `Flux.Arena.RivetGuard` and `Verify.ps1 -Only RivetGuardCheck`. The offscreen replay compares a stock rig with a fitted rig, then shows the four finishes at the same warning phase. Five tier changes per actor check for color contamination and lost signal materials. Use `-FluxShots` with hardware rendering to save inspection views. Repeat with `-ClassicLivery` for the stock path. Existing `-BasicRailArt`, `-ClassicPursuit`, `-ClassicCombatMotion` and `-LegacyRigs` opt out of the additional fittings.

[Player guide](../RivetGuard.md) · [Machine effects](Pressureworks.md)
