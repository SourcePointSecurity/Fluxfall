# Four operator powers

[Player guide](../Daybreak.md) · [Rendered examples](../Previews/Daybreak.md)

After compiling FluxEditor, run `python -B Rounds/VerifyTogether.py --workers 1 --only SunprintCheck FireflyCheck` from the project root. The editor fixtures use disposable profiles. Read the fresh per-case logs in `Saved/Verification` for failures.

Generate the portable operator cards with `python -B Art/crew_planner.py` and verify them with `node Art/crew_test.cjs`. The 22 signature tips and simulation controls use the same power names as the game.
