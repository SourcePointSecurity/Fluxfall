# Run one or more later Lifeline sorties from fresh, transient profiles.
# PASS confirms mission and save invariants. Check result=lift for a win.
[CmdletBinding()]
param(
    [ValidateRange(1,240)][int[]]$Stage = @(10,45,120),
    [ValidateRange(1,2000000000)][int]$Seed = 757,
    [ValidateSet(30,60,120)][int]$Rate = 30,
    [switch]$Lean,
    [switch]$Drift,
    [switch]$Learner,
    [switch]$RescuePilot,
    [switch]$CoachLances,
    [switch]$Shots,
    [switch]$ClassicStance,
    [switch]$ClassicPressure,
    [string]$Editor = "$env:USERPROFILE\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
)
Set-StrictMode -Version 3.0
$ErrorActionPreference='Stop'
if($Learner -and $Drift){throw 'Choose either Learner or Drift. Both replace the default aim policy.'}
if($CoachLances -and !$Learner){throw 'Use -CoachLances together with -Learner.'}
$root=(Get-Item -LiteralPath (Join-Path $PSScriptRoot '..')).FullName
$project=Join-Path $root 'Flux.uproject'
$folder=Join-Path $root ('Saved/Verification/Depth/'+[guid]::NewGuid().ToString('N'))
if (!(Test-Path -LiteralPath $project -PathType Leaf) -or !(Test-Path -LiteralPath $Editor -PathType Leaf)){
    throw 'Flux project and installed Unreal Editor are required'
}
if (!$Stage -or @($Stage|Sort-Object -Unique).Count -ne $Stage.Count){throw 'Choose distinct stage numbers.'}
New-Item -ItemType Directory -Path $folder | Out-Null
Write-Output "Isolated Lifeline tests at $folder"
$trips=0
$receipts=@()
foreach($wave in $Stage){
    $dir=Join-Path $folder ("Stage"+$wave)
    New-Item -ItemType Directory -Path $dir | Out-Null
    $file=Join-Path $folder ("Stage"+$wave+'.log')
    $flags=@(
        ('"'+$project+'"'),'-game','-Multiprocess','-NoGamepad','-DisablePlugins=XInputDevice',
        '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False',
        '-NoSound','-NoLiveCoding','-unattended','-NoSplash','-NoP4',
        '-RenderOffscreen','-UseFixedTimeStep',('-FPS='+$Rate),
        ('-abslog="'+$file+'"'),('-UserDir="'+$dir.Replace('\','/')+'/"'),
        '-FluxTest','-FluxTrial','-FluxLifeline',('-FluxLifelineDepth='+$wave),
        ('-FluxLifelineDepthSeed='+$Seed)
    )
    if($Lean){$flags+='-FluxLifelineLean'}
    if($Drift){$flags+='-FluxLifelineDrift'}
    if($Learner){$flags+='-FluxLifelineLearner'}
    if($ClassicPressure){$flags+='-ClassicLifelinePressure'}
    if($ClassicStance){$flags+='-ClassicLifelineStance'}
    if($RescuePilot){$flags+='-FluxLifelineRescuePilot'}
    if($CoachLances){$flags+='-FluxLifelineCoachLances'}
    if($Shots){
        $flags+=@('-FluxLifelineDepthShots','-windowed','-ResX=1920','-ResY=1080','-NoVSync')
    }else{
        $flags+='-NullRHI'
    }
    $task=Start-Process -FilePath $Editor -ArgumentList $flags -WorkingDirectory $root -WindowStyle Hidden -PassThru
    Write-Output "Stage $wave at $Rate Hz, editor process $($task.Id)"
    if(!$task.WaitForExit(660000)){
        if(!$task.HasExited){$task.Kill();$task.WaitForExit()}
        throw "Test timeout at $file"
    }
    if($task.ExitCode -ne 0 -or !(Test-Path -LiteralPath $file -PathType Leaf)){throw "Failed at $file"}
    $raw=Get-Content -LiteralPath $file -Raw
    if($raw -match 'Fatal error|Ensure condition failed|LogTemp: Error:|LogWindows: Error:|LogScript: Error:|Assertion failed|out of memory allocating'){
        throw "Unreal error at $file"
    }
    $first=[regex]::Matches($raw,'LifelineDepth begin [^\r\n]+')
    $end=[regex]::Matches($raw,'LifelineDepth complete [^\r\n]+')
    if($first.Count -ne 1 -or $end.Count -ne 1){throw "Mission records at $file"}
    $head=$first[0].Value.TrimEnd()
    $line=$end[0].Value.TrimEnd()
    $kind=[int]$Lean.IsPresent
    $delay=[int]$Drift.IsPresent
    if(!$head.StartsWith("LifelineDepth begin wave=$wave lean=$kind drift=$delay seed=$Seed ") -or
       $line -notmatch "^LifelineDepth complete PASS wave=$wave lean=$kind result=(lift|timeout|wipe|fall) drift=$delay .+ writes=0$"){
       throw "Outcome mismatch at $file"
    }
    if($line -match ' result=lift '){$trips++}
    if(@(Get-ChildItem -LiteralPath $dir -Filter '*.sav' -File -Recurse).Count){throw 'Unexpected disk save'}
    $receipts+=@('--depth-log',$file)
    Write-Output $head
    $aim=[regex]::Matches($raw,'LifelineDepth control [^\r\n]+')
    $items=[regex]::Matches($raw,'LifelineDepth retention [^\r\n]+')
    if($aim.Count -ne 1 -or $items.Count -ne 1){throw "Missing controls or gear receipt at $file"}
    $trip=[regex]::Matches($raw,'LifelineDepth circuit [^\r\n]+')
    if($trip.Count -ne 1){throw "Missing circuit receipt at $file"}
    $mode=[int]$Learner.IsPresent
    if(!$aim[0].Value.StartsWith("LifelineDepth control wave=$wave learner=$mode ")){throw "Unexpected controls at $file"}
    Write-Output $aim[0].Value.TrimEnd()
    $lesson=[regex]::Matches($raw,'LifelineDepth lesson [^\r\n]+')
    $coached=[int]$CoachLances.IsPresent
    if($lesson.Count -ne 1 -or !$lesson[0].Value.StartsWith("LifelineDepth lesson wave=$wave coached=$coached ")){
        throw "Missing lance lesson record at $file"
    }
    Write-Output $lesson[0].Value.TrimEnd()
    Write-Output $items[0].Value.TrimEnd()
    Write-Output $trip[0].Value.TrimEnd()
    $deck=[regex]::Matches($raw,'LifelineDepth deck [^\r\n]+')
    if($deck.Count -ne 1 -or !$deck[0].Value.StartsWith("LifelineDepth deck wave=$wave ")){
        throw "Missing lift steering record at $file"
    }
    Write-Output $deck[0].Value.TrimEnd()
    $posture=[regex]::Matches($raw,'LifelineDepth posture [^\r\n]+')
    $eased=[int](!$ClassicStance)
    if($posture.Count -ne 1 -or !$posture[0].Value.StartsWith("LifelineDepth posture wave=$wave eased=$eased ")){
        throw "Missing stance comparison at $file"
    }
    Write-Output $posture[0].Value.TrimEnd()
    $approach=[regex]::Matches($raw,'LifelineDepth approach [^\r\n]+')
    $policy=[int]$RescuePilot.IsPresent
    if($approach.Count -ne 1 -or !$approach[0].Value.StartsWith("LifelineDepth approach wave=$wave rescuePilot=$policy ")){
        throw "Missing return policy record at $file"
    }
    Write-Output $approach[0].Value.TrimEnd()
    if($Shots){
        $evidence=Join-Path $dir 'Saved/Screenshots'
        $clips=[regex]::Matches($raw,'LifelineDepth moment wave=\d+ id=[1-7] t=[\d.]+ name=(LifelineDepth-[0-9]{2}-[A-Za-z]+\.png)')
        if(!$clips.Count){throw "Missing screenshots at $file"}
        foreach($record in $clips){
            $image=Join-Path $evidence $record.Groups[1].Value
            if(!(Test-Path -LiteralPath $image -PathType Leaf) -or (Get-Item -LiteralPath $image).Length -lt 1024){
                throw "Incomplete capture at $image"
            }
        }
        Write-Output "$($clips.Count) captures in $evidence"
    }
    $measure=[regex]::Matches($raw,'LifelineDepth pressure [^\r\n]+')
    if($measure.Count -ne 1){throw "Missing pressure receipt at $file"}
    Write-Output $measure[0].Value.TrimEnd()
    Write-Output $line
}
python -B (Join-Path $PSScriptRoot 'LifelineCheck.py') @receipts
if ($LASTEXITCODE){throw "Inconsistent route, gear or progress at $folder"}
Write-Output "LifelineDepth passed $($Stage.Count) sorties, $trips extractions"
