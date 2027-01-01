param([string]$Folder="$PSScriptRoot\Releases\Production130\Windows",[switch]$TemporaryExtraction)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
$Folder=(Resolve-Path -LiteralPath $Folder).Path
New-Item -ItemType Directory -Force Saved/Verification | Out-Null
$pakTool="$HOME\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealPak.exe"
function Test-FluxBinary([string]$File,[bool]$Win64) {
    $reader=[IO.BinaryReader]::new([IO.File]::OpenRead($File))
    try {
        if($reader.ReadUInt16() -ne 0x5a4d){throw "Missing MZ header in $File"}
        $reader.BaseStream.Position=60
        $reader.BaseStream.Position=$reader.ReadUInt32()
        if($reader.ReadUInt32() -ne 17744){throw "Missing PE header in $File"}
        $machine=$reader.ReadUInt16()
        if($Win64 -and $machine -ne 34404){throw "Wrong PE architecture in $File"}
    } finally {$reader.Close()}
}
Test-FluxBinary "$Folder\Flux.exe" $true
Test-FluxBinary "$Folder\Flux\Binaries\Win64\Flux-Win64-Shipping.exe" $true
& "$PSScriptRoot\Rounds\CheckIdentity.ps1" -Binary "$Folder\Flux\Binaries\Win64\Flux-Win64-Shipping.exe"
$paks=@(Get-ChildItem -LiteralPath "$Folder\Flux\Content\Paks" -File -Filter '*.pak')
if ($paks.Count -ne 1 -or $paks[0].Name -cne 'Flux-Windows.pak'){throw 'Expected a single Flux-Windows.pak'}
$pak=$paks[0]
& $pakTool $pak.FullName -Test *> Saved/Verification/PakIntegrity.log
if ($LASTEXITCODE){throw 'Pak integrity test failed'}
& $pakTool $pak.FullName -List *> Saved/Verification/PakList.log
if ($LASTEXITCODE){throw 'Pak listing failed'}
$listing=(Get-Content Saved/Verification/PakList.log -Raw).Replace('\','/')
$required=@('Engine/Content/Maps/Entry.umap','Engine/Content/BasicShapes/Cube.uasset','Engine/Content/BasicShapes/Cylinder.uasset','Engine/Content/BasicShapes/BasicShapeMaterial.uasset','Engine/Content/EngineFonts/RobotoDistanceField.uasset','Flux/Content/Finish/M_Cladding.uasset','Flux/Content/Finish/M_Enamel.uasset','Flux/Content/Finish/M_Signal.uasset','Flux/Content/Finish/M_Corona.uasset','Flux/Content/Finish/M_Workshop.uasset','Flux/Content/Finish/M_ProofSurface.uasset','Flux/Content/Finish/M_Fathom.uasset','Flux/Content/Finish/T_Workshop.uasset','Engine/Content/BasicShapes/Plane.uasset','Engine/Content/BasicShapes/Sphere.uasset','Flux/Config/DefaultEngine.ini','Flux/Config/DefaultGame.ini')

if(!(Test-Path -LiteralPath 'Content/Models/CombatParts.ffg' -PathType Leaf)){throw 'Missing grouped armor and enemy mesh data'}
# Include each new surface, sky or effect asset in the packaged resource audit.
foreach($file in Get-ChildItem -LiteralPath "Content/Finish" -Filter '*.uasset' -File) {
    $item = "Flux/Content/Finish/" + $file.Name
    if ($required -notcontains $item) { $required += $item }
}
foreach($dir in 'Models','Audio','Portraits','Reels'){
    foreach($file in Get-ChildItem "Content/$dir" -File){
        $required+="Flux/Content/$dir/"+$file.Name
    }
}
# Each Cinder district looks up a numbered mesh at runtime. Check the
# complete set even when a source model went missing before the cook.
for ($district = 0; $district -lt 50; $district++) {
    $yard = 'Flux/Content/Models/outlands_yard_{0:D2}.tri' -f $district
    if ($required -cnotcontains $yard) { throw "Missing district model in source $yard" }
}
$inside=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($row in [regex]::Matches($listing, '(?im)Display:\s+"([^"\r\n]+)"\s+offset:')) {
    $path=$row.Groups[1].Value
    if (!$inside.Add($path)) {throw "Duplicate pak resource $path"}
}
$missing=@($required | Where-Object {!$inside.Contains($_)})
$expectedRaw=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach($entry in $required){
    if($entry -match '^Flux/Content/(Models|Audio|Portraits|Reels)/'){[void]$expectedRaw.Add($entry)}
}
foreach($entry in $inside){
    if($entry -match '^Flux/Content/(Models|Audio|Portraits|Reels)/' -and !$expectedRaw.Contains($entry)){
        throw "Unexpected raw asset in the Windows package $entry"
    }
}
if($missing.Count){throw ("Missing packaged resources "+($missing -join ', '))}
if($listing -match '\.sav"|/SaveGames/' -or (Get-ChildItem -LiteralPath $Folder -Recurse -File -Include *.sav,*.pdb | Where-Object Extension -in '.sav','.pdb')) {throw 'Private saves or debug symbols found'}
if(!(Test-Path "$Folder\Engine\Extras\Redist\en-us\vc_redist.x64.exe")){throw 'Missing prerequisites installer'}
foreach($entry in Get-Content "$Folder\Manifest_NonUFSFiles_Win64.txt"){
    $item=$entry.Split([char]9)[0]
    if(!(Test-Path -LiteralPath (Join-Path $Folder $item) -PathType Leaf)){throw "Missing loose file $item"}
}
$splash=Join-Path $Folder 'Flux/Content/Splash/Splash.png'
if(!(Test-Path -LiteralPath $splash -PathType Leaf) -or (Get-FileHash -LiteralPath $splash).Hash -ne (Get-FileHash -LiteralPath 'Content/Splash/Splash.png').Hash){throw 'Startup artwork was not staged intact'}
# A previous cook cannot provide a missing resource in a fresh directory.
$dest=Join-Path $PSScriptRoot ('Saved\Verification\Cook-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $dest -ErrorAction Stop | Out-Null
& $pakTool $pak.FullName -Extract $dest *> Saved/Verification/PakExtract.log
if($LASTEXITCODE){throw "Pak extraction failed"}
foreach($entry in $required){
    $file=Join-Path $dest $entry
    if(!(Test-Path -LiteralPath $file -PathType Leaf)){throw "Extraction missing $entry"}
    if($entry -match '\.(tri|pcm|png|ffg|ffr)$'){
        if((Get-FileHash $file).Hash -ne (Get-FileHash ($entry.Substring(5))).Hash){throw "Staged asset mismatch $entry"}
    }
}
# Do not print configuration values to the build transcript.
foreach($config in Get-ChildItem -LiteralPath "$dest\Flux\Config" -File -Filter '*.ini' -Recurse){
    if(Select-String -LiteralPath $config.FullName -Pattern '^\s*SecurityToken\s*=' -Quiet){
        throw "Local editor token in staged configuration $($config.Name)"
    }
}
# Inspect timestamps and image boundaries inside the actual extracted game.
python -B Rounds/StageReels.py --folder "$dest\Flux\Content\Reels" --thorough
if ($LASTEXITCODE) {throw 'Extracted preview catalog validation failed'}
$sourceVersion = @(Get-Content -LiteralPath 'Config/DefaultGame.ini' | Where-Object {$_ -match '^ProjectVersion='})
$cookedVersion = @(Get-Content -LiteralPath "$dest\Flux\Config\DefaultGame.ini" | Where-Object {$_ -match '^ProjectVersion='})
if ($sourceVersion.Count -ne 1 -or $cookedVersion.Count -ne 1 -or $sourceVersion[0] -cne $cookedVersion[0]) {
    throw 'Cooked project version differs from the current source'
}
if (!$TemporaryExtraction) { Set-Content -LiteralPath 'Saved/Verification/LastCook.txt' -Value $dest -Encoding UTF8 }
Write-Output ("Cooked " + $cookedVersion[0] + " in " + $inside.Count + " pak entries")
$inputConfig=Get-Content -LiteralPath "$dest\Flux\Config\DefaultInput.ini" -Raw
if ($inputConfig -notmatch '(?m)^\[InputPlatformSettings_Windows InputPlatformSettings\]\s*\r?\ninput\.DeviceMappingPolicy=3\s*$') {
    throw "Missing single-player controller mapping in packaged input configuration"
}
Write-Output 'Verified packaged Windows controller policy'
$engineConfig=Get-Content "$dest\Flux\Config\DefaultEngine.ini" -Raw
if($engineConfig -notmatch 'GlobalDefaultGameMode=/Script/Flux.FluxMode' -or $engineConfig -notmatch 'GameDefaultMap=/Engine/Maps/Entry'){throw "Incorrect start map or pawn configuration"}
"Validated Windows launcher, x64 executable, prerequisites, pak integrity and $($required.Count) required resources."
if ($TemporaryExtraction) {
    # Clean only this invocation's new scratch copy after every verification
    # succeeded. Retain previous cooks, failure evidence, saves and deliverables.
    $area = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot 'Saved\Verification')).Path
    $verified = (Resolve-Path -LiteralPath $dest).Path
    if ($verified -cne [IO.Path]::GetFullPath($dest) -or
        [IO.Path]::GetDirectoryName($verified) -cne $area -or
        [IO.Path]::GetFileName($verified) -cnotmatch '^Cook-[0-9a-f]{32}$') {
        throw 'Unexpected verification directory. Leaving it in place.'
    }
    if (((Get-Item -LiteralPath $verified -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) -or
        (Get-ChildItem -LiteralPath $verified -Recurse -Force -Attributes ReparsePoint | Select-Object -First 1)) {
        throw 'Unexpected link in the verification directory. Leaving it in place.'
    }
    $receipt = [ordered]@{ProjectVersion=$cookedVersion[0]; PakSHA256=(Get-FileHash -LiteralPath $pak.FullName).Hash;
        Resources=$required.Count; Entries=$inside.Count; Controls=$true; Reels=$true; PayloadMatch=$true}
    $receipt | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $area 'CookReceipt.json') -Encoding UTF8
    Remove-Item -LiteralPath $verified -Recurse -Force -ErrorAction Stop
    Write-Output 'Released the temporary verified extraction.'
}
