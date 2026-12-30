# Fluxfall 1.2.1 art, gear and summons

## Inspect equipment

| Screen | Open | Preview |
| --- | --- | --- |
| Armory | Select a row. Click the gun image or press Z. On a pad, use LT for finishes and X for the showroom. | Browse the current filter with LB and RB or Q and E. Up and down skip a page. |
| Finishes | Select a coat and press X or Z. | Inspect the chosen paint on the fitted gun, including a coat you have yet to earn. Back restores the draft. |
| Melee locker | Select a weapon. Press LT or U, or click the portrait. | LB and RB browse all 96 variants. Up and down change families and retain the position in the list. |
| Armor | Crew → L3 or O → R3 or I | Browse plates with LB and RB. LT or U compares the equipped plate when you own one. |
| Outfits | Y or C from armor inspection | Use LB and RB, Q and E, the mouse wheel, or the swatches. A or Enter equips the selected outfit when the save is writable. |

In the gun and melee showroom, use the right stick, WASD or a mouse drag to turn the equipment. X or Z zooms. R3 or R resets. Y or C swaps between the selected item and the equipped one. RT or P opens a family action clip. A or Enter highlights the item on its source screen. B or Escape cancels. Equipping, crafting and buying still happen on the source screen.

The action clip names the example on screen. Variants can differ in finish, stats or tuning. A or Space pauses and resumes. Use the left and right D-pad buttons to step through the action. X or R starts again. B or Escape returns to the same item and viewing angle. Turning on reduced motion starts each demonstration paused.

In the fitting room, use the right stick, arrows or a drag to rotate. X or Z zooms. Armor and outfit browsing never spends Alloy. The outfit button changes only that operator's appearance in the current slot. The range, practice and read-only profiles allow previews. New and legacy slots start with the original issue colors. Turning off motion disables idle rotation.

## Art sources

| Files | Role |
| --- | --- |
| Art/CallingMarks.py, .svg | 23 class emblems, in the order of the native class table |
| Art/CallingPins.py, CallingPinsStudio.py, CallingPins.blend | Enamel podium pins and three grades of rank bars |
| Art/CallingGlyphs.py, .svg | 69 original branch emblems from Rounds/CallingArts.tsv, in class × 3 + branch order |
| Art/CastActions.py, .svg | 21 follow-up badges in EAction order. An ivory reverse arrow marks cooldown reductions. The first cell and final two cells are blank. |
| Art/CallingGlyphRelief.py, CallingGlyphStudio.py, CallingGlyphs.blend | 69 reliefs and 18 linked, independently turning aperture mechanisms |
| Art/CallingActors.py, CallingActors.blend | Eight articulated allies with two detail levels. A spectral trio, sentry, lynx, winged medic, marionette and kestrel share 69 mechanical joints across 138 parts. |
| Art/WardrobeTiles.py, WardrobeMaterial.py | Six tileable 1024 × 1024 packs of tangent normal, pigment and foil detail. The shader combines a pack with the existing 4096 × 4096 lacquer map. |

The editable SVG atlases use 128-unit cells. The runtime RGBA atlases under Content/Portraits use 256-pixel cells, in grids of 6 × 4 for classes and 9 × 8 for powers. Models under Content/Models are in centimeters. Position a cast relief with its normal facing the reader. At unit size the rotating aperture measures 48 cm across. Only mounted active plates have an emissive instance. No cast part has collision or navigation.

## Regeneration

Use Python 3 with NumPy, OpenCV, Pillow and Shapely 2.1 or newer. Run these scripts from the project root. The three Blender scripts are for Blender 5.3 background mode with a factory startup. The fixed paths below write into Art, Content and Saved/Release13/Insignia.

```powershell
python -B Art/CallingMarks.py --pins
python -B Art/CallingPins.py
blender --background --factory-startup --python-exit-code 1 --python Art/CallingPinsStudio.py
python -B Art/CallingGlyphs.py
python -B Art/CastActions.py
python -B Art/CallingGlyphRelief.py
blender --background --factory-startup --python-exit-code 1 --python Art/CallingGlyphStudio.py
blender --background --factory-startup --python-exit-code 1 --python Art/CallingActors.py
python -B Art/WardrobeTiles.py
```

The six Unreal textures and M_Wardrobe are already baked in Content/Finish. WardrobeMaterial.py is the one-time Unreal Python commandlet source for a fresh project with T_Lacquer installed. It checks for an existing master before writing. Run with commandlet rendering enabled and an offscreen renderer.

## Checks

```powershell
python -B Art/CallingMarks.py --check
python -B Art/CallingPins.py --check
python -B Art/CallingGlyphs.py --check
python -B Art/CastActions.py --check
python -B Art/OculusQA.py
blender --background --factory-startup --threads 2 --python-exit-code 1 --python Art/OculusContact.py
blender --background --factory-startup --threads 2 --python-exit-code 1 --python Art/WorkshopContact.py
python -B Art/CallingGlyphRelief.py --check
python -B Art/CallingActorsCheck.py
python -B Art/WardrobeTiles.py --check
```

Rounds/CallingActorProbe.cpp and Rounds/WardrobeProbe.cpp are standalone C++17 tests with Source/Flux on the include path. Verify.ps1 registers AlliesCheck, GlyphsCheck, GearStudioCheck, MedalsCheck, TailorCheck, OutfitsCheck and GunsmithStudioCheck as rendered tests. The gear replay checks simulated gamepad events, mouse clicks at a simulated ultrawide resolution, the entire arsenal, reduced motion, collision, restored ammo and a byte comparison of the transient save. The isolated tests run with the physical gamepad disabled.

