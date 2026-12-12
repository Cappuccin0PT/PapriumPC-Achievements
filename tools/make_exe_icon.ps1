# SPDX-License-Identifier: GPL-3.0-or-later
# Convert a supplied square image to a Windows icon without changing the artwork.
param([Parameter(Mandatory=$true)][string]$Image,[Parameter(Mandatory=$true)][string]$Out)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$original=[System.Drawing.Image]::FromFile((Resolve-Path -LiteralPath $Image).Path)
$images=@()
try {
    foreach($size in @(16,24,32,48,64,128,256)) {
        $bitmap=New-Object System.Drawing.Bitmap($size,$size)
        $graphics=[System.Drawing.Graphics]::FromImage($bitmap)
        $stream=New-Object System.IO.MemoryStream
        try {
            $graphics.InterpolationMode=[System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $graphics.DrawImage($original,0,0,$size,$size)
            $bitmap.Save($stream,[System.Drawing.Imaging.ImageFormat]::Png)
            $images+=@{Size=$size;Bytes=$stream.ToArray()}
        } finally {$stream.Dispose();$graphics.Dispose();$bitmap.Dispose()}
    }
    $target=[System.IO.Path]::GetFullPath($Out)
    [System.IO.Directory]::CreateDirectory([System.IO.Path]::GetDirectoryName($target)) | Out-Null
    $writer=New-Object System.IO.BinaryWriter([System.IO.File]::Create($target))
    try {
        $writer.Write([uint16]0);$writer.Write([uint16]1);$writer.Write([uint16]$images.Count)
        $offset=6+16*$images.Count
        foreach($entry in $images) {
            $edge=if($entry.Size -eq 256){0}else{$entry.Size}
            $writer.Write([byte]$edge);$writer.Write([byte]$edge)
            $writer.Write([byte]0);$writer.Write([byte]0)
            $writer.Write([uint16]1);$writer.Write([uint16]32)
            $writer.Write([uint32]$entry.Bytes.Length);$writer.Write([uint32]$offset)
            $offset+=$entry.Bytes.Length
        }
        foreach($entry in $images){$writer.Write([byte[]]$entry.Bytes)}
    } finally {$writer.Dispose()}
} finally {$original.Dispose()}
Write-Output "Created $target"
