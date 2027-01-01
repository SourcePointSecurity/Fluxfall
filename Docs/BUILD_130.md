# Building Far Shore 1.3.0

[Play on Windows](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/Install-Fluxfall.bat) · [Project setup](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/Get-Fluxfall-Project.bat) · [Verification report](Verification.md)

Use 64-bit Windows, Unreal Engine 5.9 and Visual Studio with Game development with C++ and a Windows SDK. Blender 5.3 was used for the model scenes. You do not need Blender to compile or play. Use a short path and allow 75 GB for the source, build output and derived data, in addition to the engine and toolchain.

## Get the complete project

**For a fresh copy**, put [Get-Fluxfall-Project.bat](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/Get-Fluxfall-Project.bat) alone in a short writable folder. Run it to download 29 numbered parts and extract the project. The unsigned script verifies the SHA-256 hashes before extraction and leaves the game closed.

**For a checkout**, use PowerShell in a short, writable parent folder.

```powershell
git clone --depth 1 --branch v1.3.0 https://github.com/SourcePointSecurity/Fluxfall.git
Set-Location Fluxfall
.\Get-Fluxfall-Project.bat /restore
```

The setup script keeps matching code, adds the missing project resources and stops on a conflict. The original project README and ignore file go under `Docs/Project` so the repository versions stay intact. If you already edited a file, keep your changes and set up a fresh checkout elsewhere. The GitHub-generated code ZIP alone lacks Unreal content.

**For offline transfer**, download all files named `Fluxfall-1.3.0-Source.zip.001` through the last numbered part on [Releases](https://github.com/SourcePointSecurity/Fluxfall/releases/tag/v1.3.0). Put them beside [the setup script](../Get-Fluxfall-Project.bat). A complete, matching `Fluxfall-1.3.0-Source.zip` beside the script also works. [Check the digests](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/SHA256SUMS.txt) before sharing. Leave filenames unchanged.

If you already have the full ZIP on another drive, you can restore a checkout directly from it. In PowerShell, set `$env:FLUXFALL_PROJECT_ARCHIVE` to the absolute path of `Fluxfall-1.3.0-Source.zip` in that session. Then run `.\Get-Fluxfall-Project.bat /restore`. The script verifies that file and leaves it in place. Clear the variable with `Remove-Item Env:FLUXFALL_PROJECT_ARCHIVE` when finished.

## Compile

The helper scripts assume the engine is in `%USERPROFILE%\Epic Games\UE_5.9`. To use another location, change the first line below. Run these commands in the extracted project directory.

```powershell
$engine = "$HOME\Epic Games\UE_5.9\Engine"
$project = (Resolve-Path -LiteralPath '.\Flux.uproject').ProviderPath
& "$engine\Build\BatchFiles\Build.bat" FluxEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=2
```

After a successful build, open `Flux.uproject` in Unreal. Play starts from the Entry map and the game constructs a district at runtime. For a standalone build, review the engine path in [PackageWindows.ps1](../PackageWindows.ps1) and [VerifyPackage.ps1](../VerifyPackage.ps1), then run `.\PackageWindows.ps1` from PowerShell. Use a new output folder on subsequent runs.

## Check your copy

- `python -B Rounds/StageReels.py --thorough` inspects the in-game recordings.
- `python -B Art/CombatParts.py --verify` compares the combat geometry with its index.
- `python -B Rounds/VerifyTogether.py --workers 2 --checkpoint-dir Saved/Checks130` exercises the game through isolated Unreal Editor sessions. Review [the test scripts](../Rounds) before a full run. Allow several hours, significant free disk space, an available graphics adapter, PowerShell, Python, the local engine and the C++ toolchain.
- [Verification](Verification.md) describes the release environment and limitations. Simulated gamepad tests do not measure physical controller feel or wireless stability.

## Find your way around

- [Source/Flux](../Source/Flux) contains the gameplay code, progression, first-person controls, Outlands and Lifeline. [Config](../Config) holds the project settings.
- [Art](../Art) contains export, rigging, sound and asset tools. Use the setup script to restore the full set of Blender scenes and source textures before opening or exporting them.
- [Rounds](../Rounds) contains the repeatable checks, profile migrations, media validation and packaging tools. A successful source build does not run the gameplay tests.
- The restored project includes `Start Here.html`. Open it locally to browse the same offline handbook that ships with Windows. In the Git checkout, the [developer reference](Handbook/README.md) is available without restoring the art.

See [the checkout test](RESTORE.md) for the exact file comparison and build results. Always regenerate art and media in a separate working copy. Some export scripts replace generated files.

[Back to Fluxfall](../README.md) · [Release notes](Handbook/Fluxfall-1.3.0-Release-Notes.md)
