# Restore a locally prepared Fluxfall ZIP and check the files without starting Flux.exe.
# Source also recompiles the Shipping target with the installed Unreal toolchain.
[CmdletBinding()]
param(
    [ValidateSet('source','windows')][string]$Kind = 'source',
    [string]$Engine = "$HOME\Epic Games\UE_5.9\Engine",
    [ValidateRange(1,8)][int]$Parallel = 2
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath (Split-Path -Parent $PSScriptRoot)).ProviderPath
Push-Location -LiteralPath $root
$created = $false
try {
    $version = [regex]::Match((Get-Content -LiteralPath 'Rounds\Editions.py' -Raw), '(?m)^VERSION *= *"(\d+\.\d+\.\d+)"[ \t]*\r?$')
    if (!$version.Success) { throw 'Missing Fluxfall version.' }
    $release = 'Fluxfall-' + $version.Groups[1].Value
    if ($Kind -eq 'source') {
        $batch = Join-Path $Engine 'Build\BatchFiles\Build.bat'
        if (!(Test-Path -LiteralPath $batch -PathType Leaf)) { throw 'Provide -Engine with the path to the UE 5.9 Engine folder.' }
        $archive = Join-Path $root ($release + '-Source.zip')
        # The Shipping-only build uses a pair of PCHs plus its linker output.
        $scratch = 4GB
    } else {
        $archive = Join-Path $root ($release + '-Windows-x64.zip')
        $scratch = 256MB
    }
    foreach ($required in $archive,($archive + '.sha256')) {
        if (!(Test-Path -LiteralPath $required -PathType Leaf)) { throw "Missing $required" }
    }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [System.IO.Compression.ZipFile]::OpenRead($archive)
    try {
        $bytes = [long]($zip.Entries | Measure-Object -Property Length -Sum).Sum
        $count = $zip.Entries.Count
    } finally {
        $zip.Dispose()
    }
    if ($bytes -le 0 -or $count -le 0) { throw 'Empty archive.' }
    $volume = [IO.DriveInfo]::new([IO.Path]::GetPathRoot($root))
    $minimum = $bytes + $scratch + 3GB
    if ($volume.AvailableFreeSpace -lt $minimum) {
        throw ('Clean restore needs at least {0:N1} GiB free on the project drive.' -f ($minimum / 1GB))
    }
    $saved = Join-Path $root 'Saved'
    if (!(Test-Path -LiteralPath $saved)) {
        New-Item -ItemType Directory -Path $saved | Out-Null
    }
    $area = Get-Item -LiteralPath $saved -Force
    if (!$area.PSIsContainer -or $area.FullName -cne $saved -or ($area.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw 'Unexpected Saved directory.'
    }
    $work = Join-Path $saved ('Restore-' + [guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $work | Out-Null
    $created = $true
    $fresh = Join-Path $work 'Build'
    Write-Output ("Restoring $Kind from $count archive entries with independent digest readback.")
    python -B Rounds/ReleaseAudit.py $Kind --archive $archive --extract $fresh
    if ($LASTEXITCODE) { throw 'Archive verification or readback failed.' }
    if ($Kind -eq 'source') {
        if ((Test-Path -LiteralPath (Join-Path $fresh 'Binaries')) -or (Test-Path -LiteralPath (Join-Path $fresh 'Intermediate'))) {
            throw 'This is not a clean source release.'
        }
        if ($volume.AvailableFreeSpace -lt ($scratch + 3GB)) { throw 'Insufficient free space for a fresh build.' }
        Push-Location -LiteralPath $fresh
        try {
            $project = Join-Path $fresh 'Flux.uproject'
            & $batch Flux Win64 Shipping "-Project=$project" -WaitMutex -NoHotReloadFromIDE -NoUBA "-MaxParallelActions=$Parallel" -ForceUnity -DisableAdaptiveUnity
            if ($LASTEXITCODE) { throw 'Clean Shipping compilation failed.' }
            $receipt = Get-Content -LiteralPath 'Binaries\Win64\Flux-Win64-Shipping.target' -Raw | ConvertFrom-Json
            if ($receipt.TargetName -cne 'Flux' -or $receipt.Platform -cne 'Win64' -or $receipt.Configuration -cne 'Shipping' -or
                $receipt.TargetType -cne 'Game' -or $receipt.Launch -cne '$(ProjectDir)/Binaries/Win64/Flux-Win64-Shipping.exe') {
                throw 'Incorrect build target or Windows launch path in restored project.'
            }
            & (Join-Path $fresh 'Rounds\CheckIdentity.ps1')
            Write-Output "PASS clean $release Shipping compilation and executable identity."
        } finally {
            Pop-Location
        }
    } else {
        $installed = Join-Path $fresh $release
        & (Join-Path $PSScriptRoot 'CheckIdentity.ps1') -Binary (Join-Path $installed 'Flux\Binaries\Win64\Flux-Win64-Shipping.exe')
        & (Join-Path $PSScriptRoot 'CheckRuntime.ps1') -Folder $installed -Version $version.Groups[1].Value
        Write-Output "PASS restored $release launcher and binary dependency inspection."
    }
} finally {
    Pop-Location
    if ($created) {
        $actual = (Resolve-Path -LiteralPath $work).ProviderPath
        if ($actual -cne $work -or [IO.Path]::GetFullPath($work) -cne $work -or
            [IO.Path]::GetDirectoryName($actual) -cne (Join-Path $root 'Saved') -or
            [IO.Path]::GetFileName($actual) -cnotmatch '^Restore-[0-9a-f]{32}$' -or
            ((Get-Item -LiteralPath $saved -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) -or
            ((Get-Item -LiteralPath $actual -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) -or
            (Get-ChildItem -LiteralPath $actual -Force -Recurse -Attributes ReparsePoint | Select-Object -First 1)) {
            throw 'Unexpected verification directory or link. Leaving it in place.'
        }
        Remove-Item -LiteralPath $actual -Recurse -Force
        Write-Output 'Removed the temporary restore created by this check.'
    }
}
