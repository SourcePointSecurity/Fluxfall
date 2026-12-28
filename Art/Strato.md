# Strato

The floor is a continuous eight-metre sample across adjoining deck panels. An orbital maintenance crew marks its hand wheels with vent cuts. A foundry has slotted drains, heat damage and studs. On the glacier the snow is compressed by paired tire tracks. A garden district uses octagonal stone and flower seals.

## Files and rebuild

- Run `python -B Art/Strato.py --verify` to measure both wrapped edges of each 2048-square packed tile. Omit `--verify` to regenerate the source TGAs with NumPy. Their colour is data. R and G encode height slopes, B is roughness and A is the weathering mask.
- Run Blender in background mode with `--factory-startup -P Art/StratoStudio.py -- --render`. Pass `--verify` in place of `--render` to check the saved boards, material links and relative image paths without rewriting the project. Render mode saves the four studio boards in `Art/Strato.blend`, reloads the project, verifies the images and renders `Art/StratoBoards.png` with Cycles on CPU. The plates are material samples and use neutral lighting.
- `Art/StratoGraph.py` is an Unreal 5.9 PythonScript commandlet for an empty authoring project. Keep the script in Art beside the four .tga files. Enable Python and Editor Scripting Utilities. Pass `-AllowCommandletRendering -RenderOffscreen -dx12 -sm6 -ini:Engine:[ConsoleVariables]:Editor.AsyncTextureCompilation=0`. The builder refuses to overwrite an existing master. `Art/StratoView.py` loads the saved graph, validates linear BC7, instancing, parameters and output wires, then reports the compiled statistics on the selected platform.
- Copy the five .uasset files from Content/Finish into the corresponding destination after validation. The runtime builds no textures. Deck and Panel share the existing material cache. One map is bound by region. World-space projection follows geometry, including inclined ramps. Vertical sides fade to the cladding pigment. No displacement affects movement or collision.
- Pass `-ClassicStrato` to compare the former floor material. The older `-ClassicLighting` path also bypasses the new material. Missing art uses the previous sheet metal.

## In-engine comparison

`-FluxTrial -FluxStrata -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60` opens an isolated Expedition fixture, signs the route through controller input, rebuilds its first four sectors and checks each material and collision setup. Add `-FluxShots` to save entry, detail and strafe frames. Repeat with `-ClassicStrato` for the same views and geometry counts. These interior surfaces do not change expedition generation or save data.
