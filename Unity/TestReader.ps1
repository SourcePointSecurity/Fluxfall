# Test the C# parser without loading Unity or changing game assets.
$ErrorActionPreference = 'Stop'
if (-not ('Fluxfall.EditorBridge.FluxTriReader' -as [type])) {
    Add-Type -Path (Join-Path $PSScriptRoot 'Assets/Editor/FluxTriReader.cs')
}
$folder = Join-Path $PSScriptRoot '../Content/Models'
$assets = @(Get-ChildItem -LiteralPath $folder -Filter '*.tri' -File)
if ($assets.Count -eq 0) { throw 'Missing mesh files' }
$required = @('rook','iris','brazier','dish')
foreach ($boss in 'eclipse','citadel') {
    foreach ($part in '_leg','_arm','_core','_body') { $required += $boss + $part }
}
foreach ($gun in 'vortex','breaker','needle','cyclone') {
    foreach ($part in '','_mag','_action','_preview') { $required += $gun + $part }
}
foreach ($name in $required) {
    if ($assets.BaseName -notcontains $name) { throw "Missing Eclipse model $name" }
}
$lengths = @{vortex_preview=.74;breaker_preview=.68;needle_preview=.98;cyclone_preview=.82}
$count = 0
foreach ($file in $assets) {
    $groups = [Fluxfall.EditorBridge.FluxTriReader]::Read($file.FullName)
    $volume = 0.0
    $height = -100.0
    $forward = -100.0
    $testLength = $lengths.ContainsKey($file.BaseName)
    foreach ($points in $groups.Values) {
        if ($points.Count % 3) { throw "Incomplete face in $file" }
        for ($i=0; $i -lt $points.Count; $i+=3) {
            $a=$points[$i]
            $b=$points[$i+1]
            $c=$points[$i+2]
            $volume += $a.X*($b.Y*$c.Z-$b.Z*$c.Y) + $a.Y*($b.Z*$c.X-$b.X*$c.Z) + $a.Z*($b.X*$c.Y-$b.Y*$c.X)
            $height = [math]::Max($height,[math]::Max($a.Y,[math]::Max($b.Y,$c.Y)))
            if ($testLength) {
                $forward = [math]::Max($forward,[math]::Max($a.Z,[math]::Max($b.Z,$c.Z)))
            }
            ++$count
        }
    }
    if ($testLength -and [math]::Abs($forward-$lengths[$file.BaseName]) -gt .001) {
        throw "Incorrect forward axis or muzzle position for $file"
    }
    if ($volume -le 0) { throw "Incorrect face winding in $file" }
    if ($file.BaseName -eq 'reactor' -and [math]::Abs($height - 1.6) -gt .0001) { throw "Incorrect up axis or units" }
}
Write-Output "Reader passed for $($assets.Count) files and $count triangles."
