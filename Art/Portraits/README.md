# Operator portraits

The Blender file contains 72 moving and fixed parts and 60 keyed actions across the first twelve characters. Change the timeline between frames 1 and 181 at 30 frames per second. The displays use local centimeters and face positive X. The six parts are a base, chest, helmet, shoulders and helmet tool. The two shoulder attachments share the chest pivot. Beryl and Lyra also use their independent moving mechanism in the game.

[Motion curves](../../Source/Flux/PortraitMotion.h) drive the in-game hierarchy. The display reuses the same five moving components while browsing. The original static body remains the compatibility option. [Secondary rigs](../../Source/Flux/AfterimageRig.h) animate Echo, Ferris, Kora and Vale. The [portrait trial](../../Source/Flux/PortraitTrial.cpp) exercises the menu, fitting, reduced motion and material checks.

## Verify the shipped files

Run `python -B Rounds/CheckStudio.py --blender` from the project root. This runs the pose check and the Blender model readbacks without regenerating any assets.

## Rebuild in a working copy

Use a Visual Studio x64 Developer PowerShell in Art/Portraits. Check.cpp generates takes.txt from the game curves. Source.py reads FlightDeck.blend and Starfall.blend into local JSON files. Build.py regenerates the studio file and the twelve characters' six exports each. Reopen.py cross-checks mesh positions from the Blender file. Keep a backup before generating new artwork.

~~~powershell
cl.exe /nologo /W4 /EHsc /std:c++17 Check.cpp /Fe:Check.exe
.\Check.exe
blender -b --factory-startup --disable-autoexec -t 1 --python-exit-code 1 -P Source.py
blender -b --factory-startup --disable-autoexec -t 1 --python-exit-code 1 -P Build.py
blender -b --factory-startup --disable-autoexec -t 1 --python-exit-code 1 -P Reopen.py
blender -b --factory-startup --disable-autoexec -t 1 --python-exit-code 1 -P Clearance.py
blender -b --factory-startup --disable-autoexec -t 1 --python-exit-code 1 -P Sweep.py
python -B Validate.py
python -B Studio.py -20
~~~

The last two steps need NumPy, Pillow and SciPy. Frames.py checks 21 Unreal captures with a log and optional --legacy. Its image checks cover distinct crops, brightness and dimensions. Use the game frames for a lighting or pose review.
