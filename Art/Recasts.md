# Recast models

[Player guide](../Arcanum.md) · [Canticles](Canticles.md)

The eight props in Recasts.blend share their geometry with the recast_*.tri files. The gallery shows a wire corona, a braided flame, a frost blade, a spirit mask with a separate jaw, a spray of water, a crescent, a rooted seed turret and a flying mirror. Open frame 21 in Blender 5.3 to see them together. The timeline marks the wall, pounce and mirror beats.

RecastForge.py generates closed surfaces in centimeters facing along positive X. RecastStage.py assembles them under school collections with animated transforms and a two-second loop. Each school has its own enamel and luminous inlays. The game builds at most seven parts per slot, with collision and shadows disabled. SpellRecast.cpp places the parts during combat and hides meshes that would enter the lens. Damage uses fixed deadlines, independent of visibility and render rate.

```powershell
python -B Art/RecastForge.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/RecastStage.py -- --preview
```

The optional preview goes to Saved/QACompanions13/Recasts.png.

## Verification

`Flux.Arcanum.Recasts` covers the mastery gate, dry press, double payment, loadout changes and 192 combinations of school, upgrade and frame rate. `-FluxTrial -FluxRecasts -RenderOffscreen -NoGamepad -FluxShots` exercises all eight follow-ups, checks actual hits, payment, pause, blockers and cleanup, and replays both controller casts during a Canticle. Inspect RecastReady.png, RecastBook.png and RecastPair.png for the two compact prompts and spellbook row. The fixture uses a transient character.
