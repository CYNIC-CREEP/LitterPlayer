# Generate actual silent video streams for the registered file types.
$ErrorActionPreference="Stop"
Set-Location "$PSScriptRoot/.."
$dir="build-qa/video-samples"
New-Item -ItemType Directory -Force $dir | Out-Null
$specs=@{
    mp4='libx264 mp4'; mkv='libx265 matroska'; mov='libx264 mov'; avi='mpeg4 avi'
    webm='libvpx-vp9 webm'; m4v='libx264 ipod'; ts='libx264 mpegts'
    mts='libx264 mpegts -mpegts_m2ts_mode 1'; m2ts='libx264 mpegts -mpegts_m2ts_mode 1'
    flv='flv flv'; wmv='wmv2 asf'; mpg='mpeg2video mpeg'; mpeg='mpeg2video mpeg'
    ogv='libtheora ogv'; '3gp'='mpeg4 3gp'; mxf='mpeg2video mxf'
    vob='mpeg2video vob'; rmvb='rv20 rm'
    '3g2'='mpeg4 3g2'; asf='wmv2 asf'; rm='rv20 rm'; f4v='libx264 f4v'
    m2t='mpeg2video mpegts'; m2v='mpeg2video mpeg2video'; mpe='mpeg1video mpeg'
    qt='libx264 mov'; ivf='libvpx-vp9 ivf'; divx='mpeg4 avi -vtag DIVX'
    dv='dvvideo dv'; y4m='wrapped_avframe yuv4mpegpipe'; mjpeg='mjpeg mjpeg'
    wtv='mpeg2video wtv'; h264='libx264 h264'; h265='libx265 hevc'
    hevc='libx265 hevc'; av1='libaom-av1 obu'
}
$extensions=Get-Content 'src/formats.txt'
foreach($ext in $extensions){
    if(!$specs.ContainsKey($ext)){throw "Missing sample definition for $ext"}
    $settings=$specs[$ext].Split(' ')
    $codec=$settings[0]
    $muxer=$settings[1]
    $more=@()
    if($settings.Length -gt 2){$more=$settings[2..($settings.Length-1)]}
    $size=if($ext -in 'dv','mxf','vob','wtv'){'720x576'}else{'320x240'}
    $pix=if($ext -eq 'mjpeg'){'yuvj420p'}else{'yuv420p'}
    switch($codec){
        'libx264' {$more+=@('-preset','ultrafast')}
        'libx265' {$more+=@('-preset','ultrafast','-x265-params','pools=1:frame-threads=1:log-level=error')}
        'libaom-av1' {$more+=@('-cpu-used','8','-usage','realtime')}
        'libvpx-vp9' {$more+=@('-deadline','realtime','-cpu-used','8')}
    }
    $out="$dir/视频测试.$ext"
    ffmpeg.exe -v error -nostdin -y -f lavfi -i "testsrc2=size=${size}:rate=25:duration=2" -an -c:v $codec -threads 2 -pix_fmt $pix @more -f $muxer $out
    if($LASTEXITCODE){throw "Could not encode $ext"}
    $probe=ffprobe.exe -v error -select_streams v:0 -show_entries stream=codec_name,width,height -of csv=p=0 $out
    if($LASTEXITCODE -or !$probe){throw "Could not probe $ext"}
    "$ext $($probe | Select-Object -First 1)"
}
Set-Content -LiteralPath "$dir/ignore.txt" -Value 'Non-video file, must be filtered out.'
