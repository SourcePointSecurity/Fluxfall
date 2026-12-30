# Optional Unity geometry bridge

Fluxfall gameplay runs in Unreal. The files here provide a Unity 6 editor importer for the Blender-generated ASCII triangle files under `Content/Models`. They cover geometry, face colors and local pivots. They do not transfer Unreal gameplay, saves, collision, controllers or pose animations.

## Importing a model

1. Copy both C# files in `Unity/Assets/Editor` into the `Assets/Editor` directory of a Unity project and allow scripts to compile. This registers an importer for the entire `.tri` extension. Use a separate project if another importer already owns it.
2. Copy selected Fluxfall `.tri` files into that project's Assets directory. A convenient first check is `reactor.tri`, a 1.6 m tall prop. For the weapon alone, choose a file ending in `_preview.tri`.
3. Drag an imported object into a scene. The importer creates a mesh, a renderer and a material per RGB group. It uses the active pipeline's default shader or the built-in Standard shader. Emission depends on shader support. Reimport after switching render pipelines.
4. To pose a multipart enemy, use `_body` as the parent. Place two `_leg` children at local (±0.17, 0, 0) meters and two `_arm` children at (±0.36, 0.53, 0). Mount any `_core` at (0, 0.45, 0.30). Grounded bodies start 0.85 m above the floor. For Eclipse only, mirror the negative-side wing with local scale (-1, 1, 1).
5. To animate an Eclipse gun, attach `_action` and `_mag` at identity to the first-person model. Slide the action toward negative local Z by 0.05 m for Vortex, 0.07 m for Breaker, 0.06 m for Needle or 0.03 m for Cyclone. Cyclone can also rotate around local Z.

## Validation

Run `Unity/TestReader.ps1` from PowerShell 7. The test compiles the standalone C# reader, parses every model, checks positive signed volume and checks the reactor's height in meters. It also checks the presence of 28 Eclipse exports and verifies the four new muzzle lengths along Unity Z. It passed for 184 files and 394,526 triangles, including three legacy parts. Unity was unavailable here, so editor compilation, material rendering and prefab creation remain unverified.

The importer follows [Unity's scripted importer workflow](https://docs.unity3d.com/6000.0/Documentation/Manual/ScriptedImporters.html). It maps the source coordinates (X,Y,Z) in centimeters to (Y,Z,X) in meters to match [Unity's axis convention](https://docs.unity3d.com/6000.0/Documentation/Manual/QuaternionAndEulerRotationsInUnity.html). It reverses the second and third points because the Unreal loader calculates normals from the third edge first. Unity determines the rendered side using [triangle winding](https://docs.unity3d.com/6000.0/Documentation/Manual/mesh-index-data.html).
