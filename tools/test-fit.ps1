$ErrorActionPreference="Stop"
Set-Location "$PSScriptRoot/.."
$base="build-qa/fit"
New-Item -ItemType Directory -Force $base|Out-Null
foreach($case in @("wide","tall","sar","normal")){
    $size=@{wide="800x336";tall="360x640";sar="720x576";normal="640x360"}[$case]
    $sar=if($case -eq "sar"){"16/15"}else{"1/1"}
    ffmpeg.exe -loglevel error -y -f lavfi -i "color=c=0x79b7c9:s=${size}:r=24:d=6,setsar=$sar" -c:v libx264 -preset ultrafast -pix_fmt yuv420p "$base/$case.mp4"
    if($LASTEXITCODE){throw "Fixture encoding failed"}
}
ffmpeg.exe -loglevel error -y -display_rotation:v:0 90 -i "$base/normal.mp4" -c copy "$base/rotate.mp4"
if($LASTEXITCODE){throw "Rotation metadata failed"}
$rotation=ffprobe.exe -v error -select_streams v:0 -show_entries "stream_side_data=rotation" -of "default=nw=1:nk=1" "$base/rotate.mp4"
if($LASTEXITCODE -or [Math]::Abs([int]$rotation) -ne 90){throw "Missing display rotation"}
$old=$env:LITTER_FIT_PROBE
try {
    $env:LITTER_FIT_PROBE="1"
    & .\tools\qa-desktop.ps1
}finally{
    Copy-Item build-qa/qa.log build-qa/fit.log -Force
    $env:LITTER_FIT_PROBE=$old
}
