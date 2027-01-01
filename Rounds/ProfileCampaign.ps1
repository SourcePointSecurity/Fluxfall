param(
    [ValidateSet('FirstLight','Gunplay','MotionAudit','Impact','Horizon','Concourse','Regalia','Portraits','FieldKit','PadJourney','Argent','Campaign','Expedition','Swarm','Outlands','Lifeline','LifelineFive','LifelineFinal','Crossing','Keelworks','Roster','OutlandsLine','Mainsail','LifelineOps')]
    [string]$Scenario='FirstLight',
    [ValidateRange(960,4096)][int]$Width=1920,
    [ValidateRange(540,2160)][int]$Height=1080,
    [ValidateSet(0,20,24,30,45,60,90,120,144,165,240)][int]$Rate=0,
    [ValidateSet('Standard','Detail','Auto60','Auto90','Auto120')][string]$Quality='Standard',
    [ValidateRange(-1,15)][int]$Adapter=-1,
    [switch]$Classic,
    [switch]$NoTiming,
    [switch]$ClassicCourtLookahead,
    [switch]$ClassicCourtMesh,
    [switch]$ClassicCourtHost
)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
# The input recordings have a reference tick rate. Keep renderer timing
# independent of that rate. The profile does not cap wall-clock frame times.
$journeys=@{
    Campaign=@('HarborRun',30,'-FluxHarborRun -FluxRoute=0 -FluxSiege')
    Expedition=@('HarborRun',30,'-FluxHarborRun -FluxRoute=1 -FluxSiege')
    Swarm=@('HarborRun',30,'-FluxHarborRun -FluxRoute=2 -FluxSiege')
    Outlands=@('FluxLinePlay',30,'-FluxHarborRun -FluxSiege -FluxRoute=4 -FluxHarborClass=97 -FluxHarborWorld=75037 -FluxLinePlay')
    Lifeline=@('LifelineDepth',30,'-FluxLifeline -FluxLifelineDepth=1 -FluxLifelineLearner')
    LifelineFive=@('LifelineDepth',30,'-FluxLifeline -FluxLifelineDepth=5 -FluxLifelineLearner')
    LifelineFinal=@('LifelineDepth',30,'-FluxLifeline -FluxLifelineDepth=120 -FluxLifelineLearner')
    Crossing=@('Crossing',30,'-FluxBreakshoreTrial -FluxCrossingTrial')
    Keelworks=@('Keelworks',30,'-FluxDeck -FluxDeckReview -FluxDeckKeels')
    Roster=@('OperatorWall',60,'-FluxDeck -FluxDeckReview -FluxDeckWall')
    OutlandsLine=@('FluxLine',60,'-FluxOutlands -FluxOutlandsLine')
    Mainsail=@('Mainsail',30,'-FluxOutlands -FluxMainsail')
    LifelineOps=@('LifelineTrial',60,'-FluxLifeline -FluxAllGuests -FluxLifelineBudget')
}
$fixture=$journeys[$Scenario]
if(!$Rate) { $Rate=if($fixture){$fixture[1]}elseif($Scenario -eq 'FirstLight'){30}else{60} }
if($fixture -and ($Rate -ne $fixture[1] -or $Classic)){throw "This replay requires its default rate and rules."}
if($Scenario -eq 'FirstLight' -and $Rate -ne 30){throw 'The campaign fixture runs at 30 simulated ticks per second.'}
if($Classic -and $Scenario -in 'FirstLight','PadJourney'){throw 'No classic mode for that trial.'}
$engine = "$HOME\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
if (!(Test-Path -LiteralPath $engine -PathType Leaf)){throw 'Set the UnrealEditor.exe path for this machine.'}
$stamp=(Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss-fff')
$desc="${Width}x${Height}-$Rate-$Quality"
$base=Join-Path (Get-Location).Path "Saved\FrameReviews\$Scenario-$desc-$stamp"
if(Test-Path -LiteralPath $base){throw 'Another capture already uses this session.'}
New-Item -ItemType Directory -Path $base|Out-Null
$log=Join-Path $base 'Trace.log'
$variant=switch($Scenario){
    'Horizon'     {'HorizonKit'}
    'MotionAudit' {'CombatMotion'}
    default       {$Scenario}
}
$flags=if($fixture){'-FluxTrial '+$fixture[2]}else{"-FluxTrial -Flux$Scenario"}
if($Adapter -ge 0){$flags+=" -graphicsadapter=$Adapter"}
if($Quality -ne 'Standard'){
    $flags+=' -FluxAperture -FluxGrade=2 -FluxEdges=3'
    if($Quality.StartsWith('Auto')){$flags+=' -FluxAutoScale='+$Quality.Substring(4)}
}
if (!$NoTiming) { $flags+=' -FluxPlayMetrics' }
if ($ClassicCourtLookahead) { $flags+=' -ClassicCourtLookahead' }
if ($ClassicCourtMesh) { $flags+=' -ClassicCourtMesh' }
if ($ClassicCourtHost) { $flags+=' -ClassicCourtHost' }
if ($Classic) {
    $flags+=" -Classic$variant"
    if($Scenario -eq 'Portraits'){$flags+=' -ClassicLacquer'}
}
$marker=if($fixture){$fixture[0]}elseif ($Scenario -eq 'Argent'){'Gauntlets'}else{$Scenario}
$procargs = '"{0}\Flux.uproject" -game -Multiprocess -NoGamepad -DisablePlugins=XInputDevice -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False -unattended -NoSplash -UseFixedTimeStep -FPS={1} -windowed -ResX={2} -ResY={3} -RenderOffscreen -NoVSync -NoSound -NoLiveCoding -abslog="{4}" -UserDir="{5}/" {6}' -f (Get-Location).Path,$Rate,$Width,$Height,$log,$base.Replace('\','/'),$flags
Write-Output "Trial log $log"
$process=Start-Process -FilePath $engine -WindowStyle Hidden -ArgumentList $procargs -PassThru
if(!$process.WaitForExit(1200000)){
    if(!$process.HasExited){$process.Kill();$process.WaitForExit()}
    throw "Editor timed out. Check $log"
}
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
