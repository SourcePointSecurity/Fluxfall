# Festival mint

The celebration uses original relief medals with a stepped bronze dial, gold edging, enamel panels and twenty glass index lights. The first stamp lights the left side and seats a turquoise single-chevron pennant. A second win keeps that stamp seated, advances the right half of the dial and deploys an amber double-chevron pennant. Pending awards have a blue steel outline and empty mountings.

| Art ID | Activity | Engraving |
|---|---|---|
| 0 | Dungeon | Split key with a suspended crystal |
| 1 | Summit | Twin ridges and a morning star |
| 2 | Redoubt | Citadel and a rising spear |
| 3 | Last Signal | Sweeping lighthouse |
| 4 | Passage | Winged trail and pole star |
| 5 | Theatre | Pearl mask and parted curtains |
| 6 | Estuary | Tide lily with reflected ripples |

The caller maps its route enum to these IDs. See Source/Flux/ConfluenceCard.cpp for the current mapping. FestivalMedal::Draw takes canvas pixels and a local time in seconds. Pass a negative age for the atlas strip. For the victory card, use the actual award age and request Reduced when the player's OutputCab flash setting is below 100. Invalid inputs and unavailable art return false for the caller's fallback. The art never advances a save, reads a profile or plays sound.

## Editing

Open FestivalMint.blend in Blender 5.3.1. The camera is orthographic. Turn on one of collections 00 through 06 for the medal face, 07 or 08 for charged or empty pennants, and 09 for the glass inserts. When switching collections, change both viewport and render visibility. The geometry uses centimeters. The dial's center is above frame center to leave room for the ribbons.

FestivalMint.py contains the editable recipes. It produces individual transparent renders before stacking the physical studio display. Geometry edits made only to the .blend will not be transferred back to the script. Keep a separate copy before regenerating. All quality tests and intermediate images live in QA outside the runtime assets.

From the project root in a working copy with Blender, Python 3, Pillow, NumPy and Visual Studio 2022 Build Tools installed, run the following commands in order.

~~~powershell
$bl = 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe'
& $bl -b -t 1 --factory-startup --python-exit-code 1 -P Art/FestivalMint.py -- --master
& $bl -b -t 1 --factory-startup Art/FestivalMint.blend --python-exit-code 1 -P Art/FestivalReopen.py
python -B Art/FestivalPack.py
& .\Art\FestivalNative.cmd
python -B Art/FestivalStudy.py
~~~

For a quick geometry preview use --draft instead of --master and add --draft to the pack and study commands. Draft images stay in QA. For the studio alone, --master-only recreates the editable master without rendering.

## Atlas and timing

Content/Portraits/Festival.png is the only runtime texture. Master renders are 768 square, then packed into one 1024 square RGBA image with transparent edge padding. The upper half holds seven 256-pixel dies and the index lights. Below them sit three rows of settled 112-pixel medals, the two pairs of independent pennants, seven additional 112-pixel dies with an index, and the 56-pixel strip plates. The packer checks every source rectangle for overlap and bounds. Move the UVs in FestivalMedal.cpp together with any packer changes.

The scale settles in 300 ms. The two quadrants of the next half-ring index in sequence beginning at 140 ms and 260 ms. The new pennant slides clear of the die from 320 to 650 ms with a brief overshoot. The small light accent subsides by 1.13 seconds. At 1.18 seconds regular card sizes return to one prefiltered tile. A negative age, reduced motion, a pending award or a diameter at or below 64 pixels skips the animation entirely. The presentation is time-sampled and holds no animation clock between calls.

## Verification

FestivalReopen.py checks camera margins, manifold source pieces, the selected display collections and the CPU studio configuration. FestivalNative.cmd compiles the exact canvas function with small test doubles, verifies invalid and missing resources, and records draw commands. FestivalStudy.py replays those commands with bilinear sampling on dark panels, checks both ribbons and the settled artwork and measures center contrast. QA/Replay54.png and QA/Replay82.png use the original strip and award card sizes. QA/FestivalMotion82.png shows eight timed samples. The native harness cannot establish UE asset staging, shader color handling or final display behavior. Confirm with engine captures of the first and upgraded award.
