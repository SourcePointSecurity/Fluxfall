# Spell Evolution checks

[Player guide](../SpellEvolutions.md) · [Screens](../Previews/SpellEvolutions.md)

## Coverage

Run `Flux.Spells.EvolutionLogic` in [SpellEvolutionTests.cpp](../Source/Flux/SpellEvolutionTests.cpp). Run `Flux.Spells.EvolutionProfile` from [SpellEvolutionProfile.cpp](../Source/Flux/SpellEvolutionProfile.cpp) to verify the profile round trip. Compare the draft with its [saved selection](../Source/Flux/SpellEvolutionSave.cpp) after applying, refunding and discarding. Changing schools must leave the last applied choice intact. No attack input should pass through the editor.

## Replay

Use an isolated development profile for the [native trial](../Source/Flux/SpellEvolutionTrial.cpp). Add `-FluxTrial -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60 -FluxSpellEvolution` to the game launch. Add `-FluxShots` for captures.

Check eight schools, sixteen forms, eight links, ten control steps and two range modes. Chain Lightning must open one link. A fresh Fireball impact inside the ring consumes it once and still delivers its own form. Verify a blocked connection against cover and compare the original spell progress after leaving the loan kit.
