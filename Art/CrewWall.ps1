# Build the single GPU atlas used by the operator chooser. Source names and
# ordering are taken from the same C++ table as the in-game portraits.
param([switch]$Write)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$library = Join-Path $PSScriptRoot '..\Content\Portraits'
$source = Get-Content -LiteralPath (Join-Path $PSScriptRoot '..\Source\Flux\CrewPanel.cpp') -Raw -Encoding utf8
$table = [regex]::Match($source, 'static const TCHAR\*\s*Files\[\]=\{([^}]+)\};').Groups[1].Value
$files = @([regex]::Matches($table, 'TEXT\("([a-zA-Z0-9]+\.png)"\)') | ForEach-Object { $_.Groups[1].Value })
if ($files.Count -ne 60 -or @($files | Sort-Object -Unique).Count -ne 60) { throw 'Operator portrait list does not match the 60-slot wall.' }
$target = Join-Path $library 'CrewWall.png'
$sheet = [System.Drawing.Bitmap]::new(1920,1320,[System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
try {
    $graphics = [System.Drawing.Graphics]::FromImage($sheet)
    try {
        $graphics.Clear([System.Drawing.Color]::FromArgb(255,8,25,39))
        $graphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
        $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        for ($index=0; $index -lt $files.Count; ++$index) {
            $file = Join-Path $library $files[$index]
            $picture = [System.Drawing.Image]::FromFile($file)
            try {
                if ($picture.Width -lt 300 -or $picture.Height -lt 300) { throw ('Unexpected thumbnail ' + $file) }
                $left = ($index % 10)*192
                $top = [int][Math]::Floor($index/10)*220
                $scale = [Math]::Min(192.0/$picture.Width,220.0/$picture.Height)
                $w = [int][Math]::Round($scale*$picture.Width)
                $h = [int][Math]::Round($scale*$picture.Height)
                $graphics.DrawImage($picture,[System.Drawing.Rectangle]::new(($left+[int]((192-$w)/2)),($top+[int]((220-$h)/2)), $w, $h))
            }
            finally { $picture.Dispose() }
        }
    }
    finally { $graphics.Dispose() }
    $data = [System.IO.MemoryStream]::new()
    try {
        $sheet.Save($data,[System.Drawing.Imaging.ImageFormat]::Png)
        $bytes=$data.ToArray()
        if($Write){[System.IO.File]::WriteAllBytes($target,$bytes)}
        if(!(Test-Path -LiteralPath $target) -or ![System.Linq.Enumerable]::SequenceEqual([byte[]][System.IO.File]::ReadAllBytes($target),[byte[]]$bytes)){
            throw 'Stale CrewWall.png. Run Art/CrewWall.ps1 -Write after updating the character art.'
        }
        Write-Output ("Crew wall PASS 60 portraits, 1920 x 1320 atlas, {0:N0} bytes" -f $bytes.Length)
    }
    finally { $data.Dispose() }
}
finally { $sheet.Dispose() }