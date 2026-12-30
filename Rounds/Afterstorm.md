# Afterstorm guns and armor

[Player guide](../Afterstorm.md) · [Rendered examples](../Previews/Afterstorm.md)

After compiling FluxEditor, run `python -B Rounds/VerifyTogether.py --workers 1 --only AfterstormGunsCheck ArmorerCheck BrandsCheck BrandCharmCheck` from the project root. The editor fixtures use disposable profiles. Read the fresh per-case logs in `Saved/Verification` for failures.

Generate the Arsenal before the Workshop with `python -B Art/arsenal.py` and `python -B Art/workshop.py`. Run both Node suites, `node Art/arsenal_test.cjs` and `node Art/workshop_test.cjs`. Their estimates use live firing intervals and magazine boundaries. In-game hits can vary with cover, aim and conditional effects.
