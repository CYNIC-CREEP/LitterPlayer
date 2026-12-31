$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
$compiler="$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
& $compiler /nologo /target:winexe /platform:x64 /out:build-qa\ExitSuite.exe setup\PlayerExit.cs tools\ExitSuite.cs
if($LASTEXITCODE){throw 'Update test harness compile failed'}
try { & .\tools\qa-desktop.ps1 -ExitTest }
finally { Get-Content build-qa/exit-suite.log -ErrorAction SilentlyContinue }
