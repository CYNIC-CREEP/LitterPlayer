param([string[]]$Cases=@("watch","reopen","pause","short","explicit","disabled","finish","completed","missing"),[guid]$RunId=[guid]::NewGuid())
$ErrorActionPreference="Stop"
Set-Location "$PSScriptRoot/.."
New-Item -ItemType Directory -Force build-qa/queue | Out-Null
foreach($n in @(10,1,2)){Copy-Item assets/Sundown.mp4 "build-qa/queue/片段 $n.mp4" -Force}
$oldId=$env:LITTER_RESTART_ID
$oldCase=$env:LITTER_RESTART_CASE
$env:LITTER_RESTART_ID=$RunId.ToString()
$log="build-qa/restart-$RunId.log"
"Restart test $RunId"
try {
    foreach($stage in $Cases) {
        if ($stage -eq "missing") {
            $fixture=Join-Path "$pwd\build-qa\restarts\$RunId\LitterPlayer" "临时课程.mp4"
            Rename-Item -LiteralPath $fixture -NewName "已移动.mp4"
        }
        $env:LITTER_RESTART_CASE=$stage
        try {& .\tools\qa-desktop.ps1}
        finally {Get-Content build-qa/qa.log -Encoding utf8 | Add-Content $log -Encoding utf8}
    }
} finally {
    $env:LITTER_RESTART_ID=$oldId
    $env:LITTER_RESTART_CASE=$oldCase
}
