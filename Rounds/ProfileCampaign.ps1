param(
    [ValidateSet('FirstLight','Gunplay','MotionAudit','Impact','Horizon','Concourse','Regalia','Portraits','FieldKit','PadJourney','Argent')]
    [string]$Scenario='FirstLight',
    [ValidateRange(960,4096)][int]$Width=1920,
    [ValidateRange(540,2160)][int]$Height=1080,
    [ValidateSet(0,20,24,30,45,60,90,120,144,165,240)][int]$Rate=0,
    [switch]$Classic,
    [switch]$NoTiming
)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if(!$Rate) { $Rate=if($Scenario -eq 'FirstLight'){30}else{60} }
if($Scenario -eq 'FirstLight' -and $Rate -ne 30){throw 'The campaign fixture runs at 30 simulated ticks per second.'}
if($Classic -and $Scenario -in 'FirstLight','PadJourney'){throw 'No classic mode for that trial.'}
$engine = "$HOME\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
if (!(Test-Path -LiteralPath $engine -PathType Leaf)){throw 'Set the UnrealEditor.exe path for this machine.'}
$stamp=(Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff')
$desc="${Width}x${Height}-$Rate"
$base=Join-Path (Get-Location).Path "Saved\FrameReviews\$Scenario-$desc-$stamp"
if(Test-Path -LiteralPath $base){throw 'Another capture already uses this session.'}
New-Item -ItemType Directory -Path $base|Out-Null
$log=Join-Path $base 'Trace.log'
$variant=switch($Scenario){
    'Horizon'     {'HorizonKit'}
    'MotionAudit' {'CombatMotion'}
    default       {$Scenario}
}
$flags="-FluxTrial -Flux$Scenario"
if (!$NoTiming) { $flags+=' -FluxPlayMetrics' }
if ($Classic) {
    $flags+=" -Classic$variant"
    if($Scenario -eq 'Portraits'){$flags+=' -ClassicLacquer'}
}
$marker=if ($Scenario -eq 'Argent'){'Gauntlets'}else{$Scenario}
$procargs = '"{0}\Flux.uproject" -game -Multiprocess -NoGamepad -DisablePlugins=XInputDevice -unattended -NoSplash -UseFixedTimeStep -FPS={1} -windowed -ResX={2} -ResY={3} -RenderOffscreen -NoVSync -NoSound -NoLiveCoding -abslog="{4}" -UserDir="{5}/" {6}' -f (Get-Location).Path,$Rate,$Width,$Height,$log,$base.Replace('\','/'),$flags
Write-Output "Trial log $log"
$process=Start-Process -FilePath $engine -WindowStyle Hidden -ArgumentList $procargs -PassThru
$process.WaitForExit()
$process.Refresh()
$contents=Get-Content $log -Raw
if($process.ExitCode -ne 0 -or $contents -notmatch "$marker complete PASS" -or $contents -match 'Fatal error:|Ensure condition failed|complete FAIL|Failed to compile Material|mesh .* : 0 sections'){
    throw "Trial failed. Check $log"
}
Select-String "$marker complete PASS" -Path $log | ForEach-Object Line
if(!$NoTiming) {
    python -B Rounds/PlayMetrics.py "$log" --width $Width --height $Height --out (Join-Path $base 'Measures.json')
    if($LASTEXITCODE){throw 'The performance report was incomplete.'}
}
