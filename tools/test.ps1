$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
if (!$env:QT_ROOT){$env:QT_ROOT="$pwd\.tools"}
& .\tools\build.cmd qa
if($LASTEXITCODE){throw "QA build failed"}
@'
1
00:00:00,500 --> 00:00:10,000
LitterPlayer Test
'@ | Set-Content -Encoding utf8 build-qa/sample.srt
ffmpeg.exe -v error -y -i assets/Sundown.mp4 -f lavfi -i anullsrc=r=48000:cl=stereo -i build-qa/sample.srt -map 0:v -map 1:a -map 1:a -map 2:s -c:v copy -c:a aac -c:s srt -metadata:s:a:0 title=桌面 -metadata:s:a:1 title=麦克风 -t 16 "build-qa/中文 测试.mkv"
if ($LASTEXITCODE) {throw "Fixture encode failed"}
New-Item -ItemType Directory -Force build-qa/queue | Out-Null
foreach($n in @(10,1,2)){Copy-Item assets/Sundown.mp4 "build-qa/queue/片段 $n.mp4"}
Set-Content build-qa/queue/ignore.txt 'fixture'
New-Item -ItemType Directory -Force build-qa/white | Out-Null
ffmpeg.exe -v error -f lavfi -i "color=c=0xfefefe:s=1280x720:r=24:d=5,drawgrid=w=44:h=44:t=1:c=0xc5c9ce,drawbox=x=32:y=56:w=1216:h=8:c=0xd7dde7:t=fill" -pix_fmt yuv420p -c:v libx264 -y build-qa/white/screen.mp4
Set-Content build-qa/broken.mp4 -Value "broken"
& .\tools\qa-desktop.ps1
