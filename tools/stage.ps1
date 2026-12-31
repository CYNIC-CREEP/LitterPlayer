param([switch]$StageOnly)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
if (!$env:QT_ROOT) {$env:QT_ROOT="$pwd\.tools"}
$env:Path="$env:QT_ROOT\bin;$env:Path"
if (!$env:VC_REDIST) {
    $dir=Get-ChildItem 'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT' -Directory | Select-Object -First 1
    $env:VC_REDIST = $dir.FullName
}
if (!(Test-Path "$env:VC_REDIST\msvcp140.dll")) {throw "Set VC_REDIST to x64 CRT directory"}
$deploy="build/qtdeploy"
windeployqt.exe --release --no-compiler-runtime --no-opengl-sw --no-translations --no-system-d3d-compiler --no-system-dxc-compiler --qmldir ui --dir $deploy build/LitterPlayer.exe >build/deploy.log
if ($LASTEXITCODE) {throw "windeployqt failed"}
$version=Get-Content build/package-version.txt
$folder="LitterPlayer-$version-Windows-x64"
New-Item -ItemType Directory -Force dist,build/pack | Out-Null
$stage="build/pack/$folder"
if(Test-Path $stage) {
    $resolved=(Resolve-Path -LiteralPath $stage).Path
    if ($resolved -ne "$pwd\build\pack\$folder" -or $folder -notmatch '^LitterPlayer-V[\da-zA-Z.-]+-Windows-x64$') {throw "Invalid stage"}
    Remove-Item -Recurse -Force -LiteralPath $resolved
}
New-Item -ItemType Directory -Force $stage | Out-Null
$base=(Resolve-Path $deploy).Path
foreach($file in (Get-ChildItem $base -Recurse -File)) {
    $rel=$file.FullName.Substring($base.Length+1)
    if($rel -match '^(qmltooling|generic|tls|networkinformation)\\|\.qmltypes$|^Qt6QuickControls2(FluentWinUI3|Fusion|Imagine|Material|Universal|Windows)|^qml\\QtQuick\\Controls\\(FluentWinUI3|Fusion|Imagine|Material|Universal|Windows)\\') {continue}
    $target=Join-Path $stage $rel
    if(!(Test-Path (Split-Path $target))) {New-Item -ItemType Directory -Force (Split-Path $target) | Out-Null}
    Copy-Item -LiteralPath $file.FullName -Destination $target
}
Copy-Item 'build/LitterPlayer.exe','build/libmpv-2.dll','assets/Sundown.mp4',"$env:VC_REDIST\*.dll" -Destination $stage
Copy-Item -Recurse 'licenses' $stage
Set-Content -Encoding ASCII -Path "$stage/qt.conf" -Value "[Paths]`nPrefix=.`nPlugins=.`nQmlImports=qml"
$stage | Set-Content build/stage.path
if($StageOnly){return}
tar.exe -a -cf "dist/$folder.zip" -C build/pack $folder
if ($LASTEXITCODE) {throw "Archive failed"}
Get-Item "dist/$folder.zip" | Select-Object Name,Length
