$ErrorActionPreference = 'Stop'
$workspace = Split-Path -Parent $PSScriptRoot
$captureDirectory = Join-Path $workspace 'dist/crash-dumps'
$deadline = (Get-Date).AddMinutes(15)
$gameLog = Join-Path $env:USERPROFILE 'Documents/My Games/Skyrim Special Edition/SKSE/BigText.log'
while ((Get-Date) -lt $deadline) {
    $game = Get-Process SkyrimSE -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($game -and (Test-Path $gameLog) -and (Get-Item $gameLog).LastWriteTime -ge $game.StartTime) {
        if ((Get-Content $gameLog -Raw) -match 'timer active: Interface/Map.swf') {
            $debugger = Join-Path $workspace '.deps/windbg/amd64/cdb.exe'
            $commands = Join-Path $captureDirectory 'exit-commands.txt'
            $log = Join-Path $captureDirectory 'exit-debugger.log'
            $args = '-p ' + $game.Id + ' -cf "' + $commands + '" -logo "' + $log + '"'
            Start-Process -FilePath $debugger -ArgumentList $args -WindowStyle Hidden -Wait
            exit
        }
    }
    Start-Sleep -Seconds 1
}
throw 'Capture expired before the map opened.'
