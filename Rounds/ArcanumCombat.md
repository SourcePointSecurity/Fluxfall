# Arcanum combat, rounds 196–204

The player owns one `FArcCombat` state for the current sector. The field calls `Cast` on an input request, advances `Tick` before enemy simulation and calls `Reset` during sector changes. School IDs are 0 for Chain Lightning, 1 for Fireball, 2 for Ice Storm and 3 for Spirit Wolf.

| Round | Work | Check |
| --- | --- | --- |
| 196 | Validate targeting, mana, cooldown and player state before spending resources. Snapshot the school's stats, apply the cast bonus, grant 20 spell XP and advance the active-power contract once. | Check that an invalid chain target leaves mana, XP and cooldown unchanged. Valid casts spend once and regenerate 10 mana per simulation second up to 100. |
| 197 | Route hits through `AField::Damage`. Resolve targets by actor identity after swap removal and measure actual HP lost. Maintain separate cast, hit, kill and damage counters. | Test overkill and the boss half-health gate with `Flux.Arcanum.Accounting`. |
| 198 | Chain Lightning selects a visible body sample near the reticle, then links to distinct visible neighbours in range. Each link draws a jagged two-colour arc. | Trace from the previous hit for each jump. Never reuse an actor in one chain or continue an effect through a wall. |
| 199 | Fireball sweeps a 14 cm sphere against the world and solves the earliest padded hostile contact along the travel segment. Split casts fan out from the central shot. Exposed targets take splash damage with distance falloff. | `Flux.Arcanum.SweptContact` exercises overlap, direct contact, a tangent, a miss and an already passed target. |
| 200 | Ice Storm projects onto a visible floor, checks each pulse against nearby exposed targets and adjusts falling shard paths for overhead structures. | Verify pulse count, expiry and fewer shards beneath low ceilings. The active shard budget is 24. |
| 201 | Spirit Wolf summons one to three allies. The pack copies the enemy navigation grid, maintains its own target field and can return to the player. | Bites require a target within 155 cm horizontally, facing alignment, an open shoulder-height lane and an unobstructed bite point. |
| 202 | Animate the wolf's seven separate body parts using travel distance, a bite lunge, head tracking and tail motion. Render spell models and contact effects from the dedicated meshes and existing flare pool. | Test expiration, recasting, and sector cleanup. A wolf never registers as an enemy or a physics blocker. |
| 203 | Track execution damage below 35% HP, half-strength echoes, three fire ticks and up to five 1% healing events per cast. Limit spell shields to half maximum HP while preserving larger existing shields. | Use weak actor targets so delayed hits cannot migrate to a replacement enemy. The 192-entry queue bounds follow-up work. |
| 204 | Animate a floating spellbook and rune for four seconds when a tome is awarded. Cap simultaneous books at eight and release all owned visual components on reset. | `Drop` is visual only. The progression system awards the loot once. Verify no lingering visual handles or partial cooldowns after a reset. |

## Verification

A temporary standalone C++ runner compiled the production `Contact`, `ActualLoss` and `ShieldGrant` functions against small vector and math adapters. A fixed seed of 4712 generated 200,000 random three-dimensional trajectories. For each trajectory, the runner compared both full and wall-limited segments with an independent nearest-point distance test. All 400,000 comparisons passed, including 4,475 cases where a nearer wall prevented a hit. Another 400,000 checks covered damage bounds and shield preservation.

The wolf uses alternating diagonal footfalls and computes the supporting hip height from the heel and toe of the actual Blender export. Sampling the foreleg and hind-leg vertices from −43° to 43° at 0.1° increments gave 1,722 stance evaluations. Lowest paw clearance ranged from 0 to 0.249 cm. Rising feet and the bite lunge intentionally clear the ground. Shards travel for 0.39 seconds before returning to the hidden pool. Books expire after four seconds of active simulation. Paused menus stop both clocks.

The two embedded automation tests are available under `Flux.Arcanum`. The standalone checks cover the mathematical helpers. They do not exercise Unreal collision, controller input, mesh rendering, audio, save persistence or the live AI. Those depend on the integrated game run.
