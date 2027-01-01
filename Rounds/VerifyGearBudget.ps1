# Measure the rendered equip and action timings. Each take gets its own offscreen
# editor process and settings. Never launch the distributable Windows game.
[CmdletBinding()]
param(
    [ValidateRange(0,15)][int]$GraphicsAdapter = 0,
    [ValidateSet(60,90,120,144)][int]$Pace = 60,
    [switch]$ReversePair,
    [switch]$BladesOnly,
    [switch]$GunsOnly,
    [switch]$PrimerOnly,
    [switch]$ReverseGuns,
    [string]$Editor = "$env:USERPROFILE\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
)
Set-StrictMode -Version 3.0
$ErrorActionPreference="Stop"
$root=(Get-Item -LiteralPath (Join-Path $PSScriptRoot '..')).FullName
$project=Join-Path $root 'Flux.uproject'
$parser=Join-Path $PSScriptRoot 'ArsenalFeel.py'
$folder=Join-Path $root ('Saved/Verification/Gear/'+[guid]::NewGuid().ToString('N'))
if(!(Test-Path -LiteralPath $project -PathType Leaf) -or !(Test-Path -LiteralPath $Editor -PathType Leaf)){
    throw 'Flux project and installed Unreal Editor are required'
}
New-Item -ItemType Directory -Path $folder | Out-Null
Write-Output "Rendered gear run at $folder (pace $Pace, fixed 60)"
function Measure-FluxRenderedGear([string]$Name,[string]$Settings){
    $dir=Join-Path $folder $Name
    New-Item -ItemType Directory -Path $dir | Out-Null
    $file=Join-Path $folder ($Name+'.log')
    $flags=@(
        ('"'+$project+'"'),'-game','-Multiprocess','-NoGamepad','-DisablePlugins=XInputDevice',
        '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False',
        '-windowed','-ResX=1280','-ResY=720','-NoVSync',('-FluxPace='+$Pace),
        '-RenderOffscreen','-UseFixedTimeStep','-FPS=60',('-graphicsadapter='+$GraphicsAdapter),
        '-NoSound','-NoLiveCoding','-unattended','-NoSplash','-NoP4',
        ('-abslog="'+$file+'"'),('-UserDir="'+$dir.Replace('\','/')+'/"'),
        '-FluxTrial','-FluxGearBudget',$Settings
    )
    $task=Start-Process -FilePath $Editor -ArgumentList $flags -WorkingDirectory $root -WindowStyle Hidden -PassThru
    Write-Output "$Name editor process $($task.Id)"
    if(!$task.WaitForExit(900000)){
        # A private test process cannot outlive the replay budget.
        if(!$task.HasExited){ $task.Kill(); $task.WaitForExit() }
        throw "Time limit in $Name at $file"
    }
    if($task.ExitCode -ne 0 -or !(Test-Path -LiteralPath $file -PathType Leaf)){throw "Failed $Name at $file"}
    $entry=@(Select-String -LiteralPath $file -Pattern '(Armature|Atelier) complete (PASS|FAIL)')
    if(!$entry -or $entry.Count -ne 1 -or $entry[0].Line -notlike '*complete PASS*'){
        throw "Missing receipt $file"
    }
    Write-Output $entry[0].Line
}
function Compare-FluxRenderedGear([int]$First,[bool]$Reverse){
    $flags="-FluxArmature -ArmatureStart=$First -ArmatureTake=2"
    if($Reverse){
        Measure-FluxRenderedGear "Ready$First" $flags
        Measure-FluxRenderedGear "Classic$First" "$flags -ClassicBladeDraw"
    }else{
        Measure-FluxRenderedGear "Classic$First" "$flags -ClassicBladeDraw"
        Measure-FluxRenderedGear "Ready$First" $flags
    }
    python -B $parser --compare-blades (Join-Path $folder "Classic$First.log") (Join-Path $folder "Ready$First.log")
    if($LASTEXITCODE){throw 'Blade comparison failed'}
}
if($BladesOnly -and ($GunsOnly -or $PrimerOnly)){throw 'Choose one group, or neither to run both'}
if(!$GunsOnly -and !$PrimerOnly){
    Compare-FluxRenderedGear 24 $false
    if($ReversePair){Compare-FluxRenderedGear 28 $true}
}
if(!$BladesOnly){
    $guns='-FluxAtelier -AtelierStart=134 -AtelierTake=34'
    # The optional material pair keeps mesh and house previews in both halves.
    $label='ClassicGuns'
    $control='-ClassicGunDraw'
    $comparison='--compare-guns'
    if($PrimerOnly){
        $label='NoPrimer'
        $control='-ClassicGunPrimer'
        $comparison='--compare-primer'
    }
    if($ReverseGuns){
        Measure-FluxRenderedGear 'Shooting' $guns
        Measure-FluxRenderedGear $label "$guns $control"
    }else{
        Measure-FluxRenderedGear $label "$guns $control"
        Measure-FluxRenderedGear 'Shooting' $guns
    }
    python -B $parser $comparison (Join-Path $folder "$label.log") (Join-Path $folder 'Shooting.log')
    if($LASTEXITCODE){throw 'Gun measurement failed'}
}
Write-Output 'Gear measurements complete'
