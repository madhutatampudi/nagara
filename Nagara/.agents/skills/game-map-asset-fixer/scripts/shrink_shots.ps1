# shrink_shots.ps1 - shrink screenshots so Claude reads them cheaply.
# Usage: powershell -ExecutionPolicy Bypass -File shrink_shots.ps1 -Dir "C:\path\to\shots" [-Max 1024]
# Writes JPGs (quality 80) to <Dir>\_small\ and prints their paths.
param([Parameter(Mandatory=$true)][string]$Dir, [int]$Max = 1024)
Add-Type -AssemblyName System.Drawing
$out = Join-Path $Dir "_small"
New-Item -ItemType Directory -Force -Path $out | Out-Null
$codec = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq "image/jpeg" }
$params = New-Object System.Drawing.Imaging.EncoderParameters 1
$params.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter([System.Drawing.Imaging.Encoder]::Quality, [long]80)
Get-ChildItem $Dir -File | Where-Object { $_.Extension -match '\.(png|jpg|jpeg|bmp)$' } | ForEach-Object {
    $img = [System.Drawing.Image]::FromFile($_.FullName)
    $ratio = [Math]::Min(1.0, $Max / [Math]::Max($img.Width, $img.Height))
    $w = [int]($img.Width * $ratio); $h = [int]($img.Height * $ratio)
    $bmp = New-Object System.Drawing.Bitmap $w, $h
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.DrawImage($img, 0, 0, $w, $h)
    $dest = Join-Path $out ($_.BaseName + ".jpg")
    $bmp.Save($dest, $codec, $params)
    $g.Dispose(); $bmp.Dispose(); $img.Dispose()
    Write-Output $dest
}
