@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Fluxfall Far Shore 1.3.0. Readable Windows developer project installer.
rem Put this file in a writable folder. Run it again to resume. No admin needed.
set "FLUX_PACKAGE=%~f0"
set "FLUX_ACTION=%~1"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $f=[IO.File]::ReadAllText($env:FLUX_PACKAGE); $a=$f -split '(?m)^# BEGIN FARSHORE\r?$'; if($a.Length -ne 2){throw 'Incomplete installer'}; & ([scriptblock]::Create($a[1]))"
set "result=%errorlevel%"
if not defined FLUX_NO_PAUSE pause
exit /b %result%

# BEGIN FARSHORE
$ErrorActionPreference='Stop'
$project=$true
$edition='developer project'
$archive='Fluxfall-1.3.0-Source.zip'
$folder='Fluxfall-1.3.0-Project'
$partBytes=536870912L
$total=15426010698L
$final='e34243f82b341021d27133799719d57ea603cd361b81810c5c6a0863c5a02363'
$space=33261798897L
$prefix=''
$url='https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/'
$digests=@(
    '9eb900ab8935feba6bda1800adb69d3555eed1a12b3e9aafe7e52f7c29aeffa0'
    '64f9df47d1f416734947e8030077d5a0ea5468f5ed17033680e3decde7d042ae'
    '6eadd4e521696b3331ad3e7fb6f7aeb2d20708be407ce6060b4d50798c271d5a'
    'b549be4f0586c1b1a58137b1669a1dba2c3cba2835332992e89b0e2ebb357e54'
    '0c69e3ac17962a60dbe12f5090cf5dc74a4ead6dc679396edc4a01ed87c8b61e'
    '8170427066102db95e87425249bc9e4c04ca7fbc505e9b77e139ceea061ea561'
    '574a16b613dbc94a85358ad7a2648468affb77fc1da3815b506afb99799b42c6'
    '90d6b2122a40a476525867eade1015a7d06073283726382e06b4d554b666b943'
    '22456333c9ec32b070906abafecd609f10ea93cfc28669df1fb6d912b8c0c5ed'
    '26028f13f107a36ad24871664ebcd35c21021a9b404ade243dc14026512dd911'
    'd64cedbc5595bcbab58de9ede2a285dae98c58b519a118eaaa49f5cfb0e3c858'
    '150ee1c000a2c31cf071bb1a9076b9761dd7eed6c59f2d531a413cab37adc86f'
    '6d2e3a42d906283337a1ba6c2a3cfa5541bd62c4808ff330502192b190b4425b'
    '4f049edbb29010459f52e6a31c4bfbd8adf6e385a89acd473b33a1d11589a31c'
    '4855597cb0e62ba43eef4f429211a0f455d219310956e9d711c01eb44c348377'
    '439ace710311d6eac1f8f7493d8a25d53cdf952bfcea6c7123a3d2cc8b3a9674'
    'ff542309ebf9755c5a147c309b39a7f2a25049749631b4e37f29a607b86420f1'
    'ae84dcb18fd2a7b5a53c13d6278e80e1297ba5874d98391b57b707bf687ebd6f'
    'e312f247fa45e3a60c7a2df7fcd09f3c18500260ef0a7dee599416ce398d2bd8'
    '3bc95c9e7e82f9928b65b8e73fda8c14288d69945aac0c5f413ae811804b0f20'
    '631fa65cf951e6834c59d0a47733b1c5b1ae8ccfff4aeae25ea9830d7e247dc5'
    '8279a918e60f9e50a97d4c9ffea5bca6f2400a285493c555d3d7cc412ad93206'
    '0dbfa0d0a26001a3a1de2aec3c70e45089a0a05220bec4e556c81eeaf2942d99'
    'da150543170469ede4733414166736e5673aa9b4e48804ef7b0689715eadd0ae'
    'fcb1b794062e87e71bb753e6e8e4f28e06e5b3be7a11533dbd1b256b40a9f47f'
    '0f507b180ebb34267a6c396160a73708b062a5dcddf23ef6412b5a6cb7d3b548'
    'e6adbf97d26adfa6140c9c9f738b33d4033a6874f329bdbb80163de1c687673d'
    'e480ebde650586994c04462604905e62a012dfa66de0132d0432d6cca74a1dfb'
    '15d80d43d8f2efb1a5777bc4b491793ee181bc00d8a7d1d10f6c528db5e662e8'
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
