@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Fluxfall Highwater 1.2.1. Readable Windows developer project installer.
rem Put this file in a writable folder. Run it again to resume. No admin needed.
set "FLUX_PACKAGE=%~f0"
set "FLUX_ACTION=%~1"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $f=[IO.File]::ReadAllText($env:FLUX_PACKAGE); $a=$f -split '(?m)^# BEGIN HIGHWATER\r?$'; if($a.Length -ne 2){throw 'Incomplete installer'}; & ([scriptblock]::Create($a[1]))"
set "result=%errorlevel%"
if not defined FLUX_NO_PAUSE pause
exit /b %result%

# BEGIN HIGHWATER
$ErrorActionPreference='Stop'
$project=$true
$edition='developer project'
$archive='Fluxfall-1.2.1-Source.zip'
$folder='Fluxfall-1.2.1-Project'
$partBytes=805306368L
$total=12544620065L
$final='677bb2c538c78498e6e44ea2298f5c168e25bfb54cb6be4ad568f9cf25a20768'
$space=27432728981L
$prefix=''
$url='https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.2.1/'
$digests=@(
    'a1798461764d3eb54e2a84aeb08830e2734c08f2c9d0985d0c6b5101eab157dd'
    'ccc3be9b9de9f30e724f39c85da07f7b8f017f092fc9c3f6ee525ea40995b3b3'
    '2454022507faff97ec73e9fb71841cc34bb0534121eb80be590748aa8cbe5bd4'
    'de30451618982408a2b8d433ca471f3db3c3222e9b084cc01b5fc108f647c56d'
    '819e0c24e374bd13f8b966098dc520cec1002100e80e787b6948ad477aa0f5eb'
    'b9d29c529c147303ad292d81e1c9ddb100b5816196916399359c851b16d46a62'
    '519fb1dcd538e356daba9b40643458c5dc3ef625e914949482d150ee56746ce5'
    '5d2ce0dce4a309e727ac58d9895e8296730c39695ed07bbd85c441df4c3ea3f0'
    '244466fadd399689576cfec9fec7e0f245dd87bbaef05a5623431d4d91d8227e'
    '8e892e8b99fe947c63f72b767b9a291d2b0bebd52cf1a3716fd63578269a9efa'
    'b68f332dcd7298912696f6212e8db7c1d16331013c2e01c92a9a4479f5102027'
    'd090b18482e7619bfd12872d50709f0f2d2179ab5c1d81064c460d33360ce860'
    'e731b0fc37d91624adf1920fc5d969990cb5a71113ee933b653acfe51b81502b'
    '4e3d59a6aead57183db30c9e81a7db5e022d9634379c2ab5ea9e56b58b9148e7'
    '667dcd0f58afdeb9e2df885e8d5051827e08350be73ffe17b044678838368daa'
    '4d3b74c3cf389d03724e4a700d708351e1cb46ae528a75c4997f79b4fa0fff4e'
)
$root=[IO.Path]::GetDirectoryName($env:FLUX_PACKAGE)
$restore=$env:FLUX_ACTION -eq '/restore'
$target=if($restore){$root}else{Join-Path $root $folder}
$cache=Join-Path $root ('.'+$folder+'.transfer')
$assembled=Join-Path $cache $archive
$curl=Join-Path $env:SystemRoot 'System32\curl.exe'
$lock=$null

function Confirm-SafePath([string]$path){
    $i=[IO.Path]::GetFullPath($path)
    if(!$i.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase) -and !$i.Equals($root,[StringComparison]::OrdinalIgnoreCase)){throw 'File is outside the selected folder.'}
    while($i.Length -ge $root.Length){
        if([IO.File]::Exists($i) -or [IO.Directory]::Exists($i)){
            if(([IO.File]::GetAttributes($i) -band [IO.FileAttributes]::ReparsePoint) -ne 0){throw ('Linked location. Use a different folder. '+$i)}
        }
        if($i -eq $root){break}
        $i=[IO.Path]::GetDirectoryName($i)
    }
}

