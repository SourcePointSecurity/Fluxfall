# Fluxfall • Kerbworks

These inserts fit the existing procedural cover. The earlier Horizon kit keeps both blocks in front of the landing pad. Turn around to see the two brake shoes. Follow any through street to find the ribbed pressure doors, service vents and return duct. Inside a tram stop the firing bays have metal shutters, hot enamel tabs and serial plates below the original overhead lighting. The same tooling fits the wider offsets of market stalls. At short banks, the rails run below the vaulting stripe with anti-slip strips on the top nosing.

## Finding and editing a stamp

Open `Art/Kerbworks.blend`. The first collection contains eleven authoring meshes. The second holds the original cover dimensions as supporting jigs and reverse-side copies for inspection. The third lays these examples out for the orthographic camera. The two conduit views show a street baffle from its inner and outer faces.

Work on mesh vertices in Edit Mode. All dimensions are centimeters. Local X runs along the carrier, +Y faces the viewer and +Z points up. Preserve the display transforms, material slot order and mesh names. A tool represents one positive-facing placement. Runtime rotation supplies the opposite side. The ice restraint has only one placement to clear the original variable fracture angles. The editable source contains no game collision or trigger volumes.

| Tool | Contact and coverage |
| --- | --- |
| brake | Both wide faces and the two narrow ends, between existing lamp straps. The heel tread starts at Z114.69. |
| cargo | Bolt rails bridge the corrugations at Y108.5. Return plates sit over the uprights at X233.5. |
| drum | Three cassettes follow the curved pressure vessel on each side. The bright scanner remains continuous. |
| box | Paired industrial handles sit above open slats on a four-sided cargo case. |
| conduit | Recesses between five unmodified pilasters. The inner wall is at Y0 and rear at Y−143. Both returns are part of the stamp. |
| tray | Used on two opposing bays, inside and out. Market stretches X by 1.46 and raises the tread by 13 cm. |
| bank | The step lights and stripe occupy the clear middle band. Top paint is 1.9 to 3.4 mm above the deck. |
| strut | Intercoolers between illuminated couplings on the outer orbital stabilizer. |
| coil | Corner bus strips and insulating caps over each of seven steel ribs. |
| sled | A retaining plate and end guard placed outside the oblique ice rows. |
| desk | Transit kiosk receipts under the rows of lights and vents below the side marker. |

## Finish and topology

`Kerbworks.py` contains the procedural master. The generated local parts carry semantic color codes. Bare steel, rubber, screw heads, brass and oxidation occupy slots 0–7. Climate paint occupies 8–15. The renderer tints enamel with the final hull, stripe and deck palette from that district. Small marks remain reflective and muted under the existing `M_Galleria` material. Its world-space tangent projection repeats every 150 cm. The Blender study uses its own procedural roughness for judging relief under studio light.

Keep front polygons convex. The Python exporter triangulates each as a fan and reverses the second and third positions for the game. Open backs belong against the solid support. Keep the positive surface normal on the visible face. Upper paint on a tram door must stay above local Z100 on every vertex, as the counter variant raises just those faces.

## Rebuilding in a working copy

Back up hand edits. The generator rewrites the eleven `Content/Models/kerb_*.tri` files. The studio script replaces the Blender scene during a full run. Run from the project root in a working copy with Blender 5.3 and Python 3.10 or later. The portable scripts require only the Python standard library.

```text
python -B Art/Kerbworks.py
python -B Art/KerbworksQA.py --emit
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/KerbworksStudio.py -- before
blender -b Art/Kerbworks.blend -t 1 --python-exit-code 1 -P Art/KerbworksReopen.py
python -B Art/KerbworksQA.py
python -B Art/KerbworksNative.py
```

`--emit` writes the count, slot and bounds table at `Source/Flux/KerbworksBounds.inl`. The studio run saves a before sheet and a dressed sheet in Art. For a smaller proof, pass `-- draft` to the studio generator. Readback checks every authored local polygon fan against the game files. The portable native test needs a C++20 compiler and a source tree containing `FluxShapeData.h`. On Windows run it in a VS 2022 x64 tools prompt. It compiles the actual tokenizer and stamping loops against lightweight CPU substitutes for Unreal math and mesh arrays.

To try a hand-edited Blender variant, use `-- publish` on the readback script in a disposable copy. This replaces the local meshes and bounds from the source object geometry. Port successful changes back into the Python shapes before distribution. The strict procedural QA requires the procedural and published shapes to agree. Recheck the handoff screens and bounds before accepting larger relief or a changed vertex count. Keep slot ids stable across palettes.

