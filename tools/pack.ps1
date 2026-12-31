param([switch]$PreviewOnly)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
$framework="$env:windir\Microsoft.NET\Framework64\v4.0.30319"
$compiler="$framework\csc.exe"
$nsis=(Get-Command makensis.exe -ErrorAction SilentlyContinue).Source
if(!$nsis){$nsis="$env:LOCALAPPDATA\tauri\NSIS\makensis.exe"}
$stage=(Get-Content build\stage.path).Replace('/','\')
$root=(Resolve-Path $stage).Path
$folder=Split-Path $stage -Leaf
$ver=(Get-Content VERSION).Trim()
$display=(Select-String '^#define DISPLAY_VERSION "(.+)"' build\version.h).Matches[0].Groups[1].Value
$num=(Get-Item "$root\LitterPlayer.exe").VersionInfo
if($num.ProductVersion -ne $ver){throw "Version mismatch"}
$numeric="$($num.FileMajorPart).$($num.FileMinorPart).$($num.FileBuildPart).$($num.FilePrivatePart)"
$size=(Get-ChildItem $root -File -Recurse | Measure-Object Length -Sum).Sum
@"
using System.Reflection;
[assembly:AssemblyTitle("LitterPlayer")]
[assembly:AssemblyProduct("LitterPlayer")]
[assembly:AssemblyVersion("$numeric")]
[assembly:AssemblyFileVersion("$numeric")]
[assembly:AssemblyInformationalVersion("$ver")]
class Build { public const string Display="$display"; public const long Size=$size; }
"@ | Set-Content -Encoding UTF8 build\Version.cs
& .\tools\formats.ps1
$delete=foreach($entry in (Get-ChildItem $root -Recurse -File)) {
    $rel=$entry.FullName.Substring($root.Length+1)
    if($rel -ne 'LitterPlayer.exe'){'Delete "$INSTDIR\'+$rel+'"'}
}
$delete+=foreach($entry in (Get-ChildItem $root -Directory -Recurse | Sort-Object FullName -Descending)) {
    'RMDir "$INSTDIR\'+$entry.FullName.Substring($root.Length+1)+'"'
}
$delete | Set-Content -Encoding utf8BOM build\remove-files.nsh
ffmpeg.exe -loglevel error -y -ss 3 -i assets\Sundown.mp4 -frames:v 1 -vf 'scale=1080:-2' build\installer.jpg
if ($LASTEXITCODE) {throw "Scene render failed"}
$common=@('/nologo','/optimize+','/target:winexe','/platform:x64','/utf8output','/codepage:65001','/win32icon:assets\app.ico','/nowarn:0162,0429',
    "/r:$framework\WPF\WindowsBase.dll","/r:$framework\WPF\PresentationCore.dll","/r:$framework\WPF\PresentationFramework.dll","/r:$framework\System.Xaml.dll",
    '/resource:assets\app.png,logo','/resource:setup\Window.xaml,layout','/resource:build\installer.jpg,sea','build\Version.cs','setup\PlayerExit.cs','setup\Setup.cs')

& $compiler /define:PREVIEW /out:build\Preview.exe @common
if($LASTEXITCODE) {throw "Preview compile failed"}
if($PreviewOnly){return}
& $compiler /define:REMOVE /out:build\Maintenance.exe @common
if($LASTEXITCODE) {throw "Maintenance compile failed"}
& $nsis /V2 "/DNUM=$numeric" "/DVER=$ver" "/DSTAGE=$stage" setup\engine.nsi
if($LASTEXITCODE) {throw "Engine compile failed"}
& $compiler "/out:build\$folder-Setup.exe" /resource:build\install-core.exe,payload @common
if($LASTEXITCODE) {throw "Setup compile failed"}
Copy-Item -LiteralPath "build\$folder-Setup.exe" -Destination "dist\$folder-Setup.exe"
Get-ChildItem dist | Select-Object Name,Length
