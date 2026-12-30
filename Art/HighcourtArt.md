# Highcourt armor studio

Open **Art/HighcourtArt.blend** in Blender 5.3. The first scene shows a linked cast of 36 mechanical creatures. Select a named scene for a closer look. Each has a full-length portrait camera, a rear view, an engraving close-up and its own lighting. Switch to Cycles to see pressed patterns and live lamps.

Play frames 1–151 at 30 fps. The presentation starts with a watchful stance. The first strike peaks near frame 48 and the second near frame 100. The warning lights cool as the weapon shutters open. Choose the Foundation collection to inspect the moving body, or Highcourt to inspect the articulated armor. The studio frame numbers describe this rehearsal. The game sets each attack's windup, release and recovery from the fight state.

The scene selector and overview number the cast 01–36. Source files and the capture script use IDs 0–35. Look up the corresponding chassis, element and weapon names in [HighcourtArt.tsv](HighcourtArt.tsv).

## Make or replace a portrait

Run commands from the project root. Replace `blender` with the path to the Blender 5.3 executable if it is outside your search path. The seven source maps are packed in the document. Use the Blender source from this project so the capture scripts can find its roster and the host models. It does not launch Unreal, touch a player profile or change the saved scene.

~~~powershell
blender --background --disable-autoexec Art/HighcourtArt.blend --threads 3 --python-exit-code 1 --python Art/HighcourtReopen.py -- --folio --resume
python -B Art/HighcourtPortfolio.py
~~~

The first command follows [HighcourtPortraits.tsv](HighcourtPortraits.tsv). It writes one 1920 × 1920 RGB PNG per identity to `Saved/Release13/HighcourtArtProof/HighcourtPortraits/` at ten Cycles samples with denoising. Existing valid frames are reused. Omit `--resume` to start over. The second command checks PNG framing, dimensions, CRCs, complete scanlines, filenames and distinct decompressed scanline streams for the 36 scheduled images. Use `--ready` during a capture to check just the files already present.

For a single replacement pass the zero-based ID and animation frame. For example, the following command recreates the selected portrait of Kilnjaw. The second command makes separate camera studies at a smaller size in the proof folder.

~~~powershell
blender --background --disable-autoexec Art/HighcourtArt.blend --threads 3 --python-exit-code 1 --python Art/HighcourtReopen.py -- --folio 0.32
blender --background --disable-autoexec Art/HighcourtArt.blend --threads 3 --python-exit-code 1 --python Art/HighcourtReopen.py -- --medium 17.30.reverse 35.89.detail
~~~

The portrait camera is fitted to the full motion range. `--preview` makes a fast 720-pixel study. `--medium` renders at 1152 pixels. Running with `--board` writes a labeled 3840 × 4224 Workbench overview to `Saved/Release13/HighcourtArtProof/HighcourtCast.png`. Individual portraits use physical studio lighting and show the actor without the game's battle effects or HUD.

## Source and motion

The TRI meshes and native transforms use centimeters, with +X forward and +Y to the right. The Blender file uses meters. Each of the 743 armor pieces attaches to its host socket or an earlier link. Of these, 650 have direct motion tracks and 226 have an obstruction response. A second copy of a left or right fitting may have the same vertex stream while using a separate parent and animation curve. The fitted collection adds 580,360 armor triangles in 1,288 sections across all 36 encounters. Each battle loads the selected rig.

The 4K pressure plate records tangent slope in red and green, finish in blue and edge wear in alpha. The six 2K dies record relief, pigment and gilt coverage. All are linear data. `Press` and `Die` use fixed local projections. The die repeats 2.25 times for each plate repeat. The two luminous sections use their own moving colors. In Unreal, `M_Highcourt` receives the pressure plate and the active elemental die. The game reads the imported BC7 assets without the source TGAs.

[HighcourtArtMotion.inl](../Source/Flux/HighcourtArtMotion.inl) drives the live armor and the Blender sample pass. The five Mael and Summit casts use native host solvers during the studio clip. The other host sockets use a representative staged performance. Their in-game locations follow the live parent components. The studio keeps the actor in a fixed presentation space, so stage poses do not model navigation, projectiles or combat outcomes.

The host controls aiming, damage and movement. The decorative links do not create extra targets. Four block queries check left, right, overhead and rear at installation. Afterward a single sector is sampled at a time with at least 90 ms of simulation time between probes. A blocked sector retracts its vanes quickly and releases them more slowly as the space clears. The original hit bodies, weapon sockets and weak points remain active throughout.

## Audit and rebuild

Use a C++20 compiler and Python with NumPy for the geometry and motion checks. The project discovers its compiler through [VerifyMotion.py](../Rounds/VerifyMotion.py). The sightline study also uses OpenCV. Texture generation needs NumPy and OpenCV. The geometry and scene scripts use the Python bundled with Blender.

~~~powershell
python -B Art/HighcourtArtCheck.py --art --keys --sight
blender --background --factory-startup --disable-autoexec --threads 3 --python-exit-code 1 --python Art/HighcourtFoundry.py -- --all --verify
blender --background --disable-autoexec Art/HighcourtArt.blend --threads 3 --python-exit-code 1 --python Art/HighcourtReopen.py -- --full
~~~

- The native study runs 319,320 poses at 30, 60, 120 and 144 Hz, including blocked and released sectors. The motion export supplies 112,193 armor keys and 23,405 specialized host keys. The timeline sweep checks every displayed armor frame against a flat studio floor and checks the two turbines at arbitrary clocking under a low hover.
- The sightline study compares 972 pairs of orthographic projections at nine body poses and three azimuths. It measures how much of each originally visible combat lamp or target remains visible through the fitted pieces. It cannot measure aim assist, real map cover, depth effects or hit resolution. The live Highcourt trial separately places a wall across a marked shot and a pawn blocker around the armor.
- The Blender rebuild check exports every mesh to the draft folder and compares its bytes and metadata with the indexed release. The final command reopens the packed file, checks every link against the shared transforms and verifies paint, UVs, packed textures, framing and clearance.
- `--check` provides the same file inspection on twelve frames per identity. `--full` checks all 151 frames. Generate the motion keys again if the proof folder has been cleared.

To make new source after an intentional design change, use the following sequence in a working copy. These commands regenerate the authored assets in place.

~~~powershell
python -B Art/HighcourtFinish.py
python -B Art/HighcourtFinish.py --verify
blender --background --factory-startup --disable-autoexec --threads 3 --python-exit-code 1 --python Art/HighcourtFoundry.py -- --all
python -B Art/HighcourtIndex.py
python -B Art/HighcourtArtCheck.py --art --keys --sight
blender --background --factory-startup --disable-autoexec --threads 3 --python-exit-code 1 --python Art/HighcourtStudio.py
~~~

[HighcourtMasks.py](HighcourtMasks.py), [HighcourtEcho.py](HighcourtEcho.py) and [HighcourtCrowns.py](HighcourtCrowns.py) define the three sets of fittings. [HighcourtAtelier.py](HighcourtAtelier.py) triangulates each closed island, corrects its winding and exports the game mesh. [HighcourtIndex.py](HighcourtIndex.py) emits the compact catalog and C++ data table. [HighcourtBake.py](HighcourtBake.py) is the editor material importer for a clean asset build. It leaves existing texture imports in place and stops if the finished material already exists.
