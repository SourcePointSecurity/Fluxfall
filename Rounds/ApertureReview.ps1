param(
    [ValidateRange(960,4096)][int]$Width=1920,
    [ValidateRange(540,2160)][int]$Height=1080,
    [switch]$Paced
)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$engine="$HOME\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
$stamp=(Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff')
$base=Join-Path (Get-Location).Path "Saved\FrameReviews\Aperture-${Width}x${Height}-$stamp"
New-Item -ItemType Directory -Path $base | Out-Null
Write-Output "Evidence at $base"
function Invoke-OpticalScene([string]$Code,[bool]$CollectTiming) {
    $tag=if($CollectTiming){$Code+'-profile'}else{$Code}
    $log=Join-Path $base "$tag.log"
    $mode=if($CollectTiming){'-FluxLightProfile'}else{'-FluxShots'}
    $flags="-FluxTrial -FluxLightTrial -FluxAperture -FluxGrade=$($Code[0]) -FluxEdges=$($Code[1]) $mode"
    $procargs='"{0}\Flux.uproject" -game -Multiprocess -NoGamepad -DisablePlugins=XInputDevice -unattended -NoSplash -UseFixedTimeStep -FPS=60 -windowed -ResX={1} -ResY={2} -RenderOffscreen -NoVSync -NoSound -NoLiveCoding -abslog="{3}" -UserDir="{4}/" {5}' -f (Get-Location).Path,$Width,$Height,$log,$base.Replace('\','/'),$flags
    $process=Start-Process -FilePath $engine -WindowStyle Hidden -ArgumentList $procargs -PassThru
    $process.WaitForExit()
    $process.Refresh()
    $contents=Get-Content -LiteralPath $log -Raw
    if($process.ExitCode -ne 0 -or $contents -notmatch "FluxLight complete PASS mask=7 shots=10" -or $contents -match 'Fatal error:|Ensure condition failed|complete FAIL|Failed to compile Material|mesh .* : 0 sections'){
        throw "Trial failed. Check $log"
    }
    Write-Output "Aperture $tag passed"
}
foreach($code in '00','11','20','30','33'){ Invoke-OpticalScene $code $false }
if($Paced) {
    foreach($code in '33','30','20','11','00'){ Invoke-OpticalScene $code $true }
    python -B Rounds/ApertureCheck.py $base --paced
} else {
    python -B Rounds/ApertureCheck.py $base
}
if($LASTEXITCODE){throw 'The optical report was incomplete.'}
