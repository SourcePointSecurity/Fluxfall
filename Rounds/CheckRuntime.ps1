# Static dependency and version check. The package is inspected as files.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Folder,
    [string]$Dumpbin='',
    [string]$Version=''
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $Folder).Path
if (!$Dumpbin) {
    $tool=Get-Command dumpbin.exe -ErrorAction SilentlyContinue
    if ($tool){$Dumpbin=$tool.Source}
    else {
        $programs=[Environment]::GetFolderPath('ProgramFilesX86')
        foreach ($base in $programs,$env:ProgramFiles){
            $pattern=Join-Path $base 'Microsoft Visual Studio\*\*\VC\Tools\MSVC\*\bin\Hostx64\x64\dumpbin.exe'
            $candidate=Get-ChildItem -Path $pattern -File -ErrorAction SilentlyContinue|Sort-Object FullName -Descending|Select-Object -First 1
            if ($candidate){$Dumpbin=$candidate.FullName;break}
        }
    }
}
if (!$Dumpbin -or !(Test-Path -LiteralPath $Dumpbin -PathType Leaf)){throw 'Use -Dumpbin with the VC tools path.'}
$shipping='Flux\Binaries\Win64\Flux-Win64-Shipping.exe'
$installer=Join-Path $root 'Engine\Extras\Redist\en-us\vc_redist.x64.exe'
if (!(Test-Path -LiteralPath $installer -PathType Leaf)){throw 'The VC runtime installer is absent.'}
$staged=@{}
foreach ($file in Get-ChildItem -LiteralPath $root -Recurse -File -Filter '*.dll') {
    $staged[$file.Name]=$file.FullName
}
$errorsFound=[Collections.Generic.List[string]]::new()
$seen=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$counts=@{Staged=0;System=0;Runtime=0;WinAPI=0}
foreach ($item in 'Flux.exe',$shipping) {
    $file=Get-Item -LiteralPath (Join-Path $root $item)
    $prod=$file.VersionInfo
    if ($item -eq $shipping) {
        if ($prod.ProductName -cne 'Fluxfall'){throw 'Wrong Windows product name'}
        if ($Version -and ($prod.ProductVersion -cne $Version -or $prod.FileVersion -cne $Version)){
            throw "Windows product version differs. Got $($prod.ProductVersion), expected $Version"
        }
        Write-Output ("Windows product "+$prod.ProductName+" "+$prod.ProductVersion)
    }
    $rows=& $Dumpbin /NOLOGO /DEPENDENTS $file.FullName
    if ($LASTEXITCODE){throw "Dependency table unavailable for $item"}
    $found=0
    foreach ($row in $rows) {
        if ($row -notmatch '^\s*([-+\w.]+\.dll)\s*$'){continue}
        $d=$Matches[1]
        $found++
        if (!$seen.Add($d)){continue}
        if ($staged.ContainsKey($d)){$counts.Staged++}
        elseif ($d -match '^(api|ext)-ms-win-'){$counts.WinAPI++}
        elseif ($d -match '^(msvcp|vcruntime|concrt)14\d(?:_\d+)?\.dll$'){$counts.Runtime++}
        elseif (Test-Path -LiteralPath (Join-Path ([Environment]::SystemDirectory) $d) -PathType Leaf){$counts.System++}
        else {$errorsFound.Add($d)}
    }
    if (!$found){throw "No imports detected for $item"}
}
foreach ($d in 'XINPUT1_4.dll','d3d12.dll','XAudio2_9.dll','libvorbis_64.dll','libvorbisfile_64.dll') {
    if (!$seen.Contains($d)){$errorsFound.Add("Expected import missing $d")}
}
if ($errorsFound.Count){throw ("Unresolved DLL or missing import in launcher or game "+($errorsFound -join ', '))}
Write-Output ("PASS "+$seen.Count+" unique direct and delayed DLLs across both executables. Package "+$counts.Staged+", Windows "+$counts.System+", VC runtime "+$counts.Runtime+", Windows API sets "+$counts.WinAPI)