function Get-FileDigest([string]$path){
    $stream=[IO.File]::OpenRead($path)
    $sha=[Security.Cryptography.SHA256]::Create()
    try{return [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant()}
    finally{$stream.Dispose();$sha.Dispose()}
}

function Get-EntryDigest($entry){
    $stream=$entry.Open()
    $sha=[Security.Cryptography.SHA256]::Create()
    try{return [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant()}
    finally{$stream.Dispose();$sha.Dispose()}
}

function Confirm-Bytes([string]$path,[long]$size,[string]$wanted){
    if(![IO.File]::Exists($path)){return $false}
    $item=Get-Item -LiteralPath $path -Force
    return ($item.Length -eq $size -and (Get-FileDigest $path) -eq $wanted)
}

function Add-Part([string]$inputPath,[string]$outPath){
    $s=[IO.File]::OpenRead($inputPath)
    try{
        $w=[IO.File]::Open($outPath,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::None)
        try{$s.CopyTo($w,4194304);$w.Flush($true)}finally{$w.Dispose()}
    }finally{$s.Dispose()}
}

function Get-SourceZip {
    # Optional read-only offline copy for project checkouts on another drive.
    if($restore -and $project -and $env:FLUXFALL_PROJECT_ARCHIVE){
        $sourcePath=$env:FLUXFALL_PROJECT_ARCHIVE
        if($sourcePath -notmatch '^[a-zA-Z]:[\\/]' -or $sourcePath.Substring(2).Contains(':')){throw 'Set FLUXFALL_PROJECT_ARCHIVE to an absolute local path.'}
        $sourcePath=[IO.Path]::GetFullPath($sourcePath)
        if([IO.Path]::GetFileName($sourcePath) -ne $archive -or ![IO.File]::Exists($sourcePath)){throw ('The offline archive must be '+$archive+'.')}
        if([IO.DriveInfo]::new([IO.Path]::GetPathRoot($sourcePath)).DriveType -notin 'Fixed','Removable'){throw 'Use a local disk for the project archive.'}
        if(([IO.File]::GetAttributes($sourcePath) -band [IO.FileAttributes]::ReparsePoint) -ne 0){throw 'Choose the actual project ZIP.'}
        Write-Host 'Verifying the offline project archive...'
        if(!(Confirm-Bytes $sourcePath $total $final)){throw 'The offline copy differs from the advertised project. Check the SHA-256 hash.'}
        return $sourcePath
    }
    $local=Join-Path $root $archive
    Confirm-SafePath $local
    if([IO.File]::Exists($local)){
        if(!(Confirm-Bytes $local $total $final)){throw ('The local copy of '+$archive+' has a different checksum. Choose a new folder.')}
        return $local
    }
    Confirm-SafePath $assembled
    if([IO.File]::Exists($assembled)){
        Write-Host 'Checking your previous download...'
        if(Confirm-Bytes $assembled $total $final){return $assembled}
        $seen=(Get-Item -LiteralPath $assembled -Force).Length
        if($seen -ge $total){throw ('The completed download is damaged. Move '+$cache+' aside and try again.')}
        # Only append verified complete parts. A previous interrupted append
        # can leave the end of the last part incomplete in the private cache.
        $kept=$seen-($seen % $partBytes)
        if($kept -lt $seen){
          $file=[IO.File]::OpenWrite($assembled)
          try{$file.SetLength($kept)}finally{$file.Dispose()}
        }
    }else{$kept=0L}
    for($i=0;$i -lt $digests.Count;$i++){
        if($kept -ge ($i+1)*$partBytes){continue}
        $name=$archive+'.'+($i+1).ToString('000')
        $need=[math]::Min($partBytes,$total-$i*$partBytes)
        $manual=Join-Path $root $name
        $piece=Join-Path $cache ($name+'.partial')
        Confirm-SafePath $piece
        Confirm-SafePath $manual
        Write-Host ('Part '+($i+1)+' of '+$digests.Count+'   '+$name)
        if([IO.File]::Exists($manual)){
            if(!(Confirm-Bytes $manual $need $digests[$i])){throw ('Check the local file '+$name+' and try again.')}
            Add-Part $manual $assembled
            continue
        }
        if(![IO.File]::Exists($curl)){throw 'curl.exe is unavailable. Download all the numbered parts beside this file, then run it again.'}
        if(![IO.File]::Exists($piece) -or (Get-Item -LiteralPath $piece).Length -lt $need){
            & $curl -q --fail --location --proto '=https' --proto-redir '=https' --retry 4 --connect-timeout 30 --speed-limit 1024 --speed-time 90 --continue-at - --output $piece ($url+$name)
            if($LASTEXITCODE -ne 0){throw ('Transfer paused. Run this file again to resume part '+($i+1)+'.')}
        }
        if(!(Confirm-Bytes $piece $need $digests[$i])){
            throw ('Unexpected data in '+$piece+'. Move that file aside before retrying.')
        }
        Add-Part $piece $assembled
        [IO.File]::Delete($piece)
    }
    Write-Host 'Verifying the complete archive...'
    if(!(Confirm-Bytes $assembled $total $final)){throw ('Archive checksum failed. Move '+$cache+' aside before trying again.')}
    return $assembled
}

function Get-RelativeName($entry){
    if(!$entry.FullName.StartsWith($prefix,[StringComparison]::Ordinal)){throw 'Unexpected archive prefix.'}
    $name=$entry.FullName.Substring($prefix.Length)
    if(!$name -or $name -match '[:\\]|(^|/)(\.\.?|\.git|)(/|$)|[. ](/|$)'){throw 'Invalid archive path.'}
    if($restore -and ($name -eq 'README.md' -or $name -eq '.gitignore')){return 'Docs/Project/'+$name}
    return $name
}

try{
    Write-Host ('Fluxfall 1.2.1 / '+$edition) -ForegroundColor Cyan
    if($env:FLUX_ACTION -and !($restore -and $project)){throw 'Double-click for a fresh copy. The developer download also accepts /restore in the matching checkout.'}
    if($restore -and !([IO.File]::Exists((Join-Path $root 'Flux.uproject')) -and [IO.File]::Exists((Join-Path $root 'Source\Flux.Target.cs')))){throw 'Run /restore beside the v1.2.1 checkout, or run without arguments.'}
    if($root.Length -gt 110 -or $root.Length -lt 4){throw 'Use a short folder path like C:\Games.'}
    Confirm-SafePath $root
    Confirm-SafePath $cache
    Confirm-SafePath $target
    if(!$restore -and (Test-Path -LiteralPath $target)){throw ('A folder or file already exists at '+$target+'. Choose a new directory.')}
    if(![IO.Directory]::Exists($cache)){
        [void][IO.Directory]::CreateDirectory($cache)
        [IO.File]::WriteAllText((Join-Path $cache 'package.txt'),$final)
    }
    $owner=Join-Path $cache 'package.txt'
    Confirm-SafePath $owner
    if(![IO.File]::Exists($owner) -or [IO.File]::ReadAllText($owner) -ne $final){throw 'This folder has an unrelated download cache. Use a new one.'}
    $busy=Join-Path $cache 'busy.lock'
    Confirm-SafePath $busy
    $lock=[IO.File]::Open($busy,[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    $available=[IO.DriveInfo]::new([IO.Path]::GetPathRoot($root)).AvailableFreeSpace
    $prior=0L
    if([IO.File]::Exists($assembled)){$prior=(Get-Item -LiteralPath $assembled).Length}
    if([IO.File]::Exists((Join-Path $root $archive))){$prior=$total}
    if(!$restore -and $available -lt ($space-$prior)){throw ('Choose a drive with at least '+[math]::Ceiling(($space-$prior)/1GB)+' GiB more room available for this installation.')}
    $path=Get-SourceZip
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip=[IO.Compression.ZipFile]::OpenRead($path)
    $existing=0
    $added=0
    $pending=[Collections.Generic.List[object]]::new()
    $seenNames=@{}
    $missing=0L
    $dest=if($restore){$target}else{Join-Path $cache 'installing'}
    Confirm-SafePath $dest
    try{
        Write-Host 'Checking paths and existing files...'
        foreach($e in $zip.Entries){
            $rel=Get-RelativeName $e
            if($seenNames.ContainsKey($rel)){throw 'Duplicate entry.'}
            $seenNames.Add($rel,$true)
            $out=[IO.Path]::GetFullPath([IO.Path]::Combine($dest,$rel))
            if(!$out.StartsWith($dest+'\',[StringComparison]::OrdinalIgnoreCase) -or $out.Length -gt 250){throw ('Choose a shorter path for '+$rel)}
            Confirm-SafePath $out
            if([IO.Directory]::Exists($out)){throw ('Directory in place of file '+$rel)}
            if([IO.File]::Exists($out)){
                if(!(Confirm-Bytes $out $e.Length (Get-EntryDigest $e))){throw ('Existing file has different contents. No changes were made to '+$rel+'. Use a separate directory.')}
                $existing++
            }else{
                $missing+=$e.Length
                $pending.Add($e)
            }
        }
        if($project){
            if(!$seenNames.ContainsKey('Flux.uproject') -or !$seenNames.ContainsKey('Source/Flux.Target.cs')){throw 'Incomplete project.'}
        }elseif(!$seenNames.ContainsKey('Flux.exe') -or !$seenNames.ContainsKey('Handbook/Files.sha256')){throw 'Incomplete game.'}
        if([IO.DriveInfo]::new([IO.Path]::GetPathRoot($root)).AvailableFreeSpace -lt $missing+256MB){throw 'Free space on this drive, then try again.'}
        Write-Host ('Keeping '+$existing+' verified files and installing '+$pending.Count+' files.')
        $temp=Join-Path $cache 'one-file.pending'
        Confirm-SafePath $temp
        foreach($e in $pending){
            $rel=Get-RelativeName $e
            $out=[IO.Path]::GetFullPath([IO.Path]::Combine($dest,$rel))
            [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($out))
            [IO.Compression.ZipFileExtensions]::ExtractToFile($e,$temp,$true)
            if((Get-Item -LiteralPath $temp -Force).Length -ne $e.Length){throw ('Incomplete file '+$rel)}
            [IO.File]::Move($temp,$out)
            ++$added
            if(($added % 1000) -eq 0){Write-Host ('Installed '+$added+' / '+$pending.Count)}
        }
    }finally{$zip.Dispose()}
    if(!$project){
        Write-Host 'Checking every installed file against the release manifest...'
        $count=0
        foreach($line in [IO.File]::ReadAllLines((Join-Path $dest 'Handbook\Files.sha256'))){
            if($line -notmatch '^([0-9a-f]{64})  (.+)$' -or !$seenNames.ContainsKey($Matches[2])){throw 'Invalid installation manifest.'}
            $check=$Matches[1]
            $entry=$Matches[2]
            if((Get-FileDigest (Join-Path $dest $entry)) -ne $check){throw ('File verification failed for '+$entry)}
            ++$count
        }
        if(($count+1) -ne $seenNames.Count){throw 'Incomplete installation manifest.'}
    }
    if(!$restore){[IO.Directory]::Move($dest,$target)}
    if($path -eq $assembled -and !($restore -and $env:FLUXFALL_PROJECT_ARCHIVE)){[IO.File]::Delete($assembled)}
    Write-Host ('Ready. Added '+$added+' files and kept '+$existing+' matching files.') -ForegroundColor Green
    if($project){Write-Host ('Open '+(Join-Path $target 'Flux.uproject')+' in Unreal Engine 5.9.')}
    else{Write-Host 'Back up any earlier saves before playing.';Write-Host ('To play, open '+(Join-Path $target 'Flux.exe'))}
} catch {
    Write-Host ('Installation stopped. '+$_.Exception.Message) -ForegroundColor Yellow
    exit 1
} finally {
    if($null -ne $lock){$lock.Dispose()}
}
