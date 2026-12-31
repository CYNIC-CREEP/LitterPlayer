param([switch]$ReuseSamples)
$ErrorActionPreference="Stop"
Set-Location "$PSScriptRoot/.."
if(!$ReuseSamples) { & .\tools\format-samples.ps1 }
$old=$env:LITTER_TEST_FORMATS
$env:LITTER_TEST_FORMATS='1'
try { & .\tools\qa-desktop.ps1 }
finally {
    $env:LITTER_TEST_FORMATS=$old
    Copy-Item build-qa/qa.log build-qa/formats.log -Force
}
