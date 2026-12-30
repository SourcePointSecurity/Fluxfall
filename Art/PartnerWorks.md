# Partner Works

Five articulated ceramic robots share the same joint samples in the Blender study and the game. Use Blender 5.3 to open `PartnerWorks.blend`. Keep the Stage collection visible and enable one species at a time. Each species has close and distance collections. The game uses centimetres, +X forward, +Y right and Z up. The camera compositor flips the rendered view to match the game convention.

| Slot | Partner | Mechanism | Close triangles | Distance triangles | Voice IDs |
| --- | --- | --- | ---: | ---: | --- |
| 6 | Rime | Frost cell, swept ears, cheek combs and spring-loaded paws | 15,520 | 3,098 | 1660–1663 |
| 7 | Brim | Twin gill fans, cooling vanes, webbed toes and a four-link coal tail | 18,592 | 3,652 | 1664–1667 |
| 8 | Fin | Three hinges per hydrofoil, curling cephalic horns and a luminous barb | 15,848 | 3,224 | 1668–1671 |
| 9 | Mica | Folding mantle, sliding scales, excavation claws and an axle roll | 22,922 | 3,524 | 1672–1675 |
| 10 | Lux | Two pairs of wings, feathered antennae, coiled siphon and a moon lamp | 20,090 | 4,468 | 1676–1679 |

## Motion study

The source holds 601 frames at 60 fps. The timeline includes a call, walk, run, ledge, turn, assist charge and release, promotion, spell link, reply and Bond Art. Check frame 361 for the start of the attack, 367 for Rime's jump or Mica's roll, and 562 for Bond Art release. Bond trim changes from bronze to gold at frame 241 and moon silver at 421. Both detail levels share the same curves and emitted light envelopes. The filmed walk is an example of the live solver's inputs. Gameplay drives the actual motion from distance, body bank, aim, terrain samples and ability state.

The ground rig reports the current planted heel positions to Weatherline. The escort uses Unreal visibility sweeps on the route and floor traces beneath the feet. A second swept box covers low obstacles between the legs and the nose or tail. Hovering partners recheck their full bank radius at their spring-driven altitude. If the final orientation would intersect an obstacle, the escort stows and seeks another legal pocket. These checks leave world physics and the aiming ray clear of the cosmetic body.

## Surface and files

The five 2048 × 2048 TGA masters contain sRGB albedo and linear engraving depth. `M_Partner` samples them on UV1, with wear on UV0 and print coverage on UV2. The binder shares one dynamic material instance per species. Clearcoat relief comes from the local height gradient. Unprinted metal uses the existing workshop surface. The small PNG proofs and 48 × 36 filtered swatch fields use the same source curves. The latter provide a vertex colour fallback for `-ClassicPartners` and reduced surface modes. Fixed and moving light tags remain #FFF0FF and #FF355C. The bond trim tag is #FEB668. Each new species also has a separate three-dimensional Bond Art sign.

`PartnerVoices.py` synthesizes four short mechanical calls per species in summon, preparation, release and promotion order. Each file is little-endian signed mono PCM at 48 kHz. Preview them with `--preview` to write `QA/Partner/PartnerVoices.wav`.

## Verify and rebuild

Run these read-only checks from the project root. Mesh and motion checks use NumPy and SciPy. Portrait validation also needs Pillow.

~~~powershell
python -B Art/PartnerLayout.py
python -B Art/PartnerPigments.py
python -B Art/PartnerPigments.py --masters
python -B Art/PartnerForge.py
python -B Art/PartnerVoices.py
python -B Art/PartnerCheck.py --portraits
blender --background -t 2 --disable-autoexec Art/PartnerWorks.blend --python-exit-code 1 --python Art/PartnerStudio.py -- --check
~~~

To regenerate, run the layout, pigment, mesh and voice commands with `--write`. The two pigment commands build the fallback and native masters separately. Run `Art\PartnerProbe.cmd` with the Visual Studio 2022 Build Tools installed to resample all poses from the runtime source. The Blender builder replaces the assembly book, so save hand edits in a separate file before running it.

~~~powershell
blender --background --factory-startup -t 2 --disable-autoexec --python-exit-code 1 --python Art/PartnerStudio.py -- --render
~~~

In a disposable Unreal project, run `PartnerMaterial.py` through the PythonScript commandlet alongside the five TGAs. The existing `/Game/Finish/T_Workshop` tile must be present. The commandlet preserves an existing parent. Package `M_Partner` and each `T_Partner_*` alongside the usual finish assets.

Use the isolated offscreen test profile and gamepad-disabled trial flags for gameplay verification. Add `-FluxRoost -FluxPartnerStudio` for 45 pose and material views, or `-FluxPetEscort -FluxPartnerView` for the five deployed companions, obstacles, promotion, combat and the incline crossing. Append `-FluxShots` to capture frames. The original five-species trials retain their original flags.
