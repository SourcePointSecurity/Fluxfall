# Gun Legacy implementation notes

See the [player guide](../GunLegacy.md) for controls, combat timing, upgrade thresholds and practice examples.

## Design and sources

The [Bungie Weapon Crafting Guide](https://help.bungie.net/hc/en-us/articles/4415502983188-Weapon-Crafting-Guide) ties new choices to using a specific weapon and allows later changes. [Blizzard's Tempering update](https://news.blizzard.com/en-us/article/24244465/vanquish-the-lesser-evils-in-season-of-divine-intervention) makes choosing a desired modifier deliberate and provides a way to recover from a decision. In Fluxfall those ideas informed free per-gun sidegrades that cost direct damage and reward a repeatable combat action. The three paths, interactions, numbers, sound design and vector animation are original.

## Storage

- GunLegacyRules.h is the portable reference for path words, family grouping, numerical behavior, action timing, school payloads and the 12 sound IDs. GunLegacySave.cpp binds it to UFluxSave. A byte in MasteryPaths belongs to each permanent gun ID. The game looks up Model using the live catalog. Extra variants can share a model without sharing progress.
- Bits 0 and 1 select a path. Bit 2 selects opener B and bit 3 selects finish B. Exact zero is Original. Reserved and malformed values return to neutral. A legitimate word is trimmed to the rows its XP can support. A missing or shorter table expands with zeros. An unowned gun cannot hold a latent choice.
- An absent preset field is INDEX_NONE. Modern presets capture a full word including an intentional zero. Comparison shows the path, opener and finish. Apply recomputes the preview on a duplicate before writing. The existing 77 rank entries and preset version stay unchanged.
- The transient loan flag raises only the Legacy rank floor to 80. The campaign and saved range copy use the normal rank. Weapon Arts budgets, Gunsmith points, ownership and training XP have separate sources of truth. The gun-level formula stays uncapped.

## Combat

The gun's direct cost enters DamageFor once. Sustained DPS, armory comparisons and current gun damage then use the same value. The bonus is conditional. Six handling groups supply different travel, recovery-window padding, magazine recovery and kick reductions. A player can tune a gun and immediately see the new window.

The trigger record carries an epoch and ordinal. Shot credit spends one opportunity across a release. The first contact must match a live actor and simulation frame, then actual health lost through the final damage pipeline. Rejected, stale, stowed, duplicate and passive hits cannot claim a second benefit. A new opening fences out earlier in-flight projectiles.

The mark and release own weak actor references. Target selection is evaluated at delivery. A single target follows its actor. Ground effects stay on the marked point and choose at most three visible targets, ordering the original recipient first. Revalidate before every hit because damage can remove or reorder enemies. Secondary damage enters the normal guard pipeline with the class and pet resolvers fenced. School statuses use the existing class status handler and movement restrictions. Storm refunds pay once for a surviving target. Gun swaps cancel work, invalidate serials and retain recovery. Reload acceleration advances the existing animation timer. The action clock only advances with simulated combat.

## Presentation

GunLegacyDesk.h, GunLegacyInput.cpp and GunLegacyView.cpp isolate look, stage, confirm, discard and apply. Pointer regions and controller rows correspond. GunLegacyGlyph.h draws six mechanical side views and three moving action marks. GunLegacyPaint.cpp uses one transient, noncolliding mesh for the current mark with a visibility check. Compact and reduced-effects settings are respected. Art/GunLegacySound.py creates one dry spatial sound per build from synthetic noise and resonances, with timing read from the rules. IDs run from 1540 through 1551 at 48 kHz mono little-endian signed 16-bit.

## Validation

- The expanded catalog passes 596,885 checks in the isolated rules probe. All 168 model rules cover 2,016 builds, 12,096 timing simulations at six frame rates, 156 routes and 13,968 diagram frames.

### Earlier runs

- The isolated MSVC C++17 probe of GunLegacyTests.cpp passed 165,112 checks. It covers 67 model rules, 804 builds, 4,824 timing simulations at six frame rates, 156 draft routes, damaged words, ability costs, caps, recovery, expiry and 6,984 diagram frames. Observed maxima were 69 world strokes and 153 diagram strokes within budgets of 112 and 360.
- The audio generator and its --verify mode both passed all 12 cues. Total size is 623,040 bytes. Verification regenerates every file, rejects repeated cues and checks edge samples, peak, mean, RMS, and the transient near the payoff.
- The native automation names are Flux.Guns.LegacyLogic and Flux.Guns.LegacyProfile. The latter writes a transient earlier tagged archive omitting both new properties, round-trips a complete modern SaveGame in memory, iterates every live gun and build, and verifies protected profiles, malformed choices, old loadout semantics, preview isolation, training and restoration.
- GunLegacyTrial.cpp is the isolated controller and combat replay. Use the existing trial runner with -FluxTrial -FluxGunLegacy -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60. Add -NullRHI for CPU or -FluxShots for nine rendered views. Expected totals are 11 control groups, 12 action combinations, eight school status checks, three negative groups and two training contexts. The replay requires a transient unsaved profile and verifies the parked campaign byte for byte.
