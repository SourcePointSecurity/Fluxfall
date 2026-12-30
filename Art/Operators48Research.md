# Operator art and implementation notes

## Asset contract

The roster adds 26 identities at save indices 22 to 47. Each has a torso, head, six arm links, two shoulder mechanisms, one held device, a pelvis, six leg links, a separate stand, a weapon pin and an armor fitting badge. All 546 files use the same centimeter coordinates and winding as the game loader. The artist palette separates illuminated inserts, skin and enameled armor so the wardrobe can change the armor independently.

The Blender source and the game share a hierarchy of rigid parts. Frames 1–80 show the display stance, 81–104 the run and 105–144 the discharge. Local quaternion poses preserve the length of the limb segments during the transition. The two-link leg solver closes on the floor in each supporting stride. During an airborne gesture the title keeps its stand in the same world pose and moves the figure independently. Blender exposes the transforms and quaternion channels on its [object API](https://docs.blender.org/api/current/bpy.types.Object.html).

The 4096 × 4096 weave packs tangent-space offsets, finish variation and wear. The six 2048 × 2048 outfit maps pack tangent-space offsets, printed pigment and foil coverage. All seven textures are linear BC7. The game binds them on existing M_Lacquer and M_Wardrobe instances. Epic explains the linear sampling of packed channels in [Using Texture Masks](https://dev.epicgames.com/documentation/unreal-engine/using-texture-masks-in-unreal-engine).

Each power snapshots rank choices at activation. Charge and pulse times depend on elapsed time. A hitch can cross several deadlines, and each pulse uses a fresh bounded list of weak actor identities. Ordinary ground displacements require a successful terrain check and a free capsule sweep for every step. Sight tests include the game's directional barriers. The preview meshes themselves have collision disabled, so swapping the visible loadout cannot change the firing lane. The separation uses Unreal's [procedural mesh section API](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ProceduralMeshComponent/UProceduralMeshComponent/CreateMeshSection/2?application_version=5.5) and [world sweeps](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/Engine/UWorld/SweepTestByChannel?application_version=5.5).

## Reproduce the art

Run these commands from the project root with Python, NumPy, Pillow, SciPy, OpenCV, Blender 5.3 and a C++20 compiler. The standalone studies use the project's existing toolchain discovery in `Rounds/VerifyMotion.py`. Blender runs in background mode with automatic execution disabled. The [Blender command-line manual](https://docs.blender.org/manual/en/5.1/advanced/command_line/arguments.html) describes the options.

1. `Operators48.blend` includes the 4K weave used by the models and six 2K outfit maps for further material work. To regenerate all seven TGA sources for a fresh build or an Unreal import, run `python -B Art/OperatorWeave.py`. Run it again with `--verify` for a byte-level comparison. The packaged game uses imported textures and needs no TGA files.
2. Run `python -B Art/OperatorRigCheck.py --pose` to produce the shared motion keys. Rebuild meshes and the scene with `blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python Art/Operators48Foundry.py -- --board`. Add `--heads` for the individual studio views.
3. Run `blender --background --disable-autoexec Art/Operators48.blend --python-exit-code 1 --python Art/OperatorPortrait.py --` for 26 transparent 1120 × 1280 portraits. Pass one pilot name after the separator to render only that portrait. Use `--full` for separate full-figure proofs.
4. Run the Unreal PythonScript commandlet on `Art/OperatorBake.py` after the base lacquer and wardrobe materials exist. Existing assets are checked and preserved.
5. Run `python -B Art/OperatorSounds.py --verify` for the 78 original 48 kHz mono mechanical effects. Omit the flag to regenerate them. Use `--preview` to create an isolated audition file.

## Verify

- `python -B Art/OperatorStudy.py` compiles the card, progression and attack rules and checks 56,862 expanded rank and style combinations, 936 rank changes, 1,728 path selections, 4,032 unlock scenarios and 52 distinct follow-ups.
- `python -B Art/OperatorRigCheck.py --art` checks geometry, skin masks, lit connections, distinct pins, all portraits, 23,400 poses and 48,672 transitional frames.
- `python -B Art/OperatorFrameStudy.py` projects animated hulls at two aspect ratios and multiple yaw angles. It checks the safe area in the 1280 × 720 design space at standard zoom. Intentional close-up crops are excluded.
- The Unreal automation group `Flux.Operators48` checks save migration, isolated presets, corrupt rows, 546 loader bindings and live joint transforms. The development trial `-FluxTrial -FluxOperators48 -RenderOffscreen -NoGamepad -UseFixedTimeStep -FPS=60` checks controller and pointer transitions, resident texture metadata, material bindings on upper and lower meshes, power activation, guards, wall blocking, interrupted casts and both path actions. Add `-FluxShots` for selected deck views.
- The filming pass uses `-FluxTrial -FluxPilotFootage -FluxFootage -FluxPilotFrom=22 -FluxPilotTo=47` with the same render and fixed-step flags. It captures 84 frames at 18 frames per second per operator. The pass requires live damage and completed attacks, and a successful intercept on each of the three guards.
