param([ValidateRange(1024,65535)][int]$Port = 36597, [string]$FixtureSave, [string]$FirstName, [string]$SecondName, [string]$TestPassword, [switch]$Unlimited, [switch]$NpcAttack)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$server = Join-Path $root "build\duo-turn-$([guid]::NewGuid())\Server"
if ([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners().Port -contains $Port) {
    throw "Test port $Port unavailable"
}
Write-Host "Duo turn test: $server"
& "$root\cmake\StageGame.ps1" -Profile Server -Dest $server -Port $Port -LibDir "$root\build\x64\Source\Extensions"
Copy-Item "$root\build\x64\Source\Engine\Server.exe" $server
Copy-Item "$PSScriptRoot\DuoTurn.fos" "$server\scripts"
# Inject only into the disposable copy. Preserve the original script encoding.
$main = "$server\scripts\main.fos"
$encoding = [Text.Encoding]::GetEncoding(28591)
$text = [IO.File]::ReadAllText($main,$encoding)
$loop = [regex]'(?m)^uint loop\(\)\s*\{'
if ($loop.Matches($text).Count -ne 1) { throw 'Expected one main loop' }
$text = $loop.Replace($text, '#include "DuoTurn.fos"' + "`n" + '$&' + "`n    CheckDuoTurn();")
if ($NpcAttack) {
    $text = $text.Replace('#include "DuoTurn.fos"', "#define DUO_NPC`n" + '#include "DuoTurn.fos"')
    $callback = [regex]'(?m)^void turn_based_process\(Map& map, Critter& cr, bool beginTurn\)\s*\{'
    if ($callback.Matches($text).Count -ne 1) { throw 'Missing turn callback' }
    $text = $callback.Replace($text, '$&' + "`n" + '    if(cr.Id == duoNpcId) Log(beginTurn ? "Duo NPC began" : "Duo NPC ended");')
}
[IO.File]::WriteAllText($main,$text,$encoding)

if (!$FixtureSave -or !$FirstName -or !$SecondName -or !$TestPassword) { throw 'Provide disposable ID 1 and 2 fixture accounts' }
$world = New-Item "$server\Worlds\Duo" -ItemType Directory
Copy-Item -LiteralPath $FixtureSave -Destination "$($world.FullName)\save" -Recurse
$seconds = if ($Unlimited) { 0 } else { 20 }
$duration = if ($Unlimited) { '4294967295' } else { '20000' }
Set-Content "$($world.FullName)\sandbox.cfg" -Encoding ASCII -Value 'Schema=1','CombatMode=TurnBased',"MultiplayerTurnSeconds=$seconds"
$base = Split-Path $server -Parent
foreach ($slot in 0,1) {
    & "$root\cmake\StageGame.ps1" -Profile Client -Dest "$base\Client$slot" -Port $Port
    Copy-Item "$root\build\x64\Source\Engine\ClientGL.exe" "$base\Client$slot"
}
function Start-DuoActor([int]$slot,[string]$name,[string]$extra) {
    $dir = "$base\Client$slot"
    Start-Process "$dir\ClientGL.exe" -WorkingDirectory $dir -ArgumentList "--CheckDuoTurn --SkipIntro --UserName $name --UserPass $TestPassword --ScreenWidth 1024 --ScreenHeight 768 $extra" -WindowStyle Hidden -PassThru
}
$serverProcess = Start-Process "$server\Server.exe" -WorkingDirectory $server -ArgumentList '--Start --FileLog --WorldId Duo --SmokeTest 55' -WindowStyle Hidden -PassThru
$actors = @()
try {
    $log = "$server\FOnlineServer.log"
    for ($i=0; $i -lt 180; ++$i) {
        if ($serverProcess.HasExited) { throw 'Early server exit' }
        if ((Test-Path $log) -and (Select-String -Quiet -Path $log -SimpleMatch 'Starting game loop')) { break }
        Start-Sleep -Seconds 1
    }
    if ($i -eq 180) { throw 'Server startup timeout' }
    $names = @($FirstName,$SecondName)
    foreach ($slot in 0,1) { $actors += Start-DuoActor $slot $names[$slot] '' }
    while (!$actors[0].HasExited -and !$actors[1].HasExited -and !$serverProcess.HasExited) { Start-Sleep -Milliseconds 100 }
    if ($serverProcess.HasExited) { throw 'Neither client received the turn' }
    $slot = if ($actors[0].HasExited) { 0 } else { 1 }
    $initial = Get-Content "$base\Client$slot\clientlogs\*.log" -Raw
    if ($initial -notmatch "Duo owner (\d+) duration $duration") { throw 'Missing full first turn' }
    $id = $Matches[1]
    if (!$Unlimited) {
        Write-Output "Rejoining actor $id"
        Start-Sleep -Seconds 2
        $actors += Start-DuoActor $slot $names[$slot] '--Start'
        if (!$actors[2].WaitForExit(18000)) { throw 'Rejoin timeout' }
        $last = Get-ChildItem "$base\Client$slot\clientlogs\*.log" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
        if ((Get-Content $last.FullName -Raw) -notmatch "Duo owner $id duration (\d+)") { throw 'No resumed turn' }
        $left = [int]$Matches[1]
        if ($left -le 0 -or $left -ge 16000) { throw "Unexpected remainder $left" }
        Write-Output "Resumed with $left ms"
    }
    $other = 1 - $slot
    $handoffTimeout = if ($Unlimited) { 12000 } else { 30000 }
    if (!$actors[$other].WaitForExit($handoffTimeout)) { throw 'Second actor timeout' }
    $observer = Get-Content "$base\Client$other\clientlogs\*.log" -Raw
    if ((!$NpcAttack -and $observer -notmatch "Duo actor $id duration $duration") -or $observer -notmatch "Duo owner (?!$id )\d+ duration $duration") { throw 'Observer or turn handoff failed' }
    if (!$serverProcess.WaitForExit(60000) -or $serverProcess.ExitCode) { throw 'Server shutdown failed' }
    if ($NpcAttack -and (Get-Content $log -Raw) -notmatch '(?s)Duo NPC attack scheduled.*Duo NPC began.*Duo NPC ended') {
        throw 'Missing NPC combat cycle'
    }
    Write-Output "Duo turn passed. Limit $seconds seconds."
}
finally {
    foreach ($actor in $actors) { if (!$actor.HasExited) { $actor.Kill() } }
}
