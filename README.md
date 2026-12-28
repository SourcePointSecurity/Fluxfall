<p align="center"><a href="https://sourcepointsecurity.github.io/Fluxfall/"><img src="Docs/Images/banner.jpg" alt="Fluxfall, a looter shooter with magic" width="100%"></a></p>

<h1 align="center">Fluxfall</h1>

<p align="center"><b>A rifle in one hand. Magic in the other.</b><br>
A single-player, first-person looter shooter for Windows.<br>Take back a changing city one sector at a time, and keep every weapon you find.</p>

<p align="center">
<a href="https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.2.0/Fluxfall-1.2.0-Windows-x64.zip"><img alt="Download for Windows" src="https://img.shields.io/badge/DOWNLOAD-Windows%20%C2%B7%20814%20MB-55eee2?style=for-the-badge&labelColor=0e2030" height="46"></a>
&nbsp;
<a href="https://sourcepointsecurity.github.io/Fluxfall/#trailers"><img alt="Watch the trailers" src="https://img.shields.io/badge/WATCH-3%20trailers-ffbd55?style=for-the-badge&labelColor=0e2030" height="46"></a>
&nbsp;
<a href="https://sourcepointsecurity.github.io/Fluxfall/guide/"><img alt="Open the player guide" src="https://img.shields.io/badge/READ-Player%20guide-8cc6ee?style=for-the-badge&labelColor=0e2030" height="46"></a>
</p>

<p align="center"><img src="Docs/Images/action.webp" alt="Highlights from the trailers" width="100%"></p>

## Play it in 4 steps

1. **[Download the Windows ZIP](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.2.0/Fluxfall-1.2.0-Windows-x64.zip)** (814 MB).
2. **Extract everything.** Right-click the ZIP and choose **Extract All**. Don't start the game from inside the ZIP.
3. **Open `Flux.exe`.** Go into the extracted folder, then into `Fluxfall-1.2.0` inside it. Keep the `Engine` and `Flux` folders beside `Flux.exe`.
4. **Pick a mode, an empty save slot and an operator, then press A or Space.** Try Vega for gunplay or Moss for protection.

> **You need:** 64-bit Windows, a graphics card with DirectX 12 and Shader Model 6, and about 2 GB of free disk space for the ZIP and the game. Use an Xbox-style controller, or keyboard and mouse. The game needs no internet.

<details>
<summary><b>Windows shows a "Windows protected your PC" box</b></summary>
<br>
The game is not signed with a paid certificate, so Windows may warn you the first time. If you downloaded it from this page, choose <b>More info</b>, then <b>Run anyway</b>.
</details>

<details>
<summary><b>A file is missing or the game does not start</b></summary>
<br>

- Extract the whole ZIP again to a new folder with a short path.
- If Windows names a VCRUNTIME or MSVCP file, run `vc_redist.x64.exe` in `Engine\Extras\Redist\en-us` once.
- Update the driver of your graphics card.

</details>

<details>
<summary><b>Where are my saves, and how do I update or remove the game?</b></summary>
<br>

Saves are in `%LOCALAPPDATA%\Flux\Saved\SaveGames`. Before you update, close the game and copy that folder somewhere safe. Then extract the new version to a new folder. Your 1.1 progress is in slot 01 of each mode.

To remove the game, delete its folder. Delete `%LOCALAPPDATA%\Flux` too if you want your progress gone.
</details>

<details>
<summary><b>Check that the download is complete</b></summary>
<br>

Run this in PowerShell, in the folder with the ZIP:

```powershell
Get-FileHash Fluxfall-1.2.0-Windows-x64.zip
```

The result should be `d2e3588ce8d02b89e9cd6ca0aaf10a93a95aef8525e9c25586462feee81c6e6a`.
</details>

## New in 1.2

- **A new start screen.** Pick a mode, then a save slot, then an operator.
- **30 save slots.** Ten in each mode, so you can try another build without touching your main one. Your 1.1 progress is in slot 01.
- **Safer deleting.** The game asks you to confirm before it clears a slot, and keeps a backup file.
- **Longer fights.** Standard sectors now run 9 to 11 waves, with 15% of your health back between waves.
- **Much tougher bosses.** Ten times the health, and hits 10 to 15 times as hard. Stay at 80% health or more to survive a killing blow.
- **More loot.** A gun by the sixth kill at the latest, and armor on every 18th.

<p align="center"><img src="Docs/Images/modes.jpg" alt="The new start screen" width="80%"></p>

## Watch the trailers

Each one is 90 seconds and shows version 1.1. They were captured in the game engine, with scripted action and directed cameras, and have fast cuts and flashing lights.

<table>
<tr>
<td width="33%" valign="top"><a href="https://sourcepointsecurity.github.io/Fluxfall/#trailers"><img src="Docs/Images/trailer-1.jpg" alt="Play the trailers: gameplay and enemies" width="100%"></a><br><b>Gameplay and enemies</b><br><a href="https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.1.0/Fluxfall-1.1.0-01-Gameplay-and-Enemies.mp4">Full HD download</a> (224 MB)</td>
<td width="33%" valign="top"><a href="https://sourcepointsecurity.github.io/Fluxfall/#trailers"><img src="Docs/Images/trailer-2.jpg" alt="Play the trailers: skills and leveling" width="100%"></a><br><b>Skills and leveling</b><br><a href="https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.1.0/Fluxfall-1.1.0-02-Skills-and-Leveling.mp4">Full HD download</a> (139 MB)</td>
<td width="33%" valign="top"><a href="https://sourcepointsecurity.github.io/Fluxfall/#trailers"><img src="Docs/Images/trailer-3.jpg" alt="Play the trailers: armor, weapons and operators" width="100%"></a><br><b>Armor, weapons and operators</b><br><a href="https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.1.0/Fluxfall-1.1.0-03-Armor-Weapons-and-Operators.mp4">Full HD download</a> (186 MB)</td>
</tr>
</table>

