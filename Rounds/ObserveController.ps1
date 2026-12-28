# Passive controller routing diagnostic for Windows. Requires a FluxEditor build.
[CmdletBinding()]
param(
    [string]$Editor = "$env:USERPROFILE\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root 'Flux.uproject'
if (!(Test-Path -LiteralPath $Editor -PathType Leaf)) { throw 'Use -Editor with the path to UnrealEditor.exe.' }
if (!(Test-Path -LiteralPath (Join-Path $root 'Binaries/Win64/UnrealEditor-Flux.dll'))) {
    throw 'Compile FluxEditor before running the input diagnostic.'
}
$dir = Join-Path $root 'Saved/Verification'
New-Item -ItemType Directory -Force -Path $dir | Out-Null
$log = Join-Path $dir 'PadHardware.log'
$frame = Join-Path $root 'Saved/Screenshots/PadHardwareRoute.png'
$command = '"{0}" -game -FluxTrial -FluxPadHardware -Multiprocess -unattended -NoSplash -UseFixedTimeStep -FPS=60 -windowed -ResX=1280 -ResY=720 -RenderOffscreen -FluxShots -NoSound -NoLiveCoding -abslog="{1}"' -f $project,$log
$since = Get-Date
$process = Start-Process -FilePath $Editor -ArgumentList $command -WindowStyle Hidden -PassThru
$process.WaitForExit()
$process.Refresh()
if ($process.ExitCode -ne 0) { throw "Input diagnostic exited with $($process.ExitCode). See $log" }
$all = Get-Content -LiteralPath $log -Raw
if ((Get-Item -LiteralPath $log).LastWriteTime -lt $since -or $all -notmatch 'FluxPadHardware complete frames=120 ' -or
    $all -match 'Fatal error:|Ensure condition failed|FluxPadHardware FAIL|Assertion failed:') {
    throw "Diagnostic could not validate the sample. See $log"
}
if ((Get-Item -LiteralPath $frame).LastWriteTime -lt $since) {throw "Missing fresh controller image. See $log"}
Select-String -LiteralPath $log -Pattern 'LogTemp: Display: FluxPadHardware' | ForEach-Object Line
if ($all -notmatch 'FluxPadHardware Win64 policy=3 refreshRequests=\d+') { throw 'Controller policy probe missing.' }
Write-Output 'ROUTED means Unreal assigned a connected XInput device to the local player.'
Write-Output 'This observation does not press buttons, test rumble or change controller settings.'

