# Reserve training

[Player guide](../Reserve.md) · [Rendered examples](../Previews/Reserve.md)

After compiling FluxEditor, run `python -B Rounds/VerifyTogether.py --workers 1 --only ReserveCheck` from the project root. The editor fixtures use disposable profiles. Read the fresh per-case logs in `Saved/Verification` for failures.

Use `python -B Rounds/ReserveTests/Check.py . --full` for portable selection, projected XP, tier and save-compatibility checks. The signed target is independent of weapon swapping and remains valid after a reload.
