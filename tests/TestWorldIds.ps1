param([ValidateRange(1024,65535)][int]$Port = 36562)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$server = Join-Path $root "build/world-ids-$([guid]::NewGuid())/Server"
if ([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners().Port -contains $Port) {
    throw "Test port $Port unavailable"
}
Write-Output "Isolated server $server"
& "$root/cmake/StageGame.ps1" -Profile Server -Dest $server -Port $Port -LibDir "$root/build/x64/Source/Extensions"
Copy-Item "$root/build/x64/Source/Engine/Server.exe" $server

function Invoke-WorldRun([string]$Options, [int]$Expected = 0) {
    $p = Start-Process "$server/Server.exe" -WorkingDirectory $server -WindowStyle Hidden -PassThru -ArgumentList "--Start --FileLog --SmokeTest 2 $Options"
    if (!$p.WaitForExit(240000)) { $p.Kill(); throw "Timeout for $Options" }
    if ($p.ExitCode -ne $Expected) { throw "Exit $($p.ExitCode) for $Options, expected $Expected" }
    if (!$Expected -and !(Select-String -Path "$server/FOnlineServer.log" -SimpleMatch 'World committed' -Quiet)) {
        throw "No commit for $Options"
    }
}

function Get-WorldFiles([string]$Directory) {
    (Get-ChildItem -LiteralPath $Directory -File -Recurse -Force | Sort-Object FullName | ForEach-Object {
        "$($_.FullName) $((Get-FileHash -LiteralPath $_.FullName).Hash)"
    }) -join "`n"
}

foreach ($bad in '--WorldId', '--WorldId ../escape', '--WorldId CON', '--WorldId A --WorldId B', '--WorldId=A') {
    Invoke-WorldRun $bad 2
}
$a = "$server/Worlds/A"
$b = "$server/Worlds/B"
Invoke-WorldRun '--WorldId A'
if (!(Test-Path "$a/save-backups/current/world0001.fo")) { throw 'Missing first A backup' }
Set-Content "$a/save/publishing" 'interrupted' -Encoding ASCII
$first = Get-WorldFiles $a
$cfg = "$server/Server.cfg"
$encoding = [Text.Encoding]::GetEncoding(28591)
$original = [IO.File]::ReadAllText($cfg, $encoding)
if (!$original.Contains('WorldSaveManager=1')) { throw 'Unexpected save manager default' }
[IO.File]::WriteAllText($cfg, $original.Replace('WorldSaveManager=1','WorldSaveManager=0'), $encoding)
Invoke-WorldRun '--WorldId B'
[IO.File]::WriteAllText($cfg, $original, $encoding)
if ($first -cne (Get-WorldFiles $a)) { throw 'B modified A' }
if (!(Test-Path "$b/save-backups/current/world0001.fo")) { throw 'Missing first B backup' }
$second = Get-WorldFiles $b
Invoke-WorldRun '--WorldId A' 1
if (!(Select-String -Path "$server/FOnlineServer.log" -SimpleMatch 'Interrupted world publication' -Quiet)) {
    throw 'A did not detect interruption'
}
& "$server/Restore-World.ps1" -WorldId A
Invoke-WorldRun '--WorldId A'
if (!(Test-Path "$a/save/world0002.fo") -or $second -cne (Get-WorldFiles $b)) { throw 'A restore or isolation failed' }
if ((Test-Path "$server/save") -or (Test-Path "$server/save-backups")) { throw 'Named world used legacy storage' }
$named = Get-WorldFiles "$server/Worlds"
Invoke-WorldRun ''
if (!(Test-Path "$server/save/world0001.fo") -or $named -cne (Get-WorldFiles "$server/Worlds")) {
    throw 'Legacy world isolation failed'
}
# Missing live data must consult only the backups belonging to the selected world.
Invoke-WorldRun '--WorldId Fresh'
if (!(Test-Path "$server/Worlds/Fresh/save/world0001.fo")) { throw 'Legacy backup blocked a fresh world' }
[IO.Directory]::Move("$b/save", "$b/held-for-test")
Invoke-WorldRun '--WorldId B' 1
if (!(Select-String -Path "$server/FOnlineServer.log" -SimpleMatch 'Missing world with existing backups' -Quiet)) {
    throw 'B lost its backup guard'
}
Write-Output 'World ID checks passed.'
