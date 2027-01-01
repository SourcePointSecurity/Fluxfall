param([switch]$SkipCompile,[string]$Output='Releases/Production130',[switch]$KeepExtraction)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
$ue="$HOME\Epic Games\UE_5.9\Engine"
$folder=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot $Output))
$project="-project=$PSScriptRoot\Flux.uproject"
python -B Rounds/StageReels.py
if ($LASTEXITCODE) {throw 'Missing or malformed in-game demonstration before packaging.'}
python -B Art/CombatParts.py --verify
if ($LASTEXITCODE) {throw 'Rebuild the combat mesh group with python -B Art/CombatParts.py before packaging.'}
if(!$SkipCompile){
    foreach($target in @('FluxEditor','Flux')){
        $configuration=if($target -eq 'Flux'){'Shipping'}else{'Development'}
        & "$ue\Build\BatchFiles\Build.bat" $target Win64 $configuration $project -WaitMutex -NoHotReloadFromIDE -NoUBA -MaxParallelActions=4
        if ($LASTEXITCODE) {throw "$target compile failed"}
    }
}
& "$PSScriptRoot\Rounds\CheckIdentity.ps1"
# UAT cleans its staging directory. Never hand it an existing release.
foreach ($platform in 'Windows','WindowsDebug') {
    if(Test-Path -LiteralPath (Join-Path $folder $platform)){throw 'Choose a fresh Output directory to avoid mixing builds.'}
}
New-Item -ItemType Directory -Force Saved/Verification | Out-Null
$log="$PSScriptRoot\Saved\Verification\WindowsShipping.log"
& "$ue\Build\BatchFiles\RunUAT.bat" BuildCookRun $project -noP4 -platform=Win64 -clientconfig=Shipping -cook -map=/Engine/Maps/Entry -unattended -skipbuildeditor -NoCompileEditor -skipbuild -stage -pak -compressed "-stagingdirectory=$folder" -prereqs -nodebuginfo -utf8output *> $log
if ($LASTEXITCODE) {Get-Content $log -Tail 22;throw 'Windows packaging failed'}
if(Select-String -Path $log -Pattern 'Failed to compile Material|doesn.t have a valid ShaderMap|Fatal error:'){throw 'Shader or runtime errors in cook log'}
& "$PSScriptRoot\VerifyPackage.ps1" -Folder "$folder\Windows" -TemporaryExtraction:(!$KeepExtraction)
