param([ValidateRange(1024,65535)][int]$Port = 36632, [string]$FixtureSave, [string]$TestName, [string]$ObserverName, [string]$TestPassword, [switch]$CheckGuestProgress, [switch]$CheckRegen, [switch]$CheckControls)
$ErrorActionPreference = 'Stop'
if (!$FixtureSave -or !$TestName -or !$ObserverName -or !$TestPassword) { throw 'Use disposable fixture accounts' }
$address = [Net.Dns]::GetHostAddresses([Net.Dns]::GetHostName()) | ForEach-Object IPAddressToString |
    Where-Object { $_ -match '^(10\.|192\.168\.|172\.(1[6-9]|2[0-9]|3[01])\.)' } | Select-Object -First 1
if (!$address) { throw 'Test requires a local private IPv4 interface' }
$root = Split-Path -Parent $PSScriptRoot
$dest = "$root\build\host-$([guid]::NewGuid())"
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
$world = New-Item "$dest\Server\Worlds\Fixture" -ItemType Directory
Copy-Item -LiteralPath $FixtureSave -Destination "$world\save" -Recurse
Set-Content "$world\sandbox.cfg" -Encoding ASCII -Value 'Schema=1','CombatMode=TurnBased','MultiplayerTurnSeconds=17'
& "$root\cmake\StageGame.ps1" -Profile Client -Dest "$dest\Observer" -Port $Port
Copy-Item "$bin\ClientGL.exe" "$dest\Observer"
$cfg = "$dest\Observer\Engine.cfg"
$encoding = [Text.Encoding]::GetEncoding(28591)
$text = [IO.File]::ReadAllText($cfg,$encoding) -replace '(?m)^RemoteHost\s*=.*$',"RemoteHost = $address"
[IO.File]::WriteAllText($cfg,$text,$encoding)
if ($CheckGuestProgress) { & "$PSScriptRoot\StageWorldContinuity.ps1" -Server "$dest\Server" -CheckClock }
if ($CheckRegen) {
    $main = "$dest\Server\scripts\main.fos"
    $code = [IO.File]::ReadAllText($main,$encoding)
    $hook = [regex]'(?m)^void critter_idle\(Critter& cr\)\s*\{'
    $code = $hook.Replace($code, 'bool regenTest = false;' + [Environment]::NewLine + '$& if(!__PrivateWorld && cr.Id == 1 && !_IsOffline(cr) && !regenTest) { regenTest = true; cr.StatBase[ST_CURRENT_HP] -= 30; cr.TimeoutBase[TO_HEALING] = 0; }')
    $code = $code.Replace('cr.StatBase[ST_CURRENT_HP] += heal;', 'if(!__PrivateWorld && cr.Id == 1 && heal > 0) Log("HOST regeneration=" + heal); cr.StatBase[ST_CURRENT_HP] += heal;')
    [IO.File]::WriteAllText($main,$code,$encoding)
}
function Wait-ClientMarker($actor,$folder,$marker) {
    for ($i = 0; $i -lt 300; $i++) {
        if (Get-ChildItem "$dest\$folder\clientlogs\*.log" -ErrorAction Ignore | Select-String -Quiet -SimpleMatch $marker) { return }
        if ($actor.HasExited) { break }
        Start-Sleep -Milliseconds 500
    }
    if (!$owner.HasExited) { $owner.Kill() }
    throw "Missing $marker"
}
$controlFlag = ''
if ($CheckControls) {
    # Same inventory / character swap written by the private menu test.
    Set-Content "$dest\Client\Controls.cfg" -Encoding ASCII -Value 'SPP1','0 23 46','0 46 23'
    $controlFlag = ' --CheckHostControls'
}
function Invoke-HostedRound([switch]$Reopen) {
    $owner = Start-Process "$dest\FOnline.exe" -WorkingDirectory $dest -ArgumentList "--CheckHostWorld $address --UserName $TestName --UserPass $TestPassword$controlFlag" -WindowStyle Hidden -PassThru
    try {
        Wait-ClientMarker $owner Client 'Hosted login passed'
        if ($CheckControls) { Wait-ClientMarker $owner Client 'Hosted inventory binding passed' }
        if ($CheckRegen) {
            $regen = $false
            for ($i=0; $i -lt 100; $i++) {
                $regen = Select-String -Quiet -Path "$dest\Server\FOnlineServer.log" -SimpleMatch 'HOST regeneration='
                if ($regen) { break }
                Start-Sleep -Milliseconds 100
            }
            if (!$regen) { throw 'Hosted HP regeneration missing' }
            Write-Output 'Hosted HP regeneration passed.'
        }
        if (!(Select-String -Quiet -Path "$dest\Server\FOnlineServer.log" -SimpleMatch -Pattern 'Player turn limit 17 seconds')) { throw 'Wrong combat policy' }
        $actor = Start-Process "$dest\Observer\ClientGL.exe" -WorkingDirectory "$dest\Observer" -ArgumentList "--CheckObserver --SkipIntro --UserName $ObserverName --UserPass $TestPassword" -WindowStyle Hidden -PassThru
        Wait-ClientMarker $actor Observer 'Observer authenticated'
        if ($CheckGuestProgress) {
            $phase = if ($Reopen) { 3 } else { 1 }
            for ($i = 0; $i -lt 30; $i++) {
                if (Select-String -Path "$dest\Server\FOnlineServer.log" -SimpleMatch "CONTINUITY passed phase=$phase " -Quiet) { break }
                Start-Sleep -Milliseconds 500
            }
            if ($i -eq 30) { throw "Guest progress failed at phase $phase" }
            Copy-Item "$dest\Server\FOnlineServer.log" "$dest\guest-$phase.log"
        }
        if (!(Get-ChildItem "$dest\Observer\clientlogs\*.log" | Select-String -SimpleMatch "Connecting to server<$address`:$Port>")) { throw 'Guest did not use LAN address' }
        Write-Output 'Hosted login and LAN guest passed.'
    } catch {
        New-Item "$dest\Client\end-private.test" -ItemType File -Force | Out-Null
        throw
    } finally {
        $shutdown = [Diagnostics.Stopwatch]::StartNew()
        New-Item "$dest\Client\end-host.test" -ItemType File | Out-Null
    }
    if (!$actor.WaitForExit(30000)) { throw 'Guest still connected' }
    $shutdown.Stop()
    Wait-ClientMarker $owner Client 'Host cancelled exit and stayed connected'
    Wait-ClientMarker $actor Observer 'Host shutdown notice displayed'
    if ($shutdown.ElapsedMilliseconds -lt 5000) { throw 'Guest disconnected too early' }
    Write-Output "Guest notified before disconnect. Shutdown took $($shutdown.ElapsedMilliseconds) ms."
    try {
        Wait-ClientMarker $owner Client 'Private restart passed'
        if ($CheckGuestProgress -and !(Select-String -Quiet -Path "$dest\Server\FOnlineServer.log" -Pattern 'CLOCK start second=\d+ scale=1\b')) {
            throw 'Private restart did not use real time'
        }
        $listeners = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners() |
            Where-Object Port -eq $Port
        if (@($listeners).Count -ne 1 -or $listeners.Address.ToString() -ne '127.0.0.1') { throw 'Private bind failed' }
    } finally {
        New-Item "$dest\Client\end-private.test" -ItemType File | Out-Null
    }
    if (!$owner.WaitForExit(120000) -or $owner.ExitCode) { throw 'Private restart failed' }
    Wait-ClientMarker $owner Client 'Private restart passed'
    Wait-ClientMarker $owner Client 'Host test complete'
}
Invoke-HostedRound
if ($CheckGuestProgress) {
    $privateLog = Get-Content "$dest\Server\FOnlineServer.log" -Raw
    if ($privateLog -notmatch 'CONTINUITY passed phase=2 (bag=\d+ item=\d+ event=\d+ due=\d+)' -or
        [regex]::Matches($privateLog,'CONTINUITY fired').Count -ne 1) { throw 'Missing private progress or event' }
    $identity = $Matches[1]
    Copy-Item "$dest\Server\FOnlineServer.log" "$dest\private.log"
    foreach ($role in 'Client','Observer') {
        Move-Item "$dest\$role\clientlogs" "$dest\$role-first-logs"
    }
    foreach ($marker in 'end-host.test','end-private.test') {
        Move-Item "$dest\Client\$marker" "$dest\$marker"
    }
    Invoke-HostedRound -Reopen
    $hostScale = $null
    foreach ($phase in 1,3) {
        $session = Get-Content "$dest\guest-$phase.log" -Raw
        if ($session -notmatch 'CLOCK start second=\d+ scale=(\d+)') { throw 'Missing hosted clock' }
        if ($phase -eq 1) { $hostScale = $Matches[1] }
        if ($Matches[1] -ne $hostScale) { throw 'Private save changed the hosted world rate' }
        Write-Output "Hosted phase $phase clock scale=$hostScale"
        if (!$session.Contains("CONTINUITY passed phase=$phase $identity") -or $session.Contains('CONTINUITY fired')) {
            throw "Guest progress changed for phase $phase"
        }
    }
    Write-Output "Guest progress passed. $identity"
}
Write-Output 'Host World passed.'
