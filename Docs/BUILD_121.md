# Building Highwater 1.2.1

[Play on Windows](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.2.1/Install-Fluxfall.bat) · [Project setup](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.2.1/Get-Fluxfall-Project.bat) · [Verification report](Verification.md)

Use 64-bit Windows, Unreal Engine 5.9 and Visual Studio with Game development with C++ and a Windows SDK. Blender 5.3 was used for the model scenes. You do not need Blender to compile or play. Use a short path and allow 60 GB for the source, build output and derived data, in addition to the engine and toolchain.

## Get the complete project

**For a fresh copy**, put [Get-Fluxfall-Project.bat](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.2.1/Get-Fluxfall-Project.bat) alone in a short writable folder. Run it to download 16 numbered parts and extract the project. It reads the body of the local script, verifies the SHA-256 hashes before extraction and leaves the game closed.

**For a checkout**, use PowerShell in a short, writable parent folder.

```powershell
git clone --depth 1 --branch v1.2.1 https://github.com/SourcePointSecurity/Fluxfall.git
Set-Location Fluxfall
.\Get-Fluxfall-Project.bat /restore
```

This keeps matching code, adds the missing project resources and stops on a conflict. The original project README and ignore file go under `Docs/Project` so the repository versions stay intact. If you already edited a file, keep your changes and set up a fresh checkout elsewhere. The GitHub-generated code ZIP alone lacks Unreal content.

**For offline transfer**, download all files named `Fluxfall-1.2.1-Source.zip.001` through the last numbered part on [Releases](https://github.com/SourcePointSecurity/Fluxfall/releases/tag/v1.2.1). Put them beside [the setup script](../Get-Fluxfall-Project.bat). A complete, matching `Fluxfall-1.2.1-Source.zip` beside the script also works. [Check the digests](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.2.1/SHA256SUMS.txt) before sharing. Leave filenames unchanged.

If you already have the full ZIP on another drive, you can restore a checkout directly from it. In PowerShell, set `$env:FLUXFALL_PROJECT_ARCHIVE` to the absolute path of `Fluxfall-1.2.1-Source.zip` in that session. Then run `.\Get-Fluxfall-Project.bat /restore`. The script verifies that file and leaves it in place. Clear the variable with `Remove-Item Env:FLUXFALL_PROJECT_ARCHIVE` when finished.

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
- `python -B Rounds/VerifyTogether.py --workers 2 --checkpoint-dir Saved/Checks121` exercises the game through isolated Unreal Editor sessions. Review [the test scripts](../Rounds) before a full run. Allow several hours, significant free disk space, an available graphics adapter, PowerShell, Python, the local engine and the C++ toolchain.
- [Verification](Verification.md) describes the release environment and limitations. Simulated gamepad tests do not measure physical controller feel or wireless stability.

The public project uses portable texture import records and cleaned Blender scene metadata. The release also strips the local Blender file path from 220 PNG exports and 33 embedded copies. Each image matched the original when decoded. The rebuilt game package contains 181 of those portraits. The other 16,285 entries matched their original SHA-256 hashes. Regeneration scripts live under [Art](../Art). Keep an unmodified source checkout before rebaking assets.
