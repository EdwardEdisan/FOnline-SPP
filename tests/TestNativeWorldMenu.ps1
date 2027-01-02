param([ValidateRange(1024,65535)][int]$Port = 36575, [string]$FixtureSave, [string]$TestName, [string]$TestPassword, [switch]$CheckSoloTurn, [switch]$CheckLiveRules, [switch]$CheckReload, [switch]$CheckQuick, [switch]$CheckAuto, [switch]$CheckContinue, [switch]$CheckPause, [switch]$CheckQuestClock, [switch]$CheckControls, [switch]$CheckEffects, [switch]$CheckCombatPause, [switch]$CheckPauseEdges, [switch]$CheckRest, [switch]$CheckWorldRest,
    [ValidateSet('Partial','Poison','PoisonEdge','PoisonLimit','Companion','Drug','Enemy','Combat')][string]$RestTrial)
if ($CheckContinue -and (!$FixtureSave -or $CheckReload -or $CheckQuick -or $CheckAuto -or $CheckLiveRules -or $CheckSoloTurn)) {
    throw 'Run Continue separately with a disposable login fixture'
}
function Assert-MentatsPhases([string]$trialLog) {
    $phases = [regex]::Matches($trialLog,'TRIAL stage=(\d+) time=(\d+) int=(\d+)')
    if ($phases.Count -lt 3) { throw 'Missing Mentats phases' }
    $start = $phases[0].Groups
    $expiry = $phases[1].Groups
    $normal = $phases[2].Groups
    if ($start[1].Value -ne '0' -or $expiry[1].Value -ne '1' -or $normal[1].Value -ne '2' -or
        [long]$expiry[2].Value - [long]$start[2].Value -ne 36000 -or
        [long]$normal[2].Value - [long]$expiry[2].Value -ne 120 -or
        [int]$expiry[3].Value -ne [int]$start[3].Value + 1 -or $normal[3].Value -ne $start[3].Value) {
        throw 'Unexpected Mentats duration or Intelligence change'
    }
}

