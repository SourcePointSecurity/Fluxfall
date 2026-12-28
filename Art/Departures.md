# Departures gallery

Six 960 × 384 RGB cards for the PvE menu. The central 940 × 384 pixels are safe at the intended 2.45 wide crop. Each plate is a staged illustration using the exported game meshes. Camera framing, background geometry and highlights belong to these illustrations.

| File in Content/Portraits | Scene |
|---|---|
| Departure1.png | The Relay express crosses a clockwork canal at sunset. Actual Relay cars, Cistern clocks, rails and tower facades, Railhead garden beacons. |
| Departure3.png | Nacre displays the twin attacks inside the Salt Cathedral. The floor, central ring, flanking dishes, flags and pipes come from the Summit court. |
| Departure4.png | The Last Signal. A foreground brass receiver, real lantern room, cap, cog and floodlights, sailing cutters and a sweep over choppy water. |
| Departure7.png | Three Zenith captains in ward poses. Amber orbit, ice-green thurible and violet relay surround the exposed faces. |
| Departure8.png | Rank fan. Original struck copper, silver and gold badges with graduated rays and chevrons, ribbons and a velvet ground. |
| Departure9.png | Weapon bench. Northglass and Twinflash with a Halo Pearl setting, engraving punches and cartridge tray. |

## Rebuild

Copy the Art files with the consolidated Content/Models inventory. The script checks the project root before looking for optional staged development assets. DeparturePoses.json contains the exact four motion samples used from SummitSamples.z (33, frame 290) and ZenithTrace.z (roles 0–2, tier 0, frame 7). Transforms retain the game’s local coordinates. The pose data removes the need for a native replay or an installed Unreal engine.

From the directory containing Art and Content run the following with Blender 5.3.1 on PATH.

```powershell
$env:OPENBLAS_NUM_THREADS=1
$env:OMP_NUM_THREADS=1
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/Departures.py -- --proof
python -B Art/DepartureCheck.py --proof
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/Departures.py
python -B Art/DepartureCheck.py
```

The proof build creates Draft*.png beside Art. The final build replaces only the six owned portrait files. Add `-- --blend 4` to the final Blender command to generate the fourth card alone and save its editable scene in Art. Keep scene files outside packaged content. Light transport uses Cycles CPU, one worker, 24 samples, fixed seeds, denoise and a soft lamp compositor. Different Blender or denoiser versions can shift pixels.

DepartureCheck.py uses Pillow with system Python. It checks file encoding, resolution and a lower bound on luminance variation at the smaller crop, then writes a paired proof sheet beside Art. It does not change the source images or assert game UI visibility. Cards 2, 5 and 6 are authored separately.
