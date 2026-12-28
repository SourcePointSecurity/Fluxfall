# Slipstream airframes

Four authored rig families for the original Wisp (3), Reaper (4), Hornet (8) and Wasp (20). The Blender file carries neutral, locomotion, warning, release, flinch and stun keys sampled from the C++ solver. Open the Near, Mid and Far collections separately. SlipstreamHero.png is a two-thread Cycles study. SlipstreamBoard.png shows sampled poses with constant signal colors. SlipstreamRead.png includes the original static models in its third row.

## Runtime

The Sightline lifecycle owns 12 near or five medium/distant parts per actor, including the same four persistent limb references. The near rig separates lower struts, fan casings, recoiling weapons and tracking heads. Distant housings, weapon barrels and heads merge with the body, while impellers and suspension remain active. Reaper uses the shared two-link foot contact solution and separate scythe timing. Operators use the original gameplay lift, phase, attack and target equations. Static meshes are loaded only on bind and tier change. Missing model tiers fall through to the next tier, then the previous rig.

| Model | Near triangles / sections | Medium | Far |
| --- | --- | --- | --- |
| Wisp | 7076 / 45 | 2014 / 15 | 784 / 11 |
| Reaper | 5316 / 43 | 1252 / 17 | 698 / 11 |
| Hornet | 6784 / 47 | 2120 / 15 | 808 / 11 |
| Wasp | 5776 / 47 | 1744 / 15 | 792 / 11 |

At the shared cap of four near, seven medium and seven distant, independent maxima across these four new types are 48,800 triangles and 384 sections in 118 components. Actual GPU draw costs depend on culling, shadow passes and rendering settings. Raw red lamp tags use the existing emissive cutoff. The runtime recolors the tracking emitters with their authored tint and warning envelope.

## Reproduction

Run from Art. The Windows probe uses VS 2022 Build Tools. Its compressed output is included, so the separate probe is only required after solver edits. Blender 5.3.1 uses the actual sampled joints. The portable checks and reference boards require Python with NumPy and Pillow.

```
SlipstreamProbe.cmd
blender -b --factory-startup -t 1 --python-exit-code 1 -P SlipstreamStudio.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P SlipstreamVerify.py
python -B SlipstreamQA.py
python -B SlipstreamStudy.py all
python -B SlipstreamBoard.py
blender -b --factory-startup -t 2 --python-exit-code 1 -P SlipstreamHero.py
```

The W4/WX kinematic probe passed 241,800 sampled poses with peak optical reference offset 25.466 cm inside the existing 28 cm critical sphere. Reloading Blender verified 13,200 joint frames, 52 serialized meshes and 26,008 unique triangles. Sweeps of both fans against airframe and containment geometry passed at all three tiers. The portable test estimates emitter area from four barycentric samples per projected triangle across 336 views. Worst visible area was about 105 cm². The checks do not cover every possible limb contact or postprocessing configuration.

For the developer trial use -FluxTrial -FluxSlipstream -RenderOffscreen -FluxShots and repeat with -LegacySlipstream to force the four older families. Captures use Slip or SlipOld followed by Wisp, Reaper, Hornet, Wasp, Middle, Long, Wind, Strike, Hurt, Stun, Crowd. The trial checks bindings, emission, eye alignment, tier changes, budget and deterministic pose moments. It does not fire projectiles. Unreal execution belongs to integration QA.
