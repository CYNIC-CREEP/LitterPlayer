param([string]$Choice='4-aligned')
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$source = [Drawing.Image]::FromFile((Resolve-Path "$PSScriptRoot/../design/icons/$Choice.png"))
$dir = (Resolve-Path "$PSScriptRoot/../assets").Path
$sizes = @(16,20,24,32,40,48,64,128,256)
$offset = 6+16*$sizes.Count
$writer = [IO.BinaryWriter]::new([IO.File]::Create("$dir/app.ico"))
$chunks = @()
try {
  $writer.Write([uint16]0); $writer.Write([uint16]1); $writer.Write([uint16]$sizes.Count)
  foreach ($size in $sizes) {
    $bmp = [Drawing.Bitmap]::new($size,$size)
    $g = [Drawing.Graphics]::FromImage($bmp)
    $g.InterpolationMode = 'HighQualityBicubic'
    $g.PixelOffsetMode = 'HighQuality'
    $g.DrawImage($source,0,0,$size,$size)
    $g.Dispose()
    $stream=[IO.MemoryStream]::new()
    $bmp.Save($stream,[Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    $bytes=$stream.ToArray(); $stream.Dispose()
    $chunks+=, $bytes
    $writer.Write([byte]($size%256));$writer.Write([byte]($size%256))
    $writer.Write([uint16]0);$writer.Write([uint16]1);$writer.Write([uint16]32)
    $writer.Write([int]$bytes.Length);$writer.Write([int]$offset)
    $offset+=$bytes.Length
  }
  foreach ($data in $chunks) {$writer.Write([byte[]]$data)}
  [IO.File]::WriteAllBytes("$dir/app.png", $chunks[-1])
} finally {$writer.Dispose();$source.Dispose()}