The wardrobe supports the existing low-detail surface switches. The diagnostic switches -ClassicWardrobe and -ClassicInsignia isolate the relief shader or the podium pin respectively.

## Family demonstrations

GearFootage.cpp runs in a development editor process with a transient loan profile. It shares one arena across the selected takes. GearRehearsal.h controls timing, shot patterns, strafe, target positions and the sample shown in each clip. Gun models use indices 0 through 66. Melee families use 67 through 74. The director requires recorded hits and checks that the parked profile is byte-for-byte unchanged. Rounds/GearRehearsalProbe.cpp tests the schedule at five frame rates with the same C++17 setup as the other probes.

Use the isolated trial launcher with its own user directory. Add `-FluxTrial -FluxFootage -FluxGearFilm -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=36 -ResX=640 -ResY=360`. Optional `-FluxFirst=65 -FluxTake=10` selects the final two guns and eight melee families. Each numbered file in Saved/Reels should contain 72 JPEG frames at 18 fps. Check both the per-file `Footage PASS` messages and the final `GearFootage complete PASS` line before promoting the reels.

## Wildlife

| Encounter | Visual cue | Art load |
| --- | --- | --- |
| Needlewing | Thin turquoise wings fold at the outer hinges. The pair of bright forward lenses and the stinger move independently. | 11 joints, 4,888 near and 1,548 distant triangles |
| Coal Skitter | A low armored shell crouches before launch. The six feet lift in alternating tripods and tuck during a pounce. | 14 joints, 6,756 near and 2,088 distant triangles |
| Thunder Kite | The broad wings carry false eyes and trailing fins. Two pivoting bomb racks open beside the ventral gun. | 13 joints, 8,452 near and 2,752 distant triangles |

Each species has four shell palettes. All four share the same warning light color. Enemy hit tests use the animated eyes and wing hinges. The emitter follows the stinger or acid gland through recoil. The two levels of detail use identical joint pivots and preserve all key light sources.

Art/Wildsignal.py builds the original Blender file and the 76 runtime meshes. The source contains editable near and far collections with 90 frames of poses generated by the runtime motion solver. The parent actor supplies movement, heading, scale and elevation during flight and jumps. Each mesh is local to its anatomical joint.

Build Rounds/WildsignalProbe.cpp with C++17 and Source/Flux on the include path. Run the resulting executable with Saved/Release13/Insignia/Wildsignal.tsv as its argument. Then run these commands from the project root.

~~~powershell
blender --background --factory-startup --threads 3 --python-exit-code 1 --python Art/Wildsignal.py
python -B Art/WildsignalCheck.py --pose Saved/Release13/Insignia/Wildsignal.tsv
blender --background Art/Wildsignal.blend --threads 3 --python-exit-code 1 --python Art/WildsignalStudio.py
~~~

The last command creates an optional Cycles preview in Saved/Release13/Insignia. Art/WildsignalContacts.py opens the same source with two CPU threads and renders odd-numbered frames 1 through 89 to the offline field guide at 720 × 450. Use Art/WildsignalCheck.py --contacts to verify all 135 WebP frames. The source mesh and its Blender file remain unchanged. The Unreal test Flux.Art.Wildsignal checks optical and muzzle alignment at both detail levels and compares the portable solver with Unreal transforms. The live encounter test calls Wildsignal::Inspect to check collision, attachment, level of detail, signal materials and moving sockets.

Art/HighwaterSound.py generates the wildlife sound kit. Audio IDs 1417 through 1431 are triplets ordered by species, from Needlewing through Rimclaw. Each triplet plays an approach, a warning and a release. IDs 1432 and 1433 cover walker transformations. Use the runtime helpers FluxAcoustic::Fauna and FluxAcoustic::Morph when adding a gameplay call. The following checks are read-only.

~~~powershell
python -B Rounds/CheckCues.py
python -B Art/HighwaterSound.py --verify
~~~

The mix check includes a fast automatic weapon, movement, impacts, a shield, a pet and 16 overlapping enemy kits. It measures a mono sum before distance attenuation. SoundMixCheck exercises the audio device with all 17 hostile cues as spatial effects.

## Class film direction

Full-length signature takes use a transient loan kit. SignatureCuts.h defines each shooting position, lateral sweep, aimed burst and close combat sequence. VocationPowerTrial.cpp pairs the starter weapon with a class-specific surface finish and operator badge. Fighter, Berserker, Monk and Duelist demonstrate their own melee family. The Arcanist and Sorcerer use two actual spell slots in sequence. For abilities with a delayed finisher the range continues simulating at normal speed. The recording cuts across the wait to show the release.

Use the isolated trial launcher with the usual footage flags and add -FluxPowers -FluxFullCast. By default -FluxFirst and -FluxTake address the stable class IDs. Adding -FluxCombatCuts chooses the 20-entry alternate sequence in SignatureCuts.h. In this mode those indices refer to positions in that sequence. The controller camera stays independent from the camera filming summoned allies, so framing a summon cannot rotate its formation.

Rounds/SignatureCutsProbe.cpp sweeps the schedule at five frame rates and five duration scales. Rounds/ReelSpotCheck.py verifies contact metadata and samples at most one frame in eight, including the frame reached with RB or V. Run it with --extra to include individual skill and enemy demonstrations. During recording use --partial and a --folder or --keys subset.

