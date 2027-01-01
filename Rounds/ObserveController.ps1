# Passive controller routing diagnostic for Windows. Requires a FluxEditor build.
[CmdletBinding()]
param(
    [string]$Editor = "$env:USERPROFILE\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe",
    [ValidateRange(0,600)][int]$Seconds = 0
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
# Give every sample a new profile so a second check cannot reuse old evidence
# or consult the editor user's normal Config, Screenshots or SaveGames.
$run = Join-Path $dir ('PadHardware-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $run | Out-Null
$profileDir = $run.Replace('\','/') + '/'
$log = Join-Path $run 'PadHardware.log'
$frame = Join-Path $run 'Saved/Screenshots/PadHardwareRoute.png'
$command = '"{0}" -game -FluxTrial -FluxPadHardware -Multiprocess -unattended -NoSplash -UseFixedTimeStep -FPS=60 -windowed -ResX=1280 -ResY=720 -RenderOffscreen -FluxShots -NoSound -NoLiveCoding -NoP4 -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False -UserDir="{2}" -abslog="{1}"' -f $project,$log,$profileDir
if ($Seconds -gt 0) { $command += " -FluxObserveSeconds=$Seconds -FluxPace=30" }
$module = Join-Path $root 'Binaries/Win64/UnrealEditor-Flux.dll'
$build = (Get-FileHash -LiteralPath $module -Algorithm SHA256).Hash
$since = Get-Date
$process = Start-Process -FilePath $Editor -ArgumentList $command -WindowStyle Hidden -PassThru
$process.WaitForExit()
$process.Refresh()
if ($process.ExitCode -ne 0) { throw "Input diagnostic exited with $($process.ExitCode). See $log" }
$all = Get-Content -LiteralPath $log -Raw
if ((Get-Item -LiteralPath $log).LastWriteTime -lt $since -or $all -notmatch 'FluxPadHardware complete frames=\d+ ' -or
    $all -match 'Fatal error:|Ensure condition failed|FluxPadHardware FAIL|Assertion failed:') {
    throw "Diagnostic could not validate the sample. See $log"
}
$summary = [regex]::Matches($all,'FluxPadHardware complete frames=(\d+) observedFrames=(\d+) routedFrames=(\d+) firstRouted=(\d+) transitions=(\d+) final=([A-Z_]+)')
$window = [regex]::Matches($all,'FluxPadHardware window seconds=(\d+) wallMs=(\d+) largestIntervalMs=[\d.]+ losses=(\d+) recovered=(\d+) longestGapMs=[\d.]+')
if ($summary.Count -ne 1 -or $window.Count -ne 1) { throw 'Missing or duplicate diagnostic result.' }
$end = $summary[0].Groups
$stats = $window[0].Groups
$samples = [int]$end[1].Value
$observed = [int]$end[2].Value
$routed = [int]$end[3].Value
$first = [int]$end[4].Value
$lost = [int]$stats[3].Value
$back = [int]$stats[4].Value
if ($samples -lt 120 -or (!$Seconds -and $samples -ne 120) -or [int]$stats[1].Value -ne $Seconds -or
    [int64]$stats[2].Value -lt 1000*$Seconds -or $observed -gt $samples -or $routed -gt $observed -or
    $first -gt $samples -or (($first -eq 0) -ne ($routed -eq 0)) -or $lost -lt $back -or $lost -gt $back+1 -or
    ($routed -gt 0 -and (($end[6].Value -eq 'ROUTED') -ne ($lost -eq $back)))) {
    throw 'Incomplete controller observation or inconsistent discovery counts.'
}
if ((Get-Item -LiteralPath $frame).LastWriteTime -lt $since) {throw "Missing fresh controller image. See $log"}
if (Get-ChildItem -LiteralPath $run -Recurse -File -Filter '*.sav') { throw 'Unexpected save in controller diagnostic.' }
if ($all -notmatch 'manual observer begin samples=120 input=ignored simulation=off') { throw 'Missing passive-input marker.' }
Write-Output "Observation saved in $run"
Select-String -LiteralPath $log -Pattern 'LogTemp: Display: FluxPadHardware' | ForEach-Object Line
if ($all -notmatch 'FluxPadHardware Win64 policy=3 refreshRequests=\d+') { throw 'Controller policy probe missing.' }
if ((Get-FileHash -LiteralPath $module -Algorithm SHA256).Hash -cne $build) { throw 'The editor module changed during sampling.' }
# Bind these three files without recording the player's device IDs in the receipt.
[ordered]@{
    editorSha256 = $build.ToLowerInvariant()
    logSha256 = (Get-FileHash -LiteralPath $log -Algorithm SHA256).Hash.ToLowerInvariant()
    frameSha256 = (Get-FileHash -LiteralPath $frame -Algorithm SHA256).Hash.ToLowerInvariant()
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $run 'Observation.json') -Encoding utf8
if ($routed -eq 0) { Write-Warning 'The diagnostic saw no local XInput assignment during this interval.' }
elseif ($lost -gt 0) { Write-Warning "An assigned controller dropped $lost time(s) and recovered $back time(s)." }
Write-Output 'ROUTED means Unreal assigned a connected XInput device to the local player.'
Write-Output 'This observation does not press buttons, test rumble or change controller settings.'

