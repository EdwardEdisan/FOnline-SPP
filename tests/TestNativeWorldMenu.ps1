param([ValidateRange(1024,65535)][int]$Port = 36575, [string]$FixtureSave, [string]$TestName, [string]$TestPassword, [switch]$CheckSoloTurn, [switch]$CheckLiveRules, [switch]$CheckReload, [switch]$CheckQuick, [switch]$CheckAuto, [switch]$CheckContinue, [switch]$CheckPause, [switch]$CheckPauseEdges, [switch]$CheckRest, [switch]$CheckWorldRest)
if ($CheckContinue -and (!$FixtureSave -or $CheckReload -or $CheckQuick -or $CheckAuto -or $CheckLiveRules -or $CheckSoloTurn)) {
    throw 'Run Continue separately with a disposable login fixture'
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