if ($CheckQuestClock) {
    if ($RestTrial -or $CheckRest -or $CheckWorldRest -or $CheckPauseEdges) { throw 'Use a separate quest fixture' }
    $CheckPause = $true
}
if ($CheckQuick) { $CheckReload = $true }
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dest = "$root\build\local-session-$([guid]::NewGuid())"
Write-Output "Test installation $dest"
if ([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners().Port -contains $Port) {
    throw "Port $Port unavailable"
}
foreach ($role in 'Client','Server') {
    & "$root\cmake\StageGame.ps1" -Profile $role -Dest "$dest\$role" -LibDir "$root\build\x64\Source\Extensions" -Port $Port
}
$bin = "$root\build\x64\Source\Engine"
Copy-Item "$bin\Server.exe" "$dest\Server"
Copy-Item "$bin\ClientGL.exe" "$dest\FOnline.exe"
if ($CheckReload -and (!$FixtureSave -or $CheckLiveRules -or $CheckSoloTurn)) { throw 'Use a separate login fixture for reload' }
$arguments = '--CheckWorldMenu'
if ($CheckControls) {
    if (!$FixtureSave) { throw 'Controls need a private login fixture' }
    $arguments += ' --CheckControls'
}
if ($CheckEffects -or $RestTrial -eq 'Drug') {
    $encoding = [Text.Encoding]::GetEncoding(28591)
    $drugs = "$dest\Server\scripts\drugs.fos"
    $code = [IO.File]::ReadAllText($drugs,$encoding)
    $code = ([regex]'uint ProcessDrug\([^{]+\{').Replace($code,'$& if(cr.Id == 1 && drugPid == PID_MENTATS) Log("TRIAL stage=" + RATE_TO_STAGE(rate) + " time=" + __FullSecond + " int=" + cr.Stat[ST_INTELLECT]);')
    [IO.File]::WriteAllText($drugs,$code,$encoding)
}
if ($RestTrial) {
    if (!$FixtureSave -or $CheckRest -or $CheckWorldRest) { throw 'Use a separate rest trial fixture' }
    $arguments += ' --RestTrial'
    $main = "$dest\Server\scripts\main.fos"
    $encoding = [Text.Encoding]::GetEncoding(28591)
    $source = [IO.File]::ReadAllText($main,$encoding)
    $hook = [regex]'(?m)^void map_critter_in\(Map& map, Critter& cr\)\s*\{'
    if ($hook.Matches($source).Count -ne 1) { throw 'Missing rest trial hook' }
    $setup = switch ($RestTrial) {
        Partial { 'cr.StatBase[ST_CURRENT_HP] -= 30; Log("TRIAL injured");' }
        { $_ -in 'Poison','PoisonEdge','PoisonLimit' } {
            $source += [Environment]::NewLine + 'import void AffectPoison(Critter& cr, int value) from "poison";'
            $hp = switch ($RestTrial) { Poison { 100 } PoisonEdge { 10 } PoisonLimit { 9 } }
            "cr.StatBase[ST_CURRENT_HP] = $hp; AffectPoison(cr, 12); " +
                'cr.StatBase[ST_POISONING_LEVEL] = 11; Log("TRIAL poison=" + cr.Stat[ST_POISONING_LEVEL]);'
        }
        Companion {
            $source += [Environment]::NewLine + 'import void AffectPoison(Critter& cr, int value) from "poison";'
            $probe = [IO.File]::ReadAllText("$PSScriptRoot\RestProbe.fos")
            $probe = $probe.Replace('ally.Stat[ST_MAX_LIFE] - 5;', '10; AffectPoison(ally, 12); ally.StatBase[ST_POISONING_LEVEL] = 11; Log("ALLY poisoned=" + ally.Id);')
            [IO.File]::WriteAllText("$dest\Server\scripts\RestProbe.fos",$probe,$encoding)
            $source = ([regex]'(?m)^uint loop\(\)\s*\{').Replace($source, '#include "RestProbe.fos"' + [Environment]::NewLine + '$& RestProbe();')
            ''
        }
        Drug {
            'Item@ dose = cr.AddItem(PID_MENTATS, 1); UseDrug(cr, dose);'
        }
        Enemy {
            'for(int x = -3; x <= 3; x++) for(int y = -3; y <= 3; y++) { Critter@ npc = map.AddNpc(1, cr.HexX+x, cr.HexY+y, 0, null, null, ""); if(valid(npc)) { npc.AddEnemyInStack(cr.Id); Log("TRIAL enemy=" + npc.CheckEnemyInStack(cr.Id)); return; } }'
        }
        Combat {
            Copy-Item "$PSScriptRoot\SoloTurn.fos" "$dest\Server\scripts"
            $source = ([regex]'(?m)^uint loop\(\)\s*\{').Replace($source,'#include "SoloTurn.fos"' + [Environment]::NewLine + '$& CheckSoloTurn();')
            'Log("TRIAL combat");'
        }
    }
    $source = $hook.Replace($source, '$& if(cr.Id == 1) { ' + $setup + ' }')
    [IO.File]::WriteAllText($main,$source,$encoding)
    $trialArgs = if ($RestTrial -in 'Combat','Enemy','PoisonLimit') { ' --Blocked' } else { " --$RestTrial" }
}
if ($CheckEffects -or ($RestTrial -eq 'Companion') -or $CheckCombatPause) {
    if (!$FixtureSave -or ($CheckEffects -and $CheckCombatPause) -or (($CheckEffects -or $CheckCombatPause) -and $RestTrial)) { throw 'Use separate clock fixtures' }
    $scripts = "$dest\Server\scripts"
    $encoding = [Text.Encoding]::GetEncoding(28591)
    $main = "$scripts\main.fos"
    $source = [IO.File]::ReadAllText($main,$encoding)
    $loop = [regex]'(?m)^uint loop\(\)\s*\{'
    if ($CheckCombatPause) {
        $arguments += ' --CheckCombatPause'
        Copy-Item "$PSScriptRoot\FieldCombat.fos" $scripts
        $source = $loop.Replace($source,'#include "FieldCombat.fos"' + [Environment]::NewLine + '$& FieldLoop();')
        # Clear NPC idle wait because ProcessAI ends a turn immediately for a waiting NPC.
        $source = ([regex]'void turn_based_process\([^{]+\{').Replace($source,'$& if(cr.IsNpc() && beginTurn) cr.Wait(0); if(cr.IsNpc()) Log("AI " + (beginTurn ? "begin=" : "end=") + cr.Id + " ap=" + cr.Stat[ST_CURRENT_AP]);')
    } else {
        $path = "$scripts\poison.fos"
        $code = [IO.File]::ReadAllText($path,$encoding)
        $hit = 'cr.StatBase[ST_CURRENT_HP] -= poisonDamage;'
        $code = $code.Replace($hit,$hit + ' Log("TOX actor=" + cr.Id + " hp=" + cr.Stat[ST_CURRENT_HP] + " level=" + cr.Stat[ST_POISONING_LEVEL] + " time=" + __FullSecond);')
        [IO.File]::WriteAllText($path,$code,$encoding)
    }
    if ($CheckEffects) {
        $arguments += ' --CheckEffects'
        $source += [Environment]::NewLine + 'import void AffectPoison(Critter& cr, int value) from "poison";'
        $source = $loop.Replace($source,'uint travelLoops = 0;' + [Environment]::NewLine + '$& Critter@ actor = GetCritter(1); if(valid(actor) && !_IsOffline(actor) && ++travelLoops == 6) { AffectPoison(actor, 12); actor.StatBase[ST_POISONING_LEVEL] = 11; Item@ dose = actor.AddItem(PID_MENTATS, 1); UseDrug(actor, dose); actor.TransitToGlobal(false); }')
        $path = "$scripts\globalmap_group.fos"
        $code = [IO.File]::ReadAllText($path,$encoding)
        $code = $code.Replace('if(++cr.GlobalMapMoveCounter % (__EncounterTime / __GlobalMapMoveTime) == 0)', 'if(false)')
        $move = 'MoveGlobalGroup(cr, car, curX, curY, toX, toY, speed);'
        $code = $code.Replace($move,'if(cr.Id == 1) Log("EFFECT step=" + __FullSecond + " hp=" + cr.Stat[ST_CURRENT_HP] + " int=" + cr.Stat[ST_INTELLECT] + " poison=" + cr.Stat[ST_POISONING_LEVEL]); ' + $move)
        [IO.File]::WriteAllText($path,$code,$encoding)
    }
    [IO.File]::WriteAllText($main,$source,$encoding)
}
if ($CheckWorldRest) {
    if (!$FixtureSave -or $CheckRest) { throw 'World rest needs a separate local fixture' }
    $arguments += ' --CheckWorldRest'
    $main = "$dest\Server\scripts\main.fos"
    $encoding = [Text.Encoding]::GetEncoding(28591)
    $source = [IO.File]::ReadAllText($main,$encoding)
    $hook = [regex]'(?m)^uint loop\(\)\s*\{'
    $source = $hook.Replace($source, 'uint restLoops = 0;' + [Environment]::NewLine + '$& Critter@ traveller = GetCritter(1); if(valid(traveller) && !_IsOffline(traveller) && ++restLoops == 6) traveller.TransitToGlobal(false);')
    [IO.File]::WriteAllText($main,$source,$encoding)
}
if ($CheckRest) {
    if (!$FixtureSave) { throw 'Rest needs a local fixture' }
    $arguments += ' --CheckRest'
    $main = "$dest\Server\scripts\main.fos"
    $encoding = [Text.Encoding]::GetEncoding(28591)
    $source = [IO.File]::ReadAllText($main,$encoding)
    $hook = [regex]'(?m)^void map_critter_in\(Map& map, Critter& cr\)\s*\{'
    if ($hook.Matches($source).Count -ne 1) { throw 'Missing rest hook' }
    $source = $hook.Replace($source, '$& if(cr.Id == 1 && __TimeMultiplier == 1 && REAL_MS(500) == 1 && REAL_MS(0) == 0) { cr.StatBase[ST_CURRENT_HP] -= 30; CreateTimeEvent(__FullSecond + 12000, "RestDamage", cr.Id, false); }')
    $source = ([regex]'(?m)^uint loop\(\)\s*\{').Replace($source, '#include "RestProbe.fos"' + [Environment]::NewLine + '$& RestProbe();')
    Copy-Item "$PSScriptRoot\RestProbe.fos" "$dest\Server\scripts"
    $source += [Environment]::NewLine + 'uint RestDamage(array<uint>@ values) { Critter@ actor = GetCritter(values[0]); actor.StatBase[ST_CURRENT_HP] -= 1; Log("REST damage"); return 0; }'
    [IO.File]::WriteAllText($main,$source,$encoding)
}
if ($CheckPauseEdges) {
    if (!$FixtureSave -or $CheckPause -or $CheckReload -or $CheckAuto -or $CheckSoloTurn -or $CheckContinue -or $CheckLiveRules) { throw 'Use a separate dialogue fixture' }
    $arguments += ' --CheckPauseEdges'
    $main = "$dest\Server\scripts\main.fos"
    $encoding = [Text.Encoding]::GetEncoding(28591)
    $source = [IO.File]::ReadAllText($main,$encoding)
    Copy-Item "$PSScriptRoot\PauseEdges.fos" "$dest\Server\scripts"
    $hooks = @{
        'void map_critter_in\(Map& map, Critter& cr\)' = 'StartPauseEdges(map, cr);'
        'void critter_idle\(Critter& cr\)' = 'MovePauseActor(cr);'
        'void world_save\(uint currentIndex, array<uint>& deleteIndexes\)' = 'RecordPauseActor();'
    }
    foreach ($key in $hooks.Keys) {
        $hook = [regex]("(?m)^" + $key + '\s*\{')
        if ($hook.Matches($source).Count -ne 1) { throw "Missing hook $key" }
        $source = $hook.Replace($source, '$&' + [Environment]::NewLine + '    ' + $hooks[$key])
    }
    $source = $source.Replace('void map_critter_in(Map& map, Critter& cr)', '#include "PauseEdges.fos"' + [Environment]::NewLine + 'void map_critter_in(Map& map, Critter& cr)')
    [IO.File]::WriteAllText($main,$source,$encoding)
}
if ($CheckPause) {
    if (!$FixtureSave -or $CheckSoloTurn -or $CheckReload -or $CheckAuto -or $CheckContinue -or $CheckLiveRules) { throw 'Use a separate pause fixture' }
    $arguments += ' --CheckPause'
    $main = "$dest\Server\scripts\main.fos"
    $encoding = [Text.Encoding]::GetEncoding(28591)
    $source = [IO.File]::ReadAllText($main,$encoding)
    $entry = [regex]'(?m)^void map_critter_in\(Map& map, Critter& cr\)\s*\{'
    if ($entry.Matches($source).Count -ne 1) { throw 'Missing pause entry hook' }
    $inject = @"
bool pauseProbeScheduled = false;
uint PauseProbe(array<uint>@ values)
{
    Log("PAUSE_PROBE fired");
    return 0;
}
$&
    if(cr.IsPlayer() && !pauseProbeScheduled)
    {
        pauseProbeScheduled = true;
        CreateTimeEvent(AFTER(REAL_SECOND(8)), "PauseProbe", cr.Id, true);
        Log("PAUSE_PROBE scheduled");
    }
"@
    if ($CheckQuestClock) {
        # Use the real quest handler and its persisted event in the disposable world.
        $quest = "$dest\Server\scripts\quest_bos_initiate.fos"
        $code = [IO.File]::ReadAllText($quest,$encoding)
        $reset = [regex]'uint e_ResetVar\([^{]+\{[^}]+?var = 12;'
        if ($reset.Matches($code).Count -ne 1) { throw 'Missing Brotherhood callback' }
        $code = $reset.Replace($code,'$& Log("QUEST fired=" + __FullSecond + " id=" + values[0] + " state=" + var.GetValue());')
        [IO.File]::WriteAllText($quest,$code,$encoding)
        $source += [Environment]::NewLine + 'import void _ChrisDead(Critter& cr, Critter@ killer) from "quest_bos_initiate";'
        $inject = $inject.Replace('pauseProbeScheduled = true;', 'pauseProbeScheduled = true; GameVar@ stage = GetLocalVar(LVAR_q_bos_initiate_start, cr.Id); stage = 12; _ChrisDead(cr, cr); Log("QUEST armed=" + __FullSecond + " id=" + cr.Id + " state=" + stage.GetValue());')
    }
    [IO.File]::WriteAllText($main,$entry.Replace($source,$inject),$encoding)
}
if ($FixtureSave) {
    if (!$TestName -or !$TestPassword) { throw 'Use disposable test credentials.' }
    $fixture = New-Item "$dest\Server\Worlds\Fixture" -ItemType Directory
    Copy-Item -LiteralPath $FixtureSave -Destination "$($fixture.FullName)\save" -Recurse
    if ($CheckContinue) {
        $arguments += ' --CheckContinue'
        $generation = Get-ChildItem "$fixture\save\world*.fo" | Sort-Object Name -Descending | Select-Object -First 1
        $now = [DateTime]::UtcNow
        foreach ($id in 'Interrupted','Corrupt','Other') {
            $save = New-Item "$dest\Server\Worlds\$id\save" -ItemType Directory
            Copy-Item $generation.FullName "$save\world0001.fo"
            Copy-Item $generation.FullName "$save\world0002.fo"
            (Get-Item "$save\world0001.fo").LastWriteTimeUtc = $now.AddDays(5)
            if ($id -eq 'Interrupted') { New-Item "$save\publishing" -ItemType File | Out-Null }
            if ($id -eq 'Corrupt') { [IO.File]::WriteAllBytes("$save\world0002.fo", [byte[]]@(1,2)) }
            (Get-Item "$save\world0002.fo").LastWriteTimeUtc = if ($id -eq 'Other') { $now.AddDays(-2) } else { $now.AddDays(2) }
        }
        $generation.LastWriteTimeUtc = $now.AddDays(-1)
    }
    if ($CheckAuto) {
        if ($CheckReload -or $CheckSoloTurn -or $CheckLiveRules) { throw 'Run autosave separately' }
        $arguments += ' --CheckAuto'
        Set-Content "$fixture\autosave.ini" -Encoding ASCII -Value '[Slots]','IntervalSeconds=0','AutoKeep=0','QuickKeep=0','Custom=preserved'
        $main = "$dest\Server\scripts\main.fos"
        $encoding = [Text.Encoding]::GetEncoding(28591)
        $source = [IO.File]::ReadAllText($main,$encoding)
        $loop = [regex]'(?m)^uint loop\(\)\s*\{'
        if ($loop.Matches($source).Count -ne 1) { throw 'Missing main loop' }
        $inject = @"
uint autoLoops = 0;
$&
    Critter@ autoPlayer = GetCritter(1);
    if(valid(autoPlayer) && !_IsOffline(autoPlayer) && valid(autoPlayer.GetMap()) && ++autoLoops == 3)
        autoPlayer.TransitToGlobal(true);
"@
        [IO.File]::WriteAllText($main,$loop.Replace($source,$inject),$encoding)
    }
    if ($CheckQuick) { $arguments += ' --CheckQuick' }
    elseif ($CheckReload) { $arguments += ' --CheckManualSave --CheckReload' }
    if ($CheckLiveRules) {
        $CheckSoloTurn = $true
        $arguments += ' --CheckLiveRules'
    }
    if ($CheckSoloTurn) {
        $arguments += ' --CheckSoloTurn'
        Set-Content "$($fixture.FullName)\sandbox.cfg" -Encoding ASCII -Value 'Schema=1','CombatMode=TurnBased','MultiplayerTurnSeconds=3'
        $main = "$dest\Server\scripts\main.fos"
        Copy-Item "$PSScriptRoot\SoloTurn.fos" "$dest\Server\scripts"
        $encoding = [Text.Encoding]::GetEncoding(28591)
        $source = [IO.File]::ReadAllText($main,$encoding)
        $loop = [regex]'(?m)^uint loop\(\)\s*\{'
        if ($loop.Matches($source).Count -ne 1) { throw 'Missing main loop' }
        $source = $loop.Replace($source, '#include "SoloTurn.fos"' + "`n" + '$&' + "`n    CheckSoloTurn();")
        [IO.File]::WriteAllText($main,$source,$encoding)
    }
    $arguments += " --CheckLocalLogin --UserName $TestName --UserPass $TestPassword"
}
$baseArguments = $arguments
if ($RestTrial) { $arguments += $trialArgs }
$p = Start-Process "$dest\FOnline.exe" -ArgumentList $arguments -WorkingDirectory $dest -WindowStyle Hidden -PassThru
if (!$p.WaitForExit(240000)) {
    $p.Kill()
    throw "Timed out waiting for the test client in $dest"
}
$log = Get-Content "$dest\Client\clientlogs\*.log" -Raw
if ($FixtureSave) {
    if ($p.ExitCode -or $log -notmatch 'Local login check passed' -or $log -notmatch 'Chosen parameters' -or $log -notmatch 'Local map loaded') {
        throw 'Fixture login test failed'
    }
    if ($RestTrial) {
        $trialLog = Get-Content "$dest\Server\FOnlineServer.log" -Raw
        if ($log -notmatch 'Rest trial passed') { throw "Failed $RestTrial" }
        if ($RestTrial -eq 'Partial') {
            if ($trialLog -notmatch 'TRIAL injured' -or $log -notmatch 'elapsed=7200 hp=(\d+) delta=0') { throw 'Missing two-hour rest' }
            $priorHp = $Matches[1]
            [IO.File]::WriteAllText($main,$source.Replace($setup,''),$encoding)
            $p = Start-Process "$dest\FOnline.exe" -ArgumentList $baseArguments -WorkingDirectory $dest -WindowStyle Hidden -PassThru
            if (!$p.WaitForExit(180000)) { $p.Kill(); throw 'Rest restart timeout' }
            $latest = Get-ChildItem "$dest\Client\clientlogs\*.log" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
            if ($p.ExitCode -or !(Select-String -Path $latest.FullName -Pattern "Rest trial passed state=4 elapsed=3600 hp=$priorHp " -Quiet)) { throw 'Rest credit lost' }
        }
        if ($RestTrial -like 'Poison*' -and $trialLog -notmatch 'TRIAL poison=11 ') { throw 'Missing poison' }
        if ($RestTrial -eq 'Companion' -and ($trialLog -notmatch 'ALLY poisoned=(\d+)' -or $trialLog -notmatch "TOX actor=$($Matches[1]) hp=6 level=9 ")) { throw 'No companion poison tick' }
        if ($RestTrial -eq 'Drug') { Assert-MentatsPhases $trialLog }
        if ($RestTrial -eq 'Enemy' -and $trialLog -notmatch 'TRIAL enemy=(true|1)') { throw 'Missing enemy' }
        if ($RestTrial -eq 'Combat' -and $trialLog -notmatch 'Solo turn probe started') { throw 'Missing turn' }
        Write-Output "$RestTrial passed."
    }
    if ($CheckEffects -or $CheckCombatPause) {
        $trace = Get-Content "$dest\Server\FOnlineServer.log" -Raw
        if ($CheckCombatPause) {
            if ($log -notmatch 'Combat pause passed actor=(\d+)') { throw 'Missing NPC pause' }
            $id = $Matches[1]
            if ($trace -notmatch "(?s)AI begin=$id .*?Private simulation paused second=(\d+) tick=(\d+)(.*?)Private simulation resumed second=(\d+) tick=(\d+).*?AI end=$id " -or
                $Matches[1] -ne $Matches[4] -or $Matches[3] -match 'AI (begin|end)' -or
                [math]::Abs([long]$Matches[2] - [long]$Matches[5]) -gt 100) { throw 'NPC turn advanced or never resumed' }
            Write-Output "NPC $id paused and resumed."
        } else {
            Assert-MentatsPhases $trace
            $hits = [regex]::Matches($trace, 'TOX actor=1 hp=\d+ level=(\d+) time=(\d+)')
            $levels = ($hits | ForEach-Object { $_.Groups[1].Value }) -join ','
            if ($levels -ne '9,7,5,3,1,0') { throw "Unexpected poison stages $levels" }
            if ($log -notmatch 'Quest travel complete' -or
                $trace -notmatch '(?s)EFFECT step=\d+ hp=(\d+) int=(\d+) poison=11 .*?TOX actor=1 .*?TRIAL stage=1 .*?EFFECT step=\d+ hp=(\d+) int=(\d+) poison=0 ' -or
                [int]$Matches[1] - [int]$Matches[3] -ne 13 -or [int]$Matches[2] - [int]$Matches[4] -ne 1) { throw 'Travel effects failed' }
            Write-Output 'Travel poison and Mentats passed.'
        }
    }
    if ($CheckControls) {
        if ($log -notmatch 'Controls passed reset=0' -or !(Test-Path "$dest\Client\Controls.cfg")) { throw 'Controls swap failed' }
        $p = Start-Process "$dest\FOnline.exe" -ArgumentList "$arguments --ResetControls" -WorkingDirectory $dest -WindowStyle Hidden -PassThru
        if (!$p.WaitForExit(180000)) { $p.Kill(); throw 'Controls reset timeout' }
        if ($p.ExitCode -or !(Select-String -Path "$dest\Client\clientlogs\*.log" -SimpleMatch 'Controls passed reset=1' -Quiet) -or
            (Get-Content "$dest\Client\Controls.cfg" -Raw).Trim() -ne 'SPP1') { throw 'Controls reset failed' }
        Write-Output 'Controls swap, reload and reset passed.'
    }
    if ($CheckWorldRest -and $log -notmatch 'World rest passed') { throw 'World rest failed' }
    if ($CheckRest -and !(Select-String -Path "$dest\Server\FOnlineServer.log" -SimpleMatch 'REST companion healed' -Quiet)) { throw 'Party healing failed' }
    if ($CheckRest -and ($log -notmatch 'Pip-Boy rest passed' -or !(Select-String -Path "$dest\Server\FOnlineServer.log" -SimpleMatch 'REST damage' -Quiet))) { throw 'Rest check failed' }
    if ($CheckPauseEdges) {
        $serverLog = Get-Content "$dest\Server\FOnlineServer.log" -Raw
        $events = [regex]::Matches($serverLog,'Private simulation (paused|resumed)')
        if ($log -notmatch 'Pause edges passed' -or $events.Count -ne 4) { throw 'Dialogue or focus transition failed' }
        $during = $serverLog.Substring($events[0].Index,$events[1].Index-$events[0].Index)
        $positions = [regex]::Matches($during,'PAUSE_POSITION (\d+,\d+)')
        if ($positions.Count -ne 2 -or $positions[0].Value -ne $positions[1].Value -or
            $during -match 'PAUSE_MOVED' -or $serverLog.Substring(0,$events[0].Index) -notmatch 'PAUSE_MOVED' -or
            $serverLog.Substring($events[3].Index) -notmatch 'PAUSE_MOVED') { throw 'NPC movement check failed' }
        Write-Output 'Dialogue, NPC movement and focus passed.'
    }
    if ($CheckPause) {
        $serverLog = Get-Content "$dest\Server\FOnlineServer.log" -Raw
        $events = [regex]::Matches($serverLog,'Private simulation (paused|resumed) second=(\d+) tick=(\d+)')
        if ($log -notmatch 'Private pause passed' -or $events.Count -ne 6) { throw 'Incorrect pause transitions' }
        for ($i=0; $i -lt $events.Count; $i+=2) {
            $a = $events[$i].Groups
            $b = $events[$i+1].Groups
            if ($a[1].Value -ne 'paused' -or $b[1].Value -ne 'resumed' -or
                $a[2].Value -ne $b[2].Value -or [long]$b[3].Value - [long]$a[3].Value -gt 100) { throw 'Server clock advanced during pause' }
        }
        if ($serverLog -notmatch '(?s)Private simulation paused.*Manual world slot saved.*Private simulation resumed' -or
            [long]$events[2].Groups[2].Value -le [long]$events[0].Groups[2].Value) { throw 'Save or resume failed' }
        if ($serverLog -notmatch 'Private pause ping acknowledged' -or
            [regex]::Matches($serverLog,'PAUSE_PROBE fired').Count -ne 1 -or
            $serverLog.IndexOf('PAUSE_PROBE scheduled') -lt 0 -or
            $serverLog.IndexOf('PAUSE_PROBE scheduled') -gt $events[0].Index -or
            $serverLog.IndexOf('PAUSE_PROBE fired') -lt $events[1].Index) { throw 'Paused ping or event failed' }
        Write-Output 'Private pause passed.'
        if ($CheckQuestClock) {
            if ($serverLog -match 'QUEST fired=' -or $serverLog -notmatch 'QUEST armed=(\d+) id=1 state=30') { throw 'Quest setup failed' }
            $due = [long]$Matches[1] + 18000
            Move-Item "$dest\Server\FOnlineServer.log" "$dest\quest-before.log"
            $loop = [regex]'(?m)^uint loop\(\)\s*\{'
            $resume = $loop.Replace($source,'uint questLoops = 0;' + [Environment]::NewLine + '$& Critter@ actor = GetCritter(1); if(valid(actor) && !_IsOffline(actor) && ++questLoops == 6) { GameVar@ stage = GetLocalVar(LVAR_q_bos_initiate_start, actor.Id); Log("QUEST resumed=" + __FullSecond + " state=" + stage.GetValue()); actor.TransitToGlobal(false); }')
            [IO.File]::WriteAllText($main,$resume,$encoding)
            $movement = "$dest\Server\scripts\globalmap_group.fos"
            $code = [IO.File]::ReadAllText($movement,$encoding)
            $code = $code.Replace('if(++cr.GlobalMapMoveCounter % (__EncounterTime / __GlobalMapMoveTime) == 0)', 'if(false)')
            $move = 'MoveGlobalGroup(cr, car, curX, curY, toX, toY, speed);'
            [IO.File]::WriteAllText($movement,$code.Replace($move,'if(cr.Id == 1) Log("QUEST step=" + __FullSecond); ' + $move),$encoding)
            $next = $arguments.Replace('--CheckPause','--CheckQuestTravel')
            $p = Start-Process "$dest\FOnline.exe" -ArgumentList $next -WorkingDirectory $dest -WindowStyle Hidden -PassThru
            if (!$p.WaitForExit(180000)) { $p.Kill(); throw 'Quest travel timeout' }
            $after = Get-Content "$dest\Server\FOnlineServer.log" -Raw
            if ($p.ExitCode -or $after -notmatch 'QUEST resumed=\d+ state=30' -or
                [regex]::Matches($after,'QUEST fired=').Count -ne 1 -or
                $after -notmatch "QUEST fired=$due id=1 state=12\b" -or
                $after -notmatch '(?s)QUEST step=.*QUEST fired=.*QUEST step=' -or
                !(Select-String -Path "$dest\Client\clientlogs\*.log" -SimpleMatch 'Quest travel complete.' -Quiet)) {
                throw "Expected one Brotherhood reset during travel at $due"
            }
            Write-Output "Brotherhood reset once at $due after pause, save, restart and travel."
        }
    }
    if ($CheckSoloTurn -and $log -notmatch 'Solo turn passed') { throw 'Solo turn failed' }
    if ($CheckLiveRules) {
        $rules = Get-Content "$($fixture.FullName)\sandbox.cfg"
        $serverLog = Get-Content "$dest\Server\FOnlineServer.log" -Raw
        if ($serverLog -match 'Premature mode change' -or $serverLog -notmatch 'Live rules ready for next combat') {
            throw 'Wrong combat mode after turn completion'
        }
        if ($log -notmatch 'Live sandbox passed' -or $rules -notcontains 'CombatMode=RealTime' -or
            $rules -notcontains 'MultiplayerTurnSeconds=35') { throw 'Live settings failed' }
        Write-Output 'Live rules passed.'
    }
    if ($CheckReload) {
        if ($log -notmatch 'Reload reconnect passed' -or
            [regex]::Matches($log,'Local world ready <Fixture>').Count -ne 2 -or
            [regex]::Matches($log,'Local map loaded').Count -lt 2 -or
            !(Test-Path "$fixture\save-recovery-slot-1\previous")) { throw 'Reload or reconnect failed' }
        if ($CheckQuick) {
            $quick = @(Get-ChildItem "$fixture\slots\Quick-*" -Directory | Sort-Object Name)
            if ($quick.Count -ne 2) { throw 'Expected two quicksaves' }
            $snapshot = Get-ChildItem "$($quick[-1].FullName)\data\world*.fo"
        } else {
            $archived = @(Get-ChildItem "$fixture\slot-archive\*\title.txt")
            if ($archived.Count -ne 2) { throw 'Expected replaced and deleted slots' }
            foreach ($label in $archived) {
                if ((Get-Content $label.FullName -Raw -Encoding UTF8) -cne 'A') { throw 'Lost custom title' }
            }
            $snapshot = Get-ChildItem "$fixture\slots\Manual-*\data\world*.fo"
        }
        if (@($snapshot).Count -ne 1 -or !(Select-String -Path "$dest\Server\FOnlineServer.log" -SimpleMatch "Load world<Worlds\Fixture\save\$($snapshot.Name)>... complete" -Quiet)) { throw 'Wrong generation' }
        if (!$CheckQuick) {
            $menuArgs = $arguments.Replace(' --CheckManualSave --CheckReload',' --CheckMenuLoad')
            $menu = Start-Process "$dest\FOnline.exe" -ArgumentList $menuArgs -WorkingDirectory $dest -WindowStyle Hidden -PassThru
            if (!$menu.WaitForExit(240000)) { $menu.Kill(); throw 'Menu load timeout' }
            $latest = Get-ChildItem "$dest\Client\clientlogs\*.log" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
            if ($menu.ExitCode -or !(Test-Path "$fixture\save-recovery-slot-2\previous") -or
                !(Select-String -Path $latest.FullName -SimpleMatch 'Local login check passed' -Quiet) -or
                !(Select-String -Path "$dest\Server\FOnlineServer.log" -SimpleMatch "Load world<Worlds\Fixture\save\$($snapshot.Name)>... complete" -Quiet)) {
                throw 'Main menu load failed'
            }
            Write-Output 'Main menu load passed.'
        }
        Write-Output 'Reload passed.'
    }
    if ($CheckAuto) {
        $ini = Get-Content "$fixture\autosave.ini"
        if ($log -notmatch 'Live autosave settings passed' -or $ini -notcontains 'Custom=preserved' -or
            $ini -notcontains 'IntervalSeconds=2' -or $ini -notcontains 'AutoKeep=2' -or
            $ini -notcontains 'QuickKeep=2') { throw 'Live policy not persisted' }
        $serverLog = Get-Content "$dest\Server\FOnlineServer.log" -Raw
        if ($serverLog -notmatch 'Auto world slot saved .*Location changed') { throw 'Missing transition save' }
        foreach ($kind in 'Manual','Quick','Auto') {
            $written = [regex]::Matches($serverLog,"$kind world slot saved <([^>]+)>")
            $expected = if ($kind -eq 'Manual') { 1 } else { 2 }
            $kept = @(Get-ChildItem "$fixture\slots\$kind-*" -Directory | Sort-Object Name)
            if ($kept.Count -ne $expected -or ($kind -ne 'Manual' -and $written.Count -lt 3)) { throw "$kind rotation failed" }
            for ($i=1; $i -le $expected; $i++) {
                if ($kept[-$i].Name -ne $written[$written.Count-$i].Groups[1].Value) { throw "Wrong $kind generation" }
            }
        }
        Write-Output 'Autosave and rotation passed.'
    }
    if ($CheckContinue) {
        function Assert-Resume([string]$Expected) {
            if (!(Select-String -Path "$dest\Server\FOnlineServer.log" -SimpleMatch "Load world<Worlds\Fixture\save\$Expected>... complete" -Quiet)) {
                throw "Wrong Continue generation, expected Fixture/$Expected"
            }
        }
        function Resume-Fixture {
            $run = Start-Process "$dest\FOnline.exe" -ArgumentList $arguments -WorkingDirectory $dest -WindowStyle Hidden -PassThru
            if (!$run.WaitForExit(240000)) { $run.Kill(); throw 'Continue timed out' }
            if ($run.ExitCode) { throw 'Continue failed' }
        }
        function Invoke-FixtureSlot([string]$Action) {
            $run = Start-Process "$dest\Server\Server.exe" -ArgumentList "--WorldId Fixture --$Action Before" -WorkingDirectory "$dest\Server" -WindowStyle Hidden -PassThru -Wait
            if ($run.ExitCode) { throw "$Action failed" }
        }
        Assert-Resume $generation.Name
        Invoke-FixtureSlot SaveSlot
        $slot = Get-ChildItem "$fixture\slots\Before\data\world*.fo"
        $slot.LastWriteTimeUtc = $now.AddDays(-7)
        Resume-Fixture
        Assert-Resume $slot.Name
        Invoke-FixtureSlot LoadSlot
        Resume-Fixture
        Assert-Resume $slot.Name
        if (!(Test-Path "$dest\Server\Worlds\Interrupted\save\publishing") -or
            (Get-Item "$dest\Server\Worlds\Corrupt\save\world0002.fo").Length -ne 2) { throw 'Damaged fixture changed' }
        Write-Output 'Continue passed after interrupted publication, clean exit and restore.'
    }
    Write-Output 'Local login passed.'
    return
}
if ($p.ExitCode -ne 0 -or $log -notmatch 'World menu check passed' -or $log -notmatch '(?s)Local world ready <([a-f0-9]+)>.*Local world ready <((?!\1>)[a-f0-9]+)>.*Local world ready <\2>.*Local world ready <\1>') {
    throw "World menu failed with exit code $($p.ExitCode) in $dest"
}
$deleted = @(Get-ChildItem "$dest\Server\Worlds" -Directory -Filter '.deleted-*')
if ($deleted.Count -ne 1 -or (Get-Content "$($deleted[0].FullName)\world.json" -Raw | ConvertFrom-Json).Name -ne 'A') {
    throw 'Expected only A in deleted worlds'
}
$names = foreach ($dir in Get-ChildItem "$dest\Server\Worlds" -Directory) {
    $dir = $dir.FullName
    if (!(Test-Path "$dir\save\world????.fo")) { throw "Missing save in $dir" }
    $expected = if ($dir -eq $deleted[0].FullName) { 65 } else { 0 }
    if ((Get-Content "$dir\sandbox.cfg") -notcontains "MultiplayerTurnSeconds=$expected") { throw "Incorrect settings in $dir" }
    if ($expected) {
        $policy = Get-Content "$dir\autosave.ini"
        if ($policy -notcontains 'AutoKeep=34' -or $policy -notcontains 'OnLocationChange=0') { throw 'Wrong saved autosave settings' }
    } elseif (Test-Path "$dir\autosave.ini") { throw 'Cancelled autosave settings leaked into B' }
    (Get-Content "$dir\world.json" -Encoding UTF8 -Raw | ConvertFrom-Json).Name
}
if (($names | Sort-Object) -join ',' -ine 'A,B') { throw "Unexpected worlds $names" }
Write-Output 'Native world menu passed.'
