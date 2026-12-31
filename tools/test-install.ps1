# Exercise the NSIS file and registry actions without touching a running installation.
param([string]$PreviousExe)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
$nsis=(Get-Command makensis.exe -ErrorAction SilentlyContinue).Source
if(!$nsis){$nsis="$env:LOCALAPPDATA\tauri\NSIS\makensis.exe"}
$id=[guid]::NewGuid().ToString('N')
$stage=(Get-Content build/stage.path).Replace('/','\')
$ver=(Get-Content VERSION).Trim()
$num=(Get-Item "$stage\LitterPlayer.exe").VersionInfo
$numeric="$($num.FileMajorPart).$($num.FileMinorPart).$($num.FileBuildPart).$($num.FilePrivatePart)"
$target="$pwd\build\Trial-$id"
$reg="Software\LP-Test-$id"
$key="HKCU:\$reg"
$engine="build\engine-$id.nsi"
$core="build\core-$id.exe"
# Redirect every registry root and both shortcuts into a private test namespace.
$macros=(Get-Content setup/associations.nsh -Raw -Encoding utf8)
$template=(Get-Content setup/engine.nsi -Raw -Encoding utf8).Replace('!include "associations.nsh"',$macros)
$template=$template.Replace('Software\',"$reg\Software\").Replace('$LOCALAPPDATA\Programs\LitterPlayer',$target)
$template=$template.Replace('$SMPROGRAMS\LitterPlayer.lnk','$INSTDIR\Start.lnk').Replace('$DESKTOP\LitterPlayer.lnk','$INSTDIR\Desktop.lnk')
$template=$template.Replace('install-core.exe',"core-$id.exe")
if($template.Contains('$SMPROGRAMS') -or $template.Contains('$LOCALAPPDATA') -or $template.Contains('$DESKTOP') -or $template.Contains('HKLM')){throw 'Unmapped installer scope'}
$template | Set-Content -Encoding utf8BOM $engine
& $nsis /V2 "/DNUM=$numeric" "/DVER=$ver" "/DSTAGE=$stage" $engine
if($LASTEXITCODE) {throw "QA engine build failed"}
function Invoke-LitterTestInstall {
    $process=Start-Process -FilePath (Resolve-Path $core) -ArgumentList '/S /desktop' -WindowStyle Hidden -PassThru -Wait
    if($process.ExitCode){throw "Install $($process.ExitCode)"}
    if((Get-FileHash "$target\LitterPlayer.exe").Hash -ne (Get-FileHash "$stage\LitterPlayer.exe").Hash){throw 'Executable hash'}
    if(!(Test-Path "$target\Desktop.lnk") -or !(Test-Path "$target\Start.lnk")){throw 'Shortcut'}
    $installed=Get-ItemPropertyValue "$key\Software\Microsoft\Windows\CurrentVersion\Uninstall\LitterPlayer" -Name DisplayVersion
    if($installed -ne $ver){throw "Unexpected version $installed"}
    $types=(Get-Item "$key\Software\LitterPlayer\Capabilities\FileAssociations").ValueCount
    if ($types -ne (Get-Content src/formats.txt).Count){throw "Wrong association count $types"}
    "Verified $installed, $types associations, both shortcuts and binary hash."
}
Invoke-LitterTestInstall
$old=if($PreviousExe){$PreviousExe}else{'build/pack/LitterPlayer-V0.0.1-Beta.3-Windows-x64/LitterPlayer.exe'}
if($PreviousExe -or (Test-Path -LiteralPath $old)){
    Copy-Item -LiteralPath $old -Destination "$target\LitterPlayer.exe" -Force
    "Testing upgrade from $((Get-Item -LiteralPath $old).VersionInfo.ProductVersion)"
}
Set-Content "$target\unrelated.txt" 'Retain this file'
$before=(Get-FileHash "$target\unrelated.txt").Hash
$ext="$key\Software\Classes\.mp4\OpenWithProgids"
New-ItemProperty -LiteralPath $ext -Name OtherVideoApp -Value "test" | Out-Null
Invoke-LitterTestInstall
$uninstall=Start-Process -FilePath "$target\Uninstall.exe" -ArgumentList '/S' -WindowStyle Hidden -PassThru -Wait
if($uninstall.ExitCode){throw "Uninstall $($uninstall.ExitCode)"}
Start-Sleep -Seconds 1
if((Get-ChildItem -LiteralPath $target -Force).Count -ne 1 -or (Get-FileHash "$target\unrelated.txt").Hash -ne $before){throw 'Unexpected remaining files'}
if((Get-ItemPropertyValue $ext -Name OtherVideoApp) -ne "test"){throw 'Other associations changed'}
if((Get-Item $ext).GetValueNames() -contains 'LitterPlayer.Video'){throw 'Registered association left'}
if((Test-Path "$key\Software\LitterPlayer\Capabilities") -or (Test-Path "$key\Software\Classes\LitterPlayer.Video")){throw 'Registration left'}
"Uninstall verified. Unrelated file and other MP4 handler intact."
if($key -match '^HKCU:\\Software\\LP-Test-[a-f0-9]{32}$'){
    Remove-Item -LiteralPath $key -Recurse -Force
}
Remove-Item -LiteralPath "$target\unrelated.txt",$core,$engine
[IO.Directory]::Delete($target)
