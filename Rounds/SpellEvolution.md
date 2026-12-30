# Spell Evolutions implementation notes

See [the player guide](../SpellEvolutions.md) for controls and examples.

## Design

The useful design precedent is a choice of behaviors for a single skill, with deeper variations earned later. [Blizzard's official skill tree overview](https://news.blizzard.com/en-us/article/24267729/prepare-for-the-reckoning-lord-of-hatred-draws-near) discusses how later choices can change an active skill. Here each school has its own optional form, motion and finish. This keeps the 12 original points and the original school previews intact. A player can compare shapes on the same diagram used to animate attacks.

## Data and lifecycle

- SpellEvolutionRules.h contains the 48 choices, point gates, motion modifiers, target limits and hit rewards. Each school has 226 legal trained configurations plus the original. Seven points across three ranks per row leave room to specialize. Every prior school XP source counts, including the existing Brass Isles route.
- The word in FFluxSpellRecord uses three bits per row. Values 1 to 3 select the left skill, 4 to 6 select the right, 0 clears the row and 7 is invalid. Reading trims the word to earned XP and prerequisites. Presets use two optional fields. Absent values preserve a school, while a deliberate zero clears it. Existing rank indices, array lengths and preset version are unchanged.
- A currency-free draft supports side switches, refunds, protected profiles, pending exits and input neutralization. The seven-point range loan never changes the saved MK. The existing range edit path resets a timed comparison on a build change.
- ArcCombat issues a ticket on a paid cast. Only the first confirmed primary loss consumes it. A link records the highest issued serial, so a spell already airborne at that instant cannot answer it. The answer has to cross an unobstructed path within 550 cm and 4.5 seconds. A reply can deal its own form damage without starting a second link.
- SpellEvolutionPatterns.h evaluates 16 primary and eight linked attacks. Every pass samples swept capsules or annuli at fixed times, checks cover from both the player and the hit point, and resolves weak references again after damage. One victim per pattern is counted once. Secondary hits share the normal spell attribution path and exclude cast, companion and class feedback loops. The solo test runs once when the last pulse resolves.
- SpellEvolutionMotion.h drives the painted preview and a transient, noncolliding world mesh. The field renderer batches strokes in one section, reuses buffers and quiets motion for reduced effects. The same timing table drives Art/SpellEvolutionSound.py. Audio IDs 1512 through 1527 are independent 48 kHz mono effects.

## Verification

1. Run **python -B Art/SpellEvolutionSound.py --verify**. It checks reproducibility, transient timing, gain, DC offset and distinct samples. The sixteen cues together occupy 1,282,080 bytes.
2. **Flux.Spells.EvolutionLogic** covers raw and invalid allocations, both switch directions, controller latches, every legal build, all 56 ordered school combinations, area geometry, time steps at six frame rates, rewards and projection bounds. The standalone C++17 version passed 168,871 checks across 1,808 trained school builds, 2,544 attack configurations, 15,264 timed runs and 14,448 drawings.
3. **Flux.Spells.EvolutionProfile** exercises the real school XP API, thresholds, legacy defaults, save serialization in memory, preset recall, failed recall rollback, protected slots and the temporary practice budget.
4. The **-FluxTrial -FluxSpellEvolution -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60** scenario exercises real menu inputs, all eight paid casts, two linked spells, twenty-four geometry probes, an obstruction raised after impact, a one-time cooldown rebate, cancellation and both special range modes. The trial checks the parked profile byte for byte. Add **-NullRHI** for CPU verification or **-FluxShots** on the renderer for eight screenshots. A successful run prints **SpellEvolution complete PASS schools=8 forms=16 links=8 controls=10 range=2** followed by the check and screenshot counts.
