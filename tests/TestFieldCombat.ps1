param([Parameter(Mandatory)][string]$FixtureSave,[Parameter(Mandatory)][string]$TestName,
    [Parameter(Mandatory)][string]$TestPassword,[int]$Port = 36608,[switch]$Travel,[switch]$PrivateTravel,[switch]$Benchmark,[switch]$Route,[ValidateRange(0,3600)][int]$TurnSeconds = 0)
$ErrorActionPreference = 'Stop'
if ($PrivateTravel -and !$Travel) { throw 'PrivateTravel requires Travel' }
if ($Benchmark) {
    if ($Travel -or $Route) { throw "Run Benchmark separately" }
    $PrivateTravel = $true
}
if ($Route) {
    if ($Travel) { throw 'Run Route separately from Travel' }
    $PrivateTravel = $true
}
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
Set-Content "$world\sandbox.cfg" -Encoding ASCII -Value 'Schema=1','CombatMode=TurnBased',"MultiplayerTurnSeconds=$TurnSeconds"
$main = "$server\scripts\main.fos"
if ($Travel) {
    $movement = "$server\scripts\globalmap_group.fos"
    $latin = [Text.Encoding]::GetEncoding(28591)
    $code = [IO.File]::ReadAllText($movement,$latin)
    $step = 'MoveGlobalGroup(cr, car, curX, curY, toX, toY, speed);'
    $code += @"

bool fieldScheduled = false;
uint FieldPersonal(Critter& cr, int identifier, uint& rate)
{
    Log("FIELD personal=" + (__FullSecond - rate));
    return 0;
}
uint FieldNested(array<uint>@ values)
{
    Log("FIELD nested=" + (__FullSecond - values[0]));
    return 0;
}
uint FieldRepeat(array<uint>@ values)
{
    uint elapsed = __FullSecond - values[0];
    Log("FIELD repeat=" + elapsed);
    if(elapsed == 100)
        CreateTimeEvent(__FullSecond + 50, "FieldNested", values[0], false);
    if(elapsed < 300) return 100;
    return 0;
}
uint FieldDeadline(array<uint>@ values)
{
    Log("FIELD deadline=" + values[0] + " fired=" + __FullSecond);
    return 0;
}
"@
    $probe = @"
if(cr.Id == 1)
{
    Log("FIELD step=" + __FullSecond + " scale=" + __TimeMultiplier);
    if(!fieldScheduled)
    {
        fieldScheduled = true;
        CreateTimeEvent(__FullSecond + 35, "FieldDeadline", __FullSecond + 35, false);
    }
}
"@
    if ($PrivateTravel) {
        $probe = $probe.Replace('fieldScheduled = true;', 'fieldScheduled = true; cr.AddTimeEvent("FieldPersonal", 125, 962001, __FullSecond); CreateTimeEvent(__FullSecond + 100, "FieldRepeat", __FullSecond, false);')
    }
    [IO.File]::WriteAllText($movement,$code.Replace($step,$probe + $step),$latin)
}
$encoding = [Text.Encoding]::GetEncoding(28591)
$source = [IO.File]::ReadAllText($main,$encoding)
if ($Benchmark) {
    $movement = "$server\scripts\globalmap_group.fos"
    $code = [IO.File]::ReadAllText($movement,$encoding)
    $code = $code.Replace('if(++cr.GlobalMapMoveCounter % (__EncounterTime / __GlobalMapMoveTime) == 0)', 'if(false)')
    $code = $code.Replace('void GlobalProcessSetMove(', 'uint benchStart, benchSteps;' + [Environment]::NewLine + 'void GlobalProcessSetMove(')
    $code = ([regex]'void GlobalProcessSetMove\([^{]+\{').Replace($code, '$& if(cr.Id == 1) { benchStart = GetTick(); benchSteps = 0; toX = curX - 120; toY = curY; Log("FIELD origin=" + curX + "," + curY); }')
    $step = 'MoveGlobalGroup(cr, car, curX, curY, toX, toY, speed);'
    $code = $code.Replace($step, 'if(cr.Id == 1 && ++benchSteps == 1) Log("FIELD skill=" + cr.Skill[SK_OUTDOORSMAN] + " car=" + (valid(car) ? 1 : 0) + " speed=" + speed); ' + $step + ' if(cr.Id == 1 && speed == 0) Log("FIELD arrival=" + curX + "," + curY + " steps=" + benchSteps + " ms=" + (GetTick() - benchStart));')
    [IO.File]::WriteAllText($movement,$code,$encoding)
}
if ($Route) {
    $movement = "$server\scripts\globalmap_group.fos"
    $code = [IO.File]::ReadAllText($movement,$encoding)
    $code = $code.Replace('if(++cr.GlobalMapMoveCounter % (__EncounterTime / __GlobalMapMoveTime) == 0)', 'if(false)')
    $code = $code.Replace('MoveGlobalGroup(cr, car, curX, curY, toX, toY, speed);','MoveGlobalGroup(cr, car, curX, curY, toX, toY, speed); if(cr.Id == 1) RouteMove(curX, curY, toX, speed);')
    $code = $code.Replace('void GlobalProcessSetMove(', 'uint routeLeg = 0;' + [Environment]::NewLine + 'void GlobalProcessSetMove(')
    $code = ([regex]'void GlobalProcessSetMove\([^{]+\{').Replace($code, '$& if(cr.Id == 1) Log("ROUTE leg=" + (++routeLeg) + " x=" + curX + " target=" + toX + " clock=" + __FullSecond);')
    $code = ([regex]'void GlobalProcessStopped\([^{]+\{').Replace($code, '$& if(cr.Id == 1) Log("ROUTE stop=" + routeLeg + " x=" + curX + " clock=" + __FullSecond);')
    $code += [Environment]::NewLine + [IO.File]::ReadAllText("$PSScriptRoot\Route.fos")
    [IO.File]::WriteAllText($movement,$code,$encoding)
    $source = ([regex]'bool start\(\)\s*\{').Replace($source,'$& Log("ROUTE start=" + __FullSecond);')
    $source = ([regex]'void world_save\([^{]+\{').Replace($source,'$& Log("ROUTE saved=" + __FullSecond);')
    $source = ([regex]'void critter_init\(Critter& cr, bool firstTime\)\s*\{').Replace($source,'$& if(cr.Id == 1) { array<uint> data, args; uint delay = 0; if(GetAnyData("test.route", data) && GetTimeEvent(data[0], delay, args)) Log("ROUTE restored=" + cr.WorldX + "," + cr.WorldY + " due=" + (__FullSecond + delay)); }')
}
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
    $options = "--SmokeTest $seconds"
    if ($PrivateTravel) {
        $key = [guid]::NewGuid().ToString('N')
        $ready = [Threading.EventWaitHandle]::new($false,'ManualReset',"Local\SPP-$key-ready")
        $stop = [Threading.EventWaitHandle]::new($false,'ManualReset',"Local\SPP-$key-stop")
        $options = "--LocalSession $key --SessionOwner $PID --SessionPort $Port"
    }
    $process = Start-Process "$server\Server.exe" -WorkingDirectory $server -ArgumentList "--Start --FileLog --WorldId Field $options" -WindowStyle Hidden -PassThru
    for ($i=0; $i -lt 180; $i++) {
        if ($process.HasExited) { throw "Server failed. See $log" }
        if ((Test-Path $log) -and (Select-String -Quiet -Path $log -SimpleMatch 'Starting game loop')) { break }
        Start-Sleep -Seconds 1
    }
    if ($i -eq 180) { throw 'Server timeout' }
    $check = if ($stage -eq 'reload') { '--CheckFieldCombat --CheckRestoredTurn' } else { '--CheckFieldCombat' }
    if ($Route) {
        $check += if ($stage -eq 'route') { ' --CheckRoute' } else { ' --CheckRouteReload' }
    }
    $actor = Start-Process "$client\ClientGL.exe" -WorkingDirectory $client -ArgumentList "$check --SkipIntro --UserName $TestName --UserPass $TestPassword --ScreenWidth 1024 --ScreenHeight 768" -WindowStyle Hidden -PassThru
    try {
        if ($PrivateTravel) {
            if ($Route -or $Benchmark) {
                $marker = if ($Benchmark) { "FIELD arrival=" } elseif ($stage -eq 'route') { 'ROUTE underway=' } else { 'ROUTE fired=' }
                for ($i=0; $i -lt $seconds*10; $i++) {
                    if ($process.HasExited -or (Select-String -SimpleMatch $marker -Path $log -Quiet)) { break }
                    Start-Sleep -Milliseconds 100
                }
                if ($stage -ne 'route') { Start-Sleep -Milliseconds 750 }
            } else { Start-Sleep -Seconds $seconds }
            [void]$stop.Set()
        }
        if (!$process.WaitForExit(($seconds+60)*1000) -or $process.ExitCode) { throw 'Server shutdown failed' }
        if (!$actor.WaitForExit(15000) -or $actor.ExitCode) { throw 'Client shutdown failed' }
    } finally {
        if ($PrivateTravel) { [void]$stop.Set(); $stop.Dispose(); $ready.Dispose() }
        if (!$actor.HasExited) { $actor.Kill() }
    }
    Move-Item $log "$work\$stage.log"
    Select-String -Path "$work\$stage.log" -Pattern 'FIELD ' | ForEach-Object { Write-Host $_.Line }
    return Get-Content "$work\$stage.log" -Raw
}
if ($Benchmark) {
    $field = "$server\scripts\FieldCombat.fos"
    $template = [IO.File]::ReadAllText($field,$encoding)
    foreach ($car in 0,1) {
        foreach ($skill in 0,100) {
            $setup = "player.SkillBase[SK_OUTDOORSMAN] += $skill - player.Skill[SK_OUTDOORSMAN]; "
            if ($car) { $setup += 'Item@ buggy = player.AddItem(PID_BUGGY, 1); buggy.Charge = 10000; buggy.Deterioration = 0; ' }
            $transit = 'player.TransitToGlobal(false);'
            [IO.File]::WriteAllText($field,$template.Replace($transit,$setup + $transit),$encoding)
            $result = Invoke-FieldRun "speed-$car-$skill" 65 "#define FIELD_TRAVEL`n"
            if ($result -notmatch "FIELD skill=$skill car=$car speed=" -or $result -notmatch 'FIELD arrival=([\d.]+),([\d.]+) steps=(\d+) ms=(\d+)') { throw 'Missing speed trial' }
            $steps = [int]$Matches[3]
            $endX = [double]$Matches[1]
            $endY = [double]$Matches[2]
            if ($result -notmatch 'FIELD origin=([\d.]+),([\d.]+)') { throw 'Missing origin' }
            if (!$car -and !$skill) { $startX = [double]$Matches[1]; $startY = [double]$Matches[2] }
            if ($startX -ne [double]$Matches[1] -or $startY -ne [double]$Matches[2] -or
                $endX -ne ($startX - 120) -or $endY -ne $startY) { throw 'Route mismatch' }
            if (!$skill) { $baseline = $steps }
            elseif (($car -and $steps -ne $baseline) -or (!$car -and $steps -ge $baseline)) { throw 'Unexpected travel speed' }
            if ($car -ne 1 -or $skill -ne 100) {
                Move-Item -LiteralPath "$world\save" -Destination "$work\save-$car-$skill"
                Copy-Item -LiteralPath $FixtureSave -Destination "$world\save" -Recurse
            }
        }
    }
} elseif ($Route) {
    $before = Invoke-FieldRun 'route' 55 "#define FIELD_TRAVEL`n"
    if ($before -notmatch 'ROUTE underway=') { throw 'Did not reach third leg' }
    $after = Invoke-FieldRun 'routeReload' 25 "#define FIELD_ROUTE_RELOAD`n"
    $legs = [regex]::Matches($before,'ROUTE leg=(\d+) x=([\d.]+) target=(\d+) clock=(\d+)')
    $stops = [regex]::Matches($before,'ROUTE stop=(\d+) x=([\d.]+) clock=(\d+)')
    if ($legs.Count -ne 3 -or $stops.Count -lt 2) { throw 'Missing route legs or stops' }
    if ($stops[0].Groups[2].Value -ne $legs[0].Groups[3].Value) { throw 'Missed destination' }
    if ($stops[1].Groups[2].Value -eq $legs[1].Groups[3].Value) { throw 'Stop reached destination' }
    for ($i=0; $i -lt 2; $i++) {
        $leg = $i + 1
        $moves = [regex]::Matches($before,"ROUTE move=$leg ")
        $idle = [int]$legs[$leg].Groups[4].Value - [int]$legs[$i].Groups[4].Value - 1800*$moves.Count
        if (!$moves.Count -or $idle -lt 10 -or $idle -gt 120 -or
            $stops[$i].Groups[2].Value -ne $legs[$leg].Groups[2].Value) { throw "Unexpected travel or idle time on leg $leg ($idle)" }
    }
    $saved = [int]([regex]::Matches($before,'ROUTE saved=(\d+)') | Select-Object -Last 1).Groups[1].Value
    $last = [regex]::Matches($before,'ROUTE underway=(\d+,\d+) due=(\d+)') | Select-Object -Last 1
    $steps = [regex]::Matches($before,'ROUTE move=3 ').Count
    if ($saved -ne [int]$legs[2].Groups[4].Value + 1800*$steps) { throw "Incomplete movement credit at save $saved" }
    $pos = $last.Groups[1].Value
    $due = $last.Groups[2].Value
    if (!$after.Contains("ROUTE start=$saved") -or !$after.Contains("ROUTE restored=$pos due=$due")) { throw 'Travel state changed on restart' }
    if ($before.Contains('ROUTE fired=') -or !$after.Contains("ROUTE fired=$due") -or
        [regex]::Matches($after,'ROUTE fired=').Count -ne 1) { throw 'Pending event lost or repeated' }
    Write-Output "Route restored at $pos second $saved, fired once at $due"
} elseif ($Travel) {
    $result = Invoke-FieldRun 'travel' 75 "#define FIELD_TRAVEL`n"
    $steps = [regex]::Matches($result,'FIELD step=(\d+) scale=(\d+)')
    if ($steps.Count -lt 5) { throw 'Too few movement samples' }
    $elapsed = [int]$steps[4].Groups[1].Value - [int]$steps[0].Groups[1].Value
    $scale = [int]$steps[0].Groups[2].Value
    $expected = if ($PrivateTravel) { 4 * 1800 } else { $scale }
    if (($PrivateTravel -and $elapsed -ne $expected) -or [math]::Abs($elapsed - $expected) -gt $scale / 2) { throw "Unexpected travel time $elapsed (expected $expected)" }
    $events = [regex]::Matches($result,'FIELD deadline=(\d+) fired=(\d+)')
    if ($events.Count -ne 1 -or $events[0].Index -ge $steps[$steps.Count-1].Index) { throw 'Missing or repeated travel event' }
    $late = [int]$events[0].Groups[2].Value - [int]$events[0].Groups[1].Value
    if ($late -lt 0 -or $late -gt $scale) { throw "Travel event offset $late" }
    if ($PrivateTravel) {
        $sequence = [regex]::Matches($result,'FIELD (repeat|nested|personal)=(\d+)') | ForEach-Object { $_.Value }
        if ($late -ne 0 -or ($sequence -join ',') -ne 'FIELD repeat=100,FIELD personal=125,FIELD nested=150,FIELD repeat=200,FIELD repeat=300') {
            throw "Incorrect private event order or deadline: $late / $sequence"
        }
    }
    $local = [regex]::Matches($result,'FIELD local=(\d+) scale=(\d+) tick=(\d+)')
    if ($local.Count -lt 3) { throw 'Missing local clock samples' }
    $localScale = if ($PrivateTravel) { 1 } else { $scale }
    foreach ($sample in $local) {
        if ([int]$sample.Groups[2].Value -ne $localScale) { throw 'Wrong local multiplier' }
    }
    $localDelta = [int]$local[$local.Count-1].Groups[1].Value - [int]$local[0].Groups[1].Value
    $ms = [long]$local[$local.Count-1].Groups[3].Value - [long]$local[0].Groups[3].Value
    $normal = $ms * $localScale / 1000
    if ($ms -lt 900 -or [math]::Abs($localDelta - $normal) -gt 1.1) { throw "Unexpected local time $localDelta" }
    $travelLog = Get-Content "$client\clientlogs\*.log" -Raw
    if ($travelLog -notmatch 'Field travel from' -or $travelLog -notmatch 'Field player turn' -or $result -notmatch 'FIELD encounter .*eligible=1') { throw 'No turn-enabled encounter' }
} else {
    $before = Invoke-FieldRun 'fight' 27 ''
    if ($before -notmatch 'FIELD save map=(\d+) follower=(\d+) linked=1 combat=1 eligible=1') { throw 'Missing active combat save' }
    $id = $Matches[2]
    $map = $Matches[1]
    if ($before -notmatch 'FIELD save .* hp=(\d+)') { throw 'Missing saved HP' }
    $hp = $Matches[1]
    $after = Invoke-FieldRun 'reload' 20 "#define FIELD_RELOAD`n#define FIELD_ID $id`n"
    if ($after -notmatch "FIELD init hp=$hp\b") { throw 'Unexpected HP at critter initialization' }
    if ($after -notmatch "FIELD reload map=$map follower=$id linked=1") { throw 'Missing follower on reload' }
    if ($before -notmatch 'FIELD save .* ap=4 order=([-0-9]+)') { throw 'Missing partial AP or turn order' }
    $order = $Matches[1]
    if ($after -notmatch "FIELD reload .*combat=1 .*ap=4 order=$order\s") { throw 'Changed combat, AP or turn order' }
    if ($before -notmatch 'Combat saved (map=\d+ actor=1 .*?timeout=0 remaining=(\d+))\.') { throw 'No player turn saved' }
    $snapshot = $Matches[1]
    $remaining = [long]$Matches[2]
    if (!$after.Contains("Combat loaded $snapshot.") -or !$after.Contains("Combat resumed map=$map actor=1 remaining=$remaining.")) { throw 'Changed turn state' }
    if ((!$TurnSeconds -and $remaining -ne 4294967295) -or ($TurnSeconds -and ($remaining -le 0 -or $remaining -ge 1000*$TurnSeconds))) { throw 'Wrong duration' }
    if ($after -notmatch '(?s)FIELD reload .*FIELD ally started.*FIELD ally ended') { throw 'Restored turn did not advance to companion' }
    if ($before -notmatch '(?s)FIELD ally started.*FIELD ally ended') { throw 'Missing companion turn' }
}
Write-Output 'Field test passed.'
