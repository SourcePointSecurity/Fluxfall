# Horizon plaza workshop

The four kits use the same insertion sockets. Orbital uses a ceramic spindle with an eccentric armillary. Foundry has copper compressors and split exhausts. Glacier pairs safety orange straps and a faceted sled with ice fins. Ward uses a tension bow and an open seed crown. Each pylon has its own seal. The small markings sit on equipment, leaving the existing runway wayfinding marks easy to pick out.

## Inspect

Open Horizon.blend in Blender 5.3.1. The Floe collection starts active. In the Outliner enable only one climate at a time using the viewport and render toggles. The delivery groups contain both sides reimported from the game triangles. The hidden master groups store the positive side as editable solids before hidden-surface pruning and shaft extension. The game mounts are for fit checks. They approximate the backing shapes that the runtime already provides and include a studio ground. Keep them out of the exported model files.

HorizonOrbit.png, HorizonForge.png, HorizonFloe.png and HorizonBower.png show the assemblies at 94 degrees and eye height 166 cm. HorizonFit.png shows a Glacier closeup. These are CPU studio renders with simple lighting and some representative structures. The hero sky, other buildings, player weapon, game lighting, texture and HUD belong to the game. Blender faces negative X for the approaching view. The runtime flips X, mirrors the paired sides and adjusts triangle winding.

## Revise

Horizon.py is the design source. Adjust the geometry functions, palettes and markings there to preserve changes on regeneration. HorizonForms.py contains local solid routines. HorizonCompanions.py builds support references and removes buried faces. Dimensions are centimetres. The generator writes to Content/Models next to the Art directory. Use a working copy because regeneration replaces the Horizon files. Manual edits to the saved .blend are useful for studies but must be reflected in the generator before rebuilding the game assets.

Run from the directory containing Art, Content and Source. Substitute your own Blender executable path as needed.

    blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/HorizonStudio.py -- full
    blender -b Art/Horizon.blend -t 2 --python-exit-code 1 -P Art/HorizonReopen.py -- --fit
    python -B Art/HorizonQA.py

For export alone run python -B Art/Horizon.py. If face totals change, refresh Source/Flux/HorizonCounts.inl before running the checks. In the staging workshop Stage.py does this and recreates a candidate patch from the frozen Pilot files. On a later game branch update only the counts and review contact and culling limits against that branch. Reopen checks both sides against text mesh vertices, materials and winding. HorizonPlanes.py and HorizonContacts.py support offline checks for coplanar paint and proximity to the original fixtures.

Each mesh row contains three sRGB bytes then three XYZ positions. R255 marks luminous trim. FF63EC is the reserved authoring code for 5EEAFF ice blue. The loader converts to linear vertex color with alpha 7 on floor paint, 114 on emitters and 27 or 18 on the other surfaces according to upward orientation. M_Galleria uses the alpha as emission strength. UV0 projects each final world face onto its tangent and bitangent at one repeat per 150 cm. Keep thin stamp features on supported faces, protect the existing luminous bands and test the gate against all three heights.

HorizonScreen.csv reports projected offsets in pixels from the 1280 by 720 frame center. Positive horizontal offsets measure one side, mirrored for the other. The focus is the initial forward view. At 94 degrees the nearest projected upright or cover detail begins 153.3 px from center, and tread detail begins 52.4 px away. At 110 degrees these margins are 115.1 and 39.4 px. This simple probe does not simulate camera movement.

