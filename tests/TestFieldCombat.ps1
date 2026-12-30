param([Parameter(Mandatory)][string]$FixtureSave,[Parameter(Mandatory)][string]$TestName,
    [Parameter(Mandatory)][string]$TestPassword,[int]$Port = 36608,[switch]$Travel)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$work = "$root\build\combat-field-$([guid]::NewGuid())"
Write-Output "Field test $work"
if ([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners().Port -contains $Port) { throw 'Port in use' }
foreach ($role in 'Server','Client') {
    & "$root\cmake\StageGame.ps1" -Profile $role -Dest "$work\$role" -Port $Port -LibDir "$root\build\x64\Source\Extensions"
}
$server = "$work\Server"
$client = "$work\Client"
$bin = "$root\build\x64\Source\Engine"
Copy-Item "$bin\Server.exe" $server
Copy-Item "$bin\ClientGL.exe" $client
Copy-Item "$PSScriptRoot\FieldCombat.fos" "$server\scripts"
$world = New-Item "$server\Worlds\Field" -ItemType Directory
Copy-Item -LiteralPath $FixtureSave -Destination "$($world.FullName)\save" -Recurse
$main = "$server\scripts\main.fos"
$encoding = [Text.Encoding]::GetEncoding(28591)
$source = [IO.File]::ReadAllText($main,$encoding)
function Invoke-FieldRun([string]$stage,[int]$seconds,[string]$defines) {
    $text = $source.Replace('cr.StatBase[ST_CURRENT_HP] += heal;', 'if(cr.Id == 1) Log("FIELD heal=" + heal); cr.StatBase[ST_CURRENT_HP] += heal;')
    foreach ($entry in @(
        @{pattern='void critter_init\(Critter& cr, bool firstTime\)'; call='if(cr.Id == 1) Log("FIELD init hp=" + cr.Stat[ST_CURRENT_HP]);'},
        @{pattern='uint loop\(\)'; call='FieldLoop();'},
        @{pattern='void world_save\([^\r\n]+\)'; call='FieldState("save");'},
        @{pattern='void turn_based_process\([^\r\n]+\)'; call='if(cr.Id == fieldFollower) Log(beginTurn ? "FIELD ally started" : "FIELD ally ended");'}
    )) {
        $hook = [regex]("(?m)^" + $entry.pattern + "\s*\{")
        if ($hook.Matches($text).Count -ne 1) { throw "Missing $($entry.pattern)" }
        $prefix = if ($entry.call -eq 'FieldLoop();') { $defines + '#include "FieldCombat.fos"' + "`n" } else { '' }
        $text = $hook.Replace($text, $prefix + '$&' + "`n    " + $entry.call)
    }
    [IO.File]::WriteAllText($main,$text,$encoding)
    $log = "$server\FOnlineServer.log"
    $process = Start-Process "$server\Server.exe" -WorkingDirectory $server -ArgumentList "--Start --FileLog --WorldId Field --SmokeTest $seconds" -WindowStyle Hidden -PassThru
    for ($i=0; $i -lt 180; $i++) {
        if ($process.HasExited) { throw "Server failed. See $log" }
        if ((Test-Path $log) -and (Select-String -Quiet -Path $log -SimpleMatch 'Starting game loop')) { break }
        Start-Sleep -Seconds 1
    }
    if ($i -eq 180) { throw 'Server timeout' }
    $actor = Start-Process "$client\ClientGL.exe" -WorkingDirectory $client -ArgumentList "--CheckFieldCombat --SkipIntro --UserName $TestName --UserPass $TestPassword --ScreenWidth 1024 --ScreenHeight 768" -WindowStyle Hidden -PassThru
    try {
        if (!$process.WaitForExit(($seconds+60)*1000) -or $process.ExitCode) { throw 'Server shutdown failed' }
        if (!$actor.WaitForExit(15000) -or $actor.ExitCode) { throw 'Client shutdown failed' }
    } finally { if (!$actor.HasExited) { $actor.Kill() } }
    Move-Item $log "$work\$stage.log"
    Select-String -Path "$work\$stage.log" -Pattern 'FIELD ' | ForEach-Object { Write-Host $_.Line }
    return Get-Content "$work\$stage.log" -Raw
}
if ($Travel) {
    $result = Invoke-FieldRun 'travel' 75 "#define FIELD_TRAVEL`n"
    $travelLog = Get-Content "$client\clientlogs\*.log" -Raw
    if ($travelLog -notmatch 'Field travel from' -or $travelLog -notmatch 'Field player turn' -or $result -notmatch 'FIELD encounter .*eligible=1') { throw 'No turn-enabled encounter' }
} else {
    $before = Invoke-FieldRun 'fight' 27 ''
    if ($before -notmatch 'FIELD save map=(\d+) follower=(\d+) linked=1 combat=1 eligible=1') { throw 'Missing active combat save' }
    $id = $Matches[2]
    $map = $Matches[1]
    if ($before -notmatch 'FIELD save .* hp=(\d+)') { throw 'Missing saved HP' }
    $hp = $Matches[1]
    $after = Invoke-FieldRun 'reload' 14 "#define FIELD_RELOAD`n#define FIELD_ID $id`n"
    if ($after -notmatch "FIELD init hp=$hp\b") { throw 'Unexpected HP at critter initialization' }
    if ($after -notmatch "FIELD reload map=$map follower=$id linked=1") { throw 'Missing follower on reload' }
    if ($before -notmatch '(?s)FIELD ally started.*FIELD ally ended') { throw 'Missing companion turn' }
}
Write-Output 'Field test passed.'
