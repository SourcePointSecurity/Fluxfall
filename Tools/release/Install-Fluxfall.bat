@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Fluxfall Far Shore 1.3.0. Readable Windows game installer.
rem Put this file in a writable folder. Run it again to resume. No admin needed.
set "FLUX_PACKAGE=%~f0"
set "FLUX_ACTION=%~1"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $f=[IO.File]::ReadAllText($env:FLUX_PACKAGE); $a=$f -split '(?m)^# BEGIN FARSHORE\r?$'; if($a.Length -ne 2){throw 'Incomplete installer'}; & ([scriptblock]::Create($a[1]))"
set "result=%errorlevel%"
if not defined FLUX_NO_PAUSE pause
exit /b %result%

# BEGIN FARSHORE
$ErrorActionPreference='Stop'
$project=$false
$edition='game'
$archive='Fluxfall-1.3.0-Windows-x64.zip'
$folder='Fluxfall-1.3.0'
$partBytes=536870912L
$total=10157154787L
$final='f37195956f97e20ee51423f1e2d97c81aafd956bdd5fa38bd3dffa70fb243cbf'
$space=21261989194L
$prefix='Fluxfall-1.3.0/'
$url='https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/'
$digests=@(
    'fb867720c204291d2d3e6823782438678e7a10c8d051201d5952f4c5d9469a72'
    '3ee9d3607c1ada81abd9f004dec81f87aa74d1c85e417a3bb583058a7e1a970f'
    '77a38f6041b1e6791820ecbfea21640b97e1faaea8cc6302b74cb7d8d3238bac'
    '0cf9aacd92296ec449b61a0fa93bc19ebbf7f7cdaf77826b8265fb1092927593'
    '9b0ef56e33fc18c8b9bba3586263bc1b777095864ee6a26dd89ec37cf93e1272'
    '8271d33acb49597d273df726ca03ccbfcb932255de260b10ef72df9245659d8b'
    'f7a7b53ddf61990e88d239d48b5f54a2163d2d8273f0c0d62ed959e83edb3f0c'
    'a12446e2f329181072601a4daec04a07d73ee22d1c61f7a7ed46bb00442defeb'
    '5a3298f37db2450b1b66a71f9ad0fa3f38095c5fbdc1a168e256081f8c5c3d1d'
    '26a33510d21cc5c7a12c5cb52080d6e5e1909919f8967b0eec3d461203afca7d'
    'f24ca45ad2db844ce6d6c1734de0020099a69762786e6d46a98487d85bd862cc'
    'c9ad2c70a2d93f5ac3b0a84c97a692a32f9cfdff20ab8e4907d83f4c86f01bf7'
    '66b199b2adf17f8335e1b6e4641bbd19b60413c143e27b201eff8fd62284e200'
    'ad686282887067a3b38aa3e380f6736516e999084983ee3a4a98d7e8a6226bce'
    '529781a348b99825a093bc5050ff6f5823cf6c0aaeb050088943b21e53f71c79'
    '03bae49f8ab570402a86f40eb32bbc93601a5e8d3b2d32c9c653b4bbd26f9315'
    '763ec3a1589a6cc00ca2e708a05eb9e0ba15d7f74453ec9e96ae874dd943f852'
    '176611d484cceb4745c331e6708b8af726dfa05078a09175874975a19df0a1db'
    '22d46d5bc91a4a34ab556bedc8c0a4448ae375c424820d8100f3bcc89ebb49a5'
)
$root=[IO.Path]::GetDirectoryName($env:FLUX_PACKAGE)
$restore=$env:FLUX_ACTION -eq '/restore'
$offline=if($project -and $restore){$env:FLUXFALL_PROJECT_ARCHIVE}elseif(!$project){$env:FLUXFALL_GAME_ARCHIVE}else{$null}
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
    if($offline){
        $sourcePath=$offline
        if($sourcePath -notmatch '^[a-zA-Z]:[\\/]' -or $sourcePath.Substring(2).Contains(':')){throw 'Set the offline archive variable to an absolute local path.'}
        $sourcePath=[IO.Path]::GetFullPath($sourcePath)
        if([IO.Path]::GetFileName($sourcePath) -ne $archive -or ![IO.File]::Exists($sourcePath)){throw ('The offline archive must be '+$archive+'.')}
        if([IO.DriveInfo]::new([IO.Path]::GetPathRoot($sourcePath)).DriveType -notin 'Fixed','Removable'){throw 'Use a local disk for the offline archive.'}
        if(([IO.File]::GetAttributes($sourcePath) -band [IO.FileAttributes]::ReparsePoint) -ne 0){throw 'Choose the actual ZIP.'}
        Write-Host 'Verifying the offline archive...'
        if(!(Confirm-Bytes $sourcePath $total $final)){throw 'The offline copy differs from the published archive. Check the SHA-256 hash.'}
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

function Confirm-Staging([string]$base,[hashtable]$files,[hashtable]$folders,[bool]$complete){
    # Only fresh installs promote an entire directory. Never walk a checkout.
    # Enumerate one level at a time so a junction cannot take the scan outside staging.
    $todo=[Collections.Generic.Stack[string]]::new()
    $todo.Push($base)
    $found=@{}
    $count=0
    while($todo.Count){
        $dir=$todo.Pop()
        $attrs=[IO.File]::GetAttributes($dir)
        if(($attrs -band [IO.FileAttributes]::ReparsePoint) -ne 0){throw 'Linked staging folder. Use a fresh folder.'}
        foreach($child in [IO.Directory]::EnumerateFileSystemEntries($dir)){
            $name=$child.Substring($base.Length+1).Replace('\','/')
            $attrs=[IO.File]::GetAttributes($child)
            if(($attrs -band [IO.FileAttributes]::ReparsePoint) -ne 0){throw ('Linked staging entry. Use a fresh folder. '+$name)}
            if($found.ContainsKey($name)){throw ('Duplicate staging entry. Use a fresh folder. '+$name)}
            $found.Add($name,$true)
            if(($attrs -band [IO.FileAttributes]::Directory) -ne 0){
                if(!$folders.ContainsKey($name)){throw ('Unexpected staging folder. Use a fresh folder. '+$name)}
                $todo.Push($child)
            }else{
                if(!$files.ContainsKey($name)){throw ('Unexpected staging file. Use a fresh folder. '+$name)}
                ++$count
            }
        }
    }
    if($complete -and $count -ne $files.Count){throw 'Incomplete staging folder. Run the installer again.'}
}

try{
    Write-Host ('Fluxfall 1.3.0 / '+$edition) -ForegroundColor Cyan
    if($env:FLUX_ACTION -and !($restore -and $project)){throw 'Double-click for a fresh copy. The developer download also accepts /restore in the matching checkout.'}
    if($restore -and !([IO.File]::Exists((Join-Path $root 'Flux.uproject')) -and [IO.File]::Exists((Join-Path $root 'Source\Flux.Target.cs')))){throw 'Run /restore beside the v1.3.0 checkout, or run without arguments.'}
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
    if($offline -or [IO.File]::Exists((Join-Path $root $archive))){$prior=$total}
    if(!$restore -and $available -lt ($space-$prior)){throw ('Choose a drive with at least '+[math]::Ceiling(($space-$prior)/1GB)+' GiB more room available for this installation.')}
    $path=Get-SourceZip
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip=[IO.Compression.ZipFile]::OpenRead($path)
    $existing=0
    $added=0
    $pending=[Collections.Generic.List[object]]::new()
    $seenNames=@{}
    $stageFolders=@{}
    $hashed=@{}
    $missing=0L
    $dest=if($restore){$target}else{Join-Path $cache 'installing'}
    Confirm-SafePath $dest
    try{
        Write-Host 'Checking paths and existing files...'
        foreach($e in $zip.Entries){
            $rel=Get-RelativeName $e
            if($seenNames.ContainsKey($rel)){throw 'Duplicate entry.'}
            $seenNames.Add($rel,$true)
            if(!$restore){
                $parent=$rel
                while(($split=$parent.LastIndexOf('/')) -ge 0){
                    $parent=$parent.Substring(0,$split)
                    if($stageFolders.ContainsKey($parent)){break}
                    $stageFolders.Add($parent,$true)
                }
            }
            $out=[IO.Path]::GetFullPath([IO.Path]::Combine($dest,$rel))
            if(!$out.StartsWith($dest+'\',[StringComparison]::OrdinalIgnoreCase) -or $out.Length -gt 250){throw ('Choose a shorter path for '+$rel)}
        }
        if(!$restore -and [IO.Directory]::Exists($dest)){Confirm-Staging $dest $seenNames $stageFolders $false}
        foreach($e in $zip.Entries){
            $rel=Get-RelativeName $e
            $out=[IO.Path]::GetFullPath([IO.Path]::Combine($dest,$rel))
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
            if($hashed.ContainsKey($entry) -or $entry -eq 'Handbook/Files.sha256'){throw 'Repeated or invalid file in installation manifest.'}
            $hashed.Add($entry,$true)
            if((Get-FileDigest (Join-Path $dest $entry)) -ne $check){throw ('File verification failed for '+$entry)}
            ++$count
        }
        if(($count+1) -ne $seenNames.Count){throw 'Incomplete installation manifest.'}
    }
    if(!$restore){
        Confirm-Staging $dest $seenNames $stageFolders $true
        [IO.Directory]::Move($dest,$target)
    }
    if($path -eq $assembled -and !$offline){[IO.File]::Delete($assembled)}
    Write-Host ('Ready. Added '+$added+' files and kept '+$existing+' matching files.') -ForegroundColor Green
    if($project){Write-Host ('Open '+(Join-Path $target 'Flux.uproject')+' in Unreal Engine 5.9.')}
    else{Write-Host 'Back up any earlier saves before playing.';Write-Host ('To play, open '+(Join-Path $target 'Flux.exe'))}
} catch {
    Write-Host ('Installation stopped. '+$_.Exception.Message) -ForegroundColor Yellow
    exit 1
} finally {
    if($null -ne $lock){$lock.Dispose()}
}
