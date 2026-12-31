# The fixture contains a single moving rectangle with no blended frames.
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
$old=$env:LITTER_PRESENT_PROBE
New-Item -ItemType Directory -Force build-qa/motion-fixture | Out-Null
ffmpeg.exe -loglevel error -y -f lavfi -i "color=c=0x1a2634:size=1280x720:r=30:d=15" -f lavfi -i "color=c=0xe5edf5:size=96x480:r=30:d=15" -filter_complex "overlay=x='(W-w)*(.5+.36*sin(1.7*t))':y=120" -an -c:v libx264 -preset ultrafast -crf 12 -pix_fmt yuv420p build-qa/motion-fixture/bar.mp4
if($LASTEXITCODE){throw 'Fixture encoding failed'}
try {
    foreach($mode in @("still","motion")){
        $env:LITTER_PRESENT_PROBE=$mode
        try {& .\tools\qa-desktop.ps1}
        finally {Copy-Item build-qa/qa.log "build-qa/presentation-$mode.log" -Force}
    }
} finally { $env:LITTER_PRESENT_PROBE=$old }
