# District fights and moving hazards

[Player guide](../Docs/Handbook/Districts.md) · Rendered examples

After compiling FluxEditor, run `python -B Rounds/VerifyTogether.py --workers 1 --only SpillwayCheck CourtCheck IlluminatorCheck ConvergenceCheck StormfrontCheck` from the project root. The editor fixtures use disposable profiles. Read the fresh per-case logs in `Saved/Verification` for failures.

The artificial district fixtures isolate event rules and show the warning and recovery states. The controller traversal uses the normal spawn mix. Mask rewards and Sliprace claims each use their own sector checks. Rerun `python -B Rounds/VerifySpillway.py` when changing the course.
