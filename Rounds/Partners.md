# Field partners

[Player guide](../Partners.md) · [Rendered examples](../Previews/Partners.md)

After compiling FluxEditor, run `python -B Rounds/VerifyTogether.py --workers 1 --only PetMenuCheck PetPairCheck PetEscortCheck PetMatchCheck` from the project root. The editor fixtures use disposable profiles. Read the fresh per-case logs in `Saved/Verification` for failures.

PetPairCheck uses a transient profile. It fits all fifteen pairs, checks stale previews and exercises a protected one-HP Caravan target with another foe available. Medals use a separate saved counter for each partner.
