<p align="center"><a href="https://sourcepointsecurity.github.io/Fluxfall/"><img src="Docs/Images/130/Banner.jpg" width="100%" alt="Fluxfall · Far Shore 1.3.0. An armored operator scouts a cliffside settlement."></a></p>

<h1 align="center">Fluxfall · Far Shore</h1>
<p align="center"><b>Solo looter shooter for Windows · First and third person · Xbox controller or keyboard and mouse</b></p>
<p align="center"><a href="https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/Install-Fluxfall.bat"><b>Download for Windows</b></a> · <a href="https://sourcepointsecurity.github.io/Fluxfall/#trailers"><b>Watch the films</b></a> · <a href="https://sourcepointsecurity.github.io/Fluxfall/guide/#builds"><b>Build an operator</b></a> · <a href="Docs/BUILD_130.md"><b>Get the Unreal project</b></a></p>

A patrol calls for backup. You have time for a shot at the officer, a roll to the next wall or a shield block that sends the signal back. **Far Shore** adds two ways to play Fluxfall. Take a shoreline one district at a time in **Outlands**, or command three AI teammates and get a rescue tender off the ground in **Lifeline**.

[What changed in 1.3](Docs/Handbook/Fluxfall-1.3.0-Release-Notes.md) · [All release files](https://github.com/SourcePointSecurity/Fluxfall/releases/tag/v1.3.0) · [Verification](Docs/Verification.md) · [Older versions](https://github.com/SourcePointSecurity/Fluxfall/releases)

## Play on Windows

1. Close Fluxfall. For an upgrade, back up `%LOCALAPPDATA%\Flux\Saved\SaveGames`. Your original 30 slots keep their modes and numbers. Outlands and Lifeline each have ten new slots.
2. Save [Install-Fluxfall.bat](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/Install-Fluxfall.bat) in a fresh folder with a short path. [Read the unsigned script](Tools/release/Install-Fluxfall.bat) before running it. Allow **24 GB free** for download and extraction on that drive.
3. Run it to fetch **19 parts · 10.16 GB**. It checks SHA-256 hashes, joins the parts and verifies the installation. Run the same script again in the same folder if a transfer stops.
4. Open **`Fluxfall-1.3.0\Flux.exe`**. Keep the Engine and Flux folders beside it. The game plays offline. You need Windows x64 and a DirectX 12 graphics device with Shader Model 6.

<details>
<summary>Manual download, verification and first launch</summary>

[Show the Windows parts](https://sourcepointsecurity.github.io/Fluxfall/#parts-windows). Save all the numbered `.zip.001`, `.zip.002` and subsequent Windows parts beside the installer. Keep the filenames unchanged. They form one ZIP. The installer can use these local files or the complete matching `Fluxfall-1.3.0-Windows-x64.zip`.

To use a full Windows ZIP on another drive, you can set `$env:FLUXFALL_GAME_ARCHIVE` in PowerShell to the absolute path of `Fluxfall-1.3.0-Windows-x64.zip`. Run `.\Install-Fluxfall.bat` in the destination folder from that session. The installer verifies the source ZIP and leaves it on its original drive. Close the session or run `Remove-Item Env:FLUXFALL_GAME_ARCHIVE` afterward.

Check a file in PowerShell with `Get-FileHash -Algorithm SHA256 -LiteralPath .\Install-Fluxfall.bat`. Compare the result to [SHA256SUMS.txt](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/SHA256SUMS.txt). You can use the same command with each part's name. If Windows reports a missing Unreal prerequisite, the redistributable is in `Engine\Extras\Redist\en-us`.

The automatic **Source code** links on GitHub contain a code snapshot. Use the Windows installer to play or [restore the complete development project](Docs/BUILD_130.md) to build from source.

</details>

## Watch 90 seconds

| [![Watch a firefight on the coast](Docs/Images/130/gameplay.jpg)](https://sourcepointsecurity.github.io/Fluxfall/#gameplay) | [![See character powers and upgrades](Docs/Images/130/skills.jpg)](https://sourcepointsecurity.github.io/Fluxfall/#skills) | [![Compare gear and operators](Docs/Images/130/gear.jpg)](https://sourcepointsecurity.github.io/Fluxfall/#gear) |
|:---:|:---:|:---:|
| **[Gameplay & enemies](https://sourcepointsecurity.github.io/Fluxfall/#gameplay)** | **[Skills & leveling](https://sourcepointsecurity.github.io/Fluxfall/#skills)** | **[Armor, weapons & operators](https://sourcepointsecurity.github.io/Fluxfall/#gear)** |
| [Download 1080p60](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/Fluxfall-1.3.0-01-Gameplay-and-Enemies.mp4) | [Download 1080p60](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/Fluxfall-1.3.0-02-Skills-and-Leveling.mp4) | [Download 1080p60](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/Fluxfall-1.3.0-03-Armor-Weapons-and-Operators.mp4) |

[Browse all 110 scenes](Docs/FILMS.md) · [Watch with a controller](https://sourcepointsecurity.github.io/Fluxfall/video/Fluxfall-1.3.0-Films.html) · [Get the offline player](https://sourcepointsecurity.github.io/Fluxfall/video/Fluxfall-1.3.0-Films.zip)

Select a scene to see its matching power, build or encounter in the field guide. **Back to film** returns you to that moment. The footage combines in-engine combat, simulated inputs, menus and directed camera shots. Expect rapid movement, flashes, music and combat audio.

## Choose a journey

| Mode | Your first call |
| --- | --- |
| [Outlands](https://sourcepointsecurity.github.io/Fluxfall/guide/#outlands) | Take cover and light three lamps at Compass Dock. Hold the dock until its guardian falls, then chart a route across 100 third-person districts on four shores. |
| [Lifeline](https://sourcepointsecurity.github.io/Fluxfall/guide/#lifeline) | Send the team to a rescue or a depot. Get the tender and your operator to the windlift. Loose cargo is at risk until you extract. There are 120 stages and a veteran return circuit. |
| [Campaign](https://sourcepointsecurity.github.io/Fluxfall/guide/#runs) | Pick a companion, clear the opening waves and take down a Warden. Keep your collection and XP after a defeat. |
| [PvE Expedition](https://sourcepointsecurity.github.io/Fluxfall/guide/#expedition) | Sign a contract at the junction, follow its objectives and fight for better gear. |
| [Endless Swarm](https://sourcepointsecurity.github.io/Fluxfall/guide/#farshore/clip/gates) | Defend two gates through successive surges. Refit between waves. |

Every mode has **ten independent profiles**. To start, use the stick, D-pad or arrow keys to pick a journey and slot. Confirm with **A / Enter**. **B / Esc** goes back. Try the [controller lab](https://sourcepointsecurity.github.io/Fluxfall/guide/#drills) before deploying.

- **Outlands** · Tap **A / Space** at a low rail. Release both triggers to stay tucked in. Aim to lean out. Point toward the next wall and tap **B** to roll if the landing is clear. **LT + X** changes shoulder.
- **Lifeline** · Hold **LT** and tap **View** to ping. Hold both on the ground to open squad orders. Pick an ally with **RB** and an order with the right stick. Release **View** to send it.
- **Every journey** · Open the armory with **Menu / Tab** and compare a drop before equipping it. Release aim and use **D-pad up / K** for skills. On the class screen, hold **Y** and tap **LB**, **X** or **RB** to preview your three path actions.

## Try a build in your browser

Pick a portrait. Change the class, weapon, armor, companion and path in the [loadout planner](https://sourcepointsecurity.github.io/Fluxfall/guide/#builds). Share the link to your choices. The planner works independently of game saves.

| Operator | [![Yara](Docs/Images/130/Yara.webp)](https://sourcepointsecurity.github.io/Fluxfall/guide/?kit=59.119.1368.19.10.2#builds) | [![Aris](Docs/Images/130/Aris.webp)](https://sourcepointsecurity.github.io/Fluxfall/guide/?kit=48.96.1120.16.0.0#builds) | [![Ceto](Docs/Images/130/Ceto.webp)](https://sourcepointsecurity.github.io/Fluxfall/guide/?kit=50.117.1208.18.13.1#builds) | [![Goro](Docs/Images/130/Goro.webp)](https://sourcepointsecurity.github.io/Fluxfall/guide/?kit=54.104.1304.17.16.0#builds) |
| --- | :---: | :---: | :---: | :---: |
|  | **[Yara](https://sourcepointsecurity.github.io/Fluxfall/guide/?kit=59.119.1368.19.10.2#builds)** | **[Aris](https://sourcepointsecurity.github.io/Fluxfall/guide/?kit=48.96.1120.16.0.0#builds)** | **[Ceto](https://sourcepointsecurity.github.io/Fluxfall/guide/?kit=50.117.1208.18.13.1#builds)** | **[Goro](https://sourcepointsecurity.github.io/Fluxfall/guide/?kit=54.104.1304.17.16.0#builds)** |
| Class | Stormpilot | Helmsman | Surgeon | Gullkeeper |
| Power | Vortex | Dawn fan | Wellspring | Breakwater |
| Gun + pet | Driftglass + Nacre | Gantline + Faro | Bower + Rasp | Icefall + Pogo |

| Collection | What's inside |
| --- | --- |
| [Operators](https://sourcepointsecurity.github.io/Fluxfall/guide/#operators) and [classes](https://sourcepointsecurity.github.io/Fluxfall/guide/#skills) | 60 operators, 120 classes, 360 playable paths and 3,960 class tree skills |
| [Firearms](https://sourcepointsecurity.github.io/Fluxfall/guide/#weapons) and [Gunsmith](https://sourcepointsecurity.github.io/Fluxfall/guide/#gear) | 1,400 firearms across 168 families, with 15 attachment sockets |
| [Melee](https://sourcepointsecurity.github.io/Fluxfall/guide/#melee) and [armor](https://sourcepointsecurity.github.io/Fluxfall/guide/#armor) | 360 melee weapons and 320 pieces of armor |
| [Partners](https://sourcepointsecurity.github.io/Fluxfall/guide/#pets) and [spells](https://sourcepointsecurity.github.io/Fluxfall/guide/#spells) | 20 pets with 300 skills and eight spell schools |
| [District atlas](https://sourcepointsecurity.github.io/Fluxfall/guide/#atlas) and [Warden guide](https://sourcepointsecurity.github.io/Fluxfall/guide/#wardens) | 450 district layouts and 72 boss encounters across 18 lineups |

## Build and verify

- [Get the full project](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/Get-Fluxfall-Project.bat) · **29 parts · 15.43 GB**. This restores Unreal assets, media and the Blender scenes. See [building from source](Docs/BUILD_130.md).
- Read the [game code](Source/Flux), [art tools](Art), [test suites](Rounds) and [clean checkout report](Docs/RESTORE.md).
- Browse the [development gallery](Docs/Albums/README.md), the [player handbook](Docs/Handbook/README.md) or [the full field guide](https://sourcepointsecurity.github.io/Fluxfall/guide/).

If you [report an issue](https://github.com/SourcePointSecurity/Fluxfall/issues), include the version, mode, stage, control device and the steps that led to the problem. Keep your save backup private.
