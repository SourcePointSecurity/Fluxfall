# Read the Windows resource without launching the game. Check both builds and staged copies.
[CmdletBinding()]
param([string]$Binary = '')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (!$Binary) {
    $Binary = Join-Path $root 'Binaries\Win64\Flux-Win64-Shipping.exe'
}
function Read-FluxVersionField([string]$Source, [string]$Expression) {
    $body = Get-Content -Raw -LiteralPath (Join-Path $root $Source)
    $found = [regex]::Matches($body,$Expression)
    if ($found.Count -ne 1) { throw "Expected exactly one release version in $Source." }
    return $found[0].Groups[1].Value
}
$version = Read-FluxVersionField 'Rounds\Editions.py' '(?m)^VERSION *= *"([0-9]+\.[0-9]+\.[0-9]+)"[ \t]*\r?$'
$target = Read-FluxVersionField 'Source\Flux.Target.cs' '(?m)^[ \t]*if[ \t]*\([^\r\n]*UnrealTargetConfiguration\.Shipping\)[ \t]*BuildVersion *= *"([^"]+)";'
$config = Read-FluxVersionField 'Config\DefaultGame.ini' '(?m)^ProjectVersion=([0-9.]+)[ \t]*\r?$'
if ($target -cne $version -or $config -cne "$version.0") {
    throw "Fluxfall version mismatch. Handbook $version, Unreal target $target, project $config."
}
$file = Get-Item -LiteralPath $Binary
$resource = $file.VersionInfo
if ($resource.ProductName -cne 'Fluxfall' -or $resource.FileVersion -cne $version -or $resource.ProductVersion -cne $version) {
    throw "Rebuild Shipping. Expected Fluxfall $version, received $($resource.ProductName) file $($resource.FileVersion) product $($resource.ProductVersion)."
}
Write-Output "PASS Fluxfall $version for the Windows file, product, Unreal target, project and player guide."
