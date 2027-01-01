# Armature Works

The second page of the [melee locker](../Edges.md) adds twelve tool families and 144 playable weapons. The [third page](ArmatureTide.md) adds six more families. IDs 144–287 extend the original catalog. Each family starts with one free weapon. The other eleven styles use the same drop gates as the first page, from level 3 to level 1,000. Existing quantities, equipped IDs, tempering, skills, experience, techniques and input layouts stay in their original slots.

## Find and play

Press **LT + D-pad left** or keyboard **B** to open melee. **Page Down** and **Page Up** change pages and keep the selected column. Columns seven through twelve skip the shorter third page. The button beside the technique selector does the same. **Q / E** and the controller shoulders step continuously through all 30 families. **Y** opens skills. **RT / F** opens techniques. **U** or a click on the portrait opens physical inspection. **Escape** backs out without fitting the highlighted item.

Land three ordinary strikes to fill Drive. Press the attack button again to commit the chosen technique. Covering the target denies the hit and preserves the charge. The right-hand technique creates a second event at the contact point. Each enemy can take that delayed damage only once per cast. A missed follow-up earns no additional mastery. The impact, travel and recovery times use gameplay clocks, including when camera motion or flashes are reduced.

| Permanent IDs | Weapon and action | Left technique | Right technique |
| --- | --- | --- | --- |
| 144–155 | Gale fan unfolds five, seven or nine leaves | Wind wall shortens hero recovery with extra hits | Squall gate spreads two chilling fronts |
| 156–167 | Seam shears pivot about one pin | Hem strike punishes wounded targets | Sail tear crosses two blades after 0.4 seconds |
| 168–179 | Keel auger spins a helix and counter-rotating collar | Core sample cuts through armor | Keel chase bores onward for 3.7 metres |
| 180–191 | Anchor flail pulls a weight through a chain of rigid links | Dragged moon staggers nearby enemies | Deep mooring launches a falling weight |
| 192–203 | Rift tonfa swings its counterweight around the elbow | Turnstile readies a dodge on two hits | Slip lock circles the first contact |
| 204–215 | Coral saw spins paired toothed discs | Reef run shortens Heal recovery | Rasp tide sends two cutters outward and back |
| 216–227 | Spire trident slides its shaft and spreads three tines | Three towers primes gunfire on a flanking hit to both sides | Breaker crown sends three diverging prongs |
| 228–239 | Iron claw closes three jointed fingers | Black hook rewards close hits with Haste | Shadow pounce bites the marked enemy again if visible |
| 240–251 | Bell staff swings the clapper and strikers | Great peal shields the player and shortens Nova recovery | Echo draught sends an expanding ring |
| 252–263 | Star pick springs open its stone splitters | Star fault gives the first hit additional critical chance | Furnace fall drops a mass beneath the actual ceiling |
| 264–275 | Pearl vise drives opposed jaws on a lead screw | Clampdown pins one opponent and advances reload | Pressure vault closes on foes still inside after 0.72 seconds |
| 276–287 | Compass rapier twists its guard into a thrust | Compass needle primes gunfire at long reach | Cardinal cut crosses two perpendicular lanes |

Every one of the 120 classes matches one family on this page. Each family serves ten classes. The six families on page three each match twenty classes. The ordinary three-branch skill tree and seven technique choices are independent for every family. A class can use any weapon.

## Collision and motion

The display uses camera-relative procedural meshes. The glove and wrist follow the same grip as the rigid links. The camera layer inherits the gun’s first-person setting. Epic describes its field of view and depth behavior in [First Person Rendering](https://dev.epicgames.com/documentation/en-us/unreal-engine/first-person-rendering).

Ordinary contact uses an Unreal shape trace with a head radius from 2.5 to 9 cm. Delayed cuts sweep short segments at 72 Hz, clipping the path at the first world blocker or squad panel. The airborne weight follows world gravity. The falling mass samples ceiling clearance and recalculates flight time. The target must remain visible from the player and the reached area to take damage. Epic explains the underlying sphere sweep and blocking behavior in [Traces Overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/traces-in-unreal-engine---overview).

The local striking socket crosses the reticle at 42% of an ordinary swing and 58% of a heavy swing. Contact drives the rebound after that instant. The first-person presentation has no collision body that could move the player or push scenery. Game traces use world coordinates and retain the same reach at all motion settings.

## Art source

Open **ArmatureWorks.blend** in Blender 5.3. Each named scene contains the matched glove and cuff, a body, two to nine independently animated parts, two cameras and a lighting setup. Frame 1 shows the inventory pose. Frames 2–61, 62–121, 122–181 and 182–241 show the opening cut, return, heavy finish and technique at 60 samples per second. The three packed 2048 × 2048 tooling maps are Knot, Flint and Wing. They share the Atelier surface library. The runtime samples the corresponding BC7 texture through the Workshop material. The locker uses transparent 720 × 360 renders and a separate 1024 × 3072 atlas of 48 technique symbols.

The 144 complete inspection assemblies match the 144 playable bodies and 561 individual links. The assets contain 1,223,628 triangles before counting gloves or duplicating the combined inspection forms. The four short effects for each family are light and heavy movement followed by light and heavy contact. The PCM bank uses mono 48 kHz audio and occupies 1,114,880 bytes.

## Reproduction and checks

Run from the project root with the project’s Python art dependencies, Visual Studio 2022 Build Tools and Blender on the command path. The first command regenerates native pose samples in Saved/ArmatureChecks. The remaining commands verify the installed sources and assets.

```powershell
.\Art\ArmatureProbe.cmd
python -B Art/ArmatureDesign.py
python -B Art/ArmatureForge.py
python -B Art/ArmatureFit.py
python -B Art/ArmatureFit.py --portraits
python -B Art/ArmatureVoices.py
python -B Art/EdgeArts.py --check
blender --background Art/ArmatureWorks.blend --disable-autoexec --python Art/ArmatureStudio.py -- --check
```

To rebuild deliberately, regenerate the measurement tables before compiling the pose exporter. Finish the mesh export before creating the Blender scenes.

```powershell
python -B Art/ArmatureDesign.py --write
.\Art\ArmatureProbe.cmd
python -B Art/ArmatureForge.py --write
python -B Art/ArmatureVoices.py --write
python -B Art/EdgeArts.py
blender --background --factory-startup --disable-autoexec --python Art/ArmatureStudio.py
blender --background Art/ArmatureWorks.blend --disable-autoexec --python Art/ArmatureStudio.py -- --existing --cards --spp=16
```

The portable probe covers 8,690,510 checks including every variation’s skill caps and contact socket. The fit pass compares the full models with 134,640 moving-link samples. Blender’s reopen check examines 239,313 transforms. Use **Flux.Arsenal.Armature.Locker** and **Flux.Arsenal.Armature.Poses** for native migration, equipment, file and pose coverage.

For the opt-in gameplay test, launch a development game with `-FluxTrial -RenderOffscreen -NoGamepad -FluxArmature`. The trial only proceeds on a transient profile. It browses both banks and the turntable, then attacks in all 144 styles, using both techniques and a real blocking surface for each family. Use `-ArmatureStart=15 -ArmatureTake=1` to isolate the anchor flail. Add `-FluxShots` for menu and family views or combine with `-ArmatureAllViews` for a frame of every equipped item. Use `-ClassicArmature` to exercise the untiled finish fallback.
