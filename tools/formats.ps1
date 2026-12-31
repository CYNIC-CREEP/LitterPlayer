$formats=Get-Content "$PSScriptRoot/../src/formats.txt" | Where-Object {$_ -match '^[a-z0-9]+$'}
$lines=@('!macro EachVideoFormat operation') + @($formats | ForEach-Object {'    !insertmacro ${operation} '+$_}) + @('!macroend')
$lines | Set-Content -Encoding ASCII "$PSScriptRoot/../build/formats.nsh"