## The player guide

<p align="center"><a href="https://sourcepointsecurity.github.io/Fluxfall/guide/"><img src="Docs/Images/guide.jpg" alt="Open the Fluxfall player guide" width="100%"></a></p>

**[Open the guide](https://sourcepointsecurity.github.io/Fluxfall/guide/)** for first steps, all controls, every operator and a field manual you can search. It is also in the download as `Start Here.html`.

| Planner | What it does |
|---|---|
| [Crew](https://sourcepointsecurity.github.io/Fluxfall/guide/Handbook/Crew.html) | Try talent builds for the 22 operators |
| [Spellbook](https://sourcepointsecurity.github.io/Fluxfall/guide/Handbook/Spellbook.html) | Pair two spell schools and see the combo |
| [Field partners](https://sourcepointsecurity.github.io/Fluxfall/guide/Handbook/Partners.html) | Plan pet talents and paired perks |
| [District atlas](https://sourcepointsecurity.github.io/Fluxfall/guide/Handbook/Atlas.html) | Look around 162 district layouts |
| [Workshop](https://sourcepointsecurity.github.io/Fluxfall/guide/Handbook/Workshop.html) | Preview weapon traits and rewards |
| [Arsenal](https://sourcepointsecurity.github.io/Fluxfall/guide/Handbook/Arsenal.html) | Compare all 480 weapons (takes a few seconds to load) |

## Controls

| Controller | Does | Keyboard and mouse |
|---|---|---|
| Left stick / right stick | Move / look | W A S D / mouse |
| LT / RT | Aim / fire | Right click / left click |
| Hold L3 while moving | Sprint | Hold left Shift |
| A / B | Jump / evade | Space / left Ctrl |
| X / Y | Reload / switch weapon | R / Q |
| LB / RB | Heal / Nova | E / F |
| Hold LT, then LB / RB | Cast your two spells | 1 / 2 |
| D-pad down | Operator power | Z |
| D-pad up / right | Skills / map | K / M |
| Menu / View | Armory / settings | Tab / O |

## What it is

- **22 operators**, each with a power and a talent tree
- **480 weapons** in 57 families. You keep every one you find, even after a defeat
- **8 spell schools.** Carry two and combine them
- **5 pets** that heal, reload, mark, stun or chain lightning
- **10 armor sets**, crafting, relics and builds you can preview before you commit
- **Wardens and hunts** with guards to open and parts to break
- **3 modes:** Campaign, PvE Expedition and Endless Swarm, each with ten save slots

<table>
<tr>
<td width="50%"><img src="Docs/Images/furnaceback.jpg" alt="Furnaceback, a field hunt" width="100%"></td>
<td width="50%"><img src="Docs/Images/moonsail.jpg" alt="Moonsail, an optional boss fight before a Warden" width="100%"></td>
</tr>
<tr>
<td width="50%"><img src="Docs/Images/spells.jpg" alt="Casting Fireball with a rifle in the other hand" width="100%"></td>
<td width="50%"><img src="Docs/Images/mask.jpg" alt="A masked enemy up close" width="100%"></td>
</tr>
<tr>
<td width="50%"><img src="Docs/Images/buildroom.jpg" alt="The Build room" width="100%"></td>
<td width="50%"><img src="Docs/Images/contract.jpg" alt="Choosing an Expedition contract" width="100%"></td>
</tr>
</table>

## The operators

<p align="center"><a href="https://sourcepointsecurity.github.io/Fluxfall/guide/#roster"><img src="Docs/Images/operators.jpg" alt="All 22 operators and their powers" width="100%"></a></p>

## For developers

The game is written in C++ for Unreal Engine 5.9. Its models are made by scripts for Blender.

| Folder | Holds |
|---|---|
| `Source` | The C++ code of the game |
| `Config` | Project settings |
| `Art` | Scripts that make and check the models, textures and sounds, and notes on how they work |
| `Rounds` | Development notes and tests |
| `QA` | A standalone check of the wave rules |
| `Unity` | An optional importer that lets Unity read the model files. The game itself needs Unreal |
| `Docs/Handbook` | The player handbook as text |

This repository has the code and the text. Models, textures, sounds and Blender files are too large for it, so the whole project is a separate download: [Fluxfall-1.2.0-Project.zip](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.2.0/Fluxfall-1.2.0-Project.zip) (1.1 GB).

**To open the project in Unreal**

1. Download and extract the project ZIP to a folder with a short path.
2. Open `Flux.uproject` with Unreal Engine 5.9 and let it build. You also need Visual Studio with its C++ game development tools.
3. Press Play on the empty map. The game builds the city itself.

`Build.cmd`, `Play.cmd` and `PackageWindows.ps1` expect the engine in `%USERPROFILE%\Epic Games\UE_5.9`. Change the path if yours is elsewhere. Building from this public copy has not been tested yet. The preview renders (2.8 GB) are left out, so some links in the notes inside the ZIP do not open.

## How it was made

Fluxfall was built with AI agents, directed by a person. The art comes from scripts for Blender and Unreal, plus some AI-generated pictures. The automated tests play the game with simulated input. The finished 1.2 Windows build has been started with an empty save and taken into its first fight, but results on other graphics cards and controllers may differ. If something breaks, please [open an issue](https://github.com/SourcePointSecurity/Fluxfall/issues).

## Credits and license

No open source license has been chosen for the code and art, so normal copyright applies: please ask before you reuse them.

Fluxfall uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 - 2026, Epic Games, Inc. All rights reserved.

Portions of this software are copyright © The FreeType Project (www.freetype.org). All rights reserved.
