# Canticle models and elemental reactions

[Player guide](../Arcanum.md)

Open Canticles.blend in Blender 5.3 for eight assemblies and their animation studies. Frame 16 is the gallery view. The timeline marks the first Starling salvo, Noon Lance, Iron Comet and Winter Crown. The hawk has independently animated wings rooted at the shoulder. A shared palette supplies enamel, metal, pale porcelain and emissive accents. The game uses ten triangle files in centimeters. Runtime transforms and timing come from CanticleArt.cpp and CanticleRules.h, so the motions can follow live targets, cover and mastery ranks.

To regenerate the model library and the separate gallery from the project root, use the following commands.

```
python -B Art/CanticleArt.py
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/CanticleStudio.py
```

## Counterpoint

CounterpointMaterial.py creates /Game/Finish/M_Counterpoint in an empty Unreal 5.9 project with the PythonScriptPlugin and EditorScriptingUtilities enabled. Run it using the PythonScript commandlet. The script declines to replace an existing material. Copy the saved material into Content/Finish for the game cook. It needs no textures, material functions or blueprint references.

The material is unlit, additive and two-sided. Counterpoint.cpp supplies UV0 for local disk position, UV1 for age and intensity, UV2 for the school and visible half, UV3 for animation and distance filtering, and vertex color for the normalized linear tint. Each reaction draws the opening school on the left and the finishing school on the right. The central cut leaves the reticle clear. Primed targets have a draining outer ring.

Only one mesh section is updated. Four visible timers and six simultaneous bursts fit in 16 quads. At most two bursts can come from ammunition. Spell reactions can displace ammunition effects. Both blockers and projected shields are checked before drawing, and a paused game freezes the effect. The low-motion setting fixes the phase and reduces brightness. Zero flash intensity disables the overlay.

## Verification

`Flux.Arcanum.Canticles` covers ordering, timing, interruption, duplicate casts and mastery. The transient `-FluxTrial -FluxCanticles -RenderOffscreen -NoGamepad -FluxShots` fixture casts both spells and a power, exercises all eight finishes, checks the incoming-projectile guard and an opaque wall, returns to the title screen and replays the sequence with controller inputs. Inspect CanticlePrime.png for the lightning countdown and CanticlePlasma.png for the paired fire and lightning release. The solo practice fixture checks that entering the training space clears pending sequences.
