param([ValidateRange(1024,65535)][int]$Port = 36583)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$server = Join-Path $root "build\world-combat-$([guid]::NewGuid())\Server"
if ([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners().Port -contains $Port) {
    throw "Test port $Port unavailable"
}
Write-Host "World combat test: $server"
& "$root\cmake\StageGame.ps1" -Profile Server -Dest $server -Port $Port -LibDir "$root\build\x64\Source\Extensions"
Copy-Item "$root\build\x64\Source\Engine\Server.exe" $server

function Test-WorldMode([string]$WorldId, [string]$Expected) {
    $arguments = '--Start --FileLog --SmokeTest 4'
    if ($WorldId) { $arguments += " --WorldId $WorldId" }
    $process = Start-Process "$server\Server.exe" -WorkingDirectory $server -ArgumentList $arguments -WindowStyle Hidden -PassThru
    if (!$process.WaitForExit(180000)) { $process.Kill(); throw "Timeout for $WorldId" }
    $log = "$server\FOnlineServer.log"
    if ($process.ExitCode -or !(Select-String -LiteralPath $log -SimpleMatch "World combat mode $Expected" -Quiet)) {
        throw "Expected $Expected for $WorldId. See $log"
    }
    Move-Item $log "$server\combat-$WorldId-$Expected.log"
    Write-Output "Passed $WorldId $Expected"
}

Test-WorldMode '' 'TurnBased'
Test-WorldMode 'Legacy' 'TurnBased'
$cfg = "$server\Worlds\Legacy\sandbox.cfg"
Set-Content $cfg -Encoding ASCII -Value 'Schema=1','CombatMode=RealTime','MultiplayerTurnSeconds=60'
Test-WorldMode 'Legacy' 'RealTime'
Test-WorldMode 'Fresh' 'TurnBased'
