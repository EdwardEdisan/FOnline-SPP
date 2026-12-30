param([ValidateRange(1024,65535)][int]$Port = 36632, [string]$FixtureSave, [string]$TestName, [string]$ObserverName, [string]$TestPassword)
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
Copy-Item "$bin\FOnline.exe" $dest
$world = New-Item "$dest\Server\Worlds\Fixture" -ItemType Directory
Copy-Item -LiteralPath $FixtureSave -Destination "$world\save" -Recurse
Set-Content "$world\sandbox.cfg" -Encoding ASCII -Value 'Schema=1','CombatMode=TurnBased','MultiplayerTurnSeconds=17'
& "$root\cmake\StageGame.ps1" -Profile Client -Dest "$dest\Observer" -Port $Port
Copy-Item "$bin\ClientGL.exe" "$dest\Observer"
$cfg = "$dest\Observer\Engine.cfg"
$encoding = [Text.Encoding]::GetEncoding(28591)
$text = [IO.File]::ReadAllText($cfg,$encoding) -replace '(?m)^RemoteHost\s*=.*$',"RemoteHost = $address"
[IO.File]::WriteAllText($cfg,$text,$encoding)
function Wait-ClientMarker($actor,$folder,$marker) {
    for ($i = 0; $i -lt 300; $i++) {
        if (Get-ChildItem "$dest\$folder\clientlogs\*.log" -ErrorAction Ignore | Select-String -Quiet -SimpleMatch $marker) { return }
        if ($actor.HasExited) { break }
        Start-Sleep -Milliseconds 500
    }
    if (!$owner.HasExited) { $owner.Kill() }
    throw "Missing $marker"
}
$owner = Start-Process "$dest\FOnline.exe" -WorkingDirectory $dest -ArgumentList "--CheckHostWorld $address --UserName $TestName --UserPass $TestPassword" -WindowStyle Hidden -PassThru
try {
    Wait-ClientMarker $owner Client 'Hosted login passed'
    if (!(Select-String -Quiet -Path "$dest\Server\FOnlineServer.log" -SimpleMatch -Pattern 'Player turn limit 17 seconds')) { throw 'Wrong combat policy' }
    $actor = Start-Process "$dest\Observer\ClientGL.exe" -WorkingDirectory "$dest\Observer" -ArgumentList "--CheckObserver --SkipIntro --UserName $ObserverName --UserPass $TestPassword" -WindowStyle Hidden -PassThru
    Wait-ClientMarker $actor Observer 'Observer authenticated'
    if (!(Get-ChildItem "$dest\Observer\clientlogs\*.log" | Select-String -SimpleMatch "Connecting to server<$address`:$Port>")) { throw 'Guest did not use LAN address' }
    Write-Output 'Hosted login and LAN guest passed.'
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
    $listeners = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners() |
        Where-Object Port -eq $Port
    if (@($listeners).Count -ne 1 -or $listeners.Address.ToString() -ne '127.0.0.1') { throw 'Private bind failed' }
} finally {
    New-Item "$dest\Client\end-private.test" -ItemType File | Out-Null
}
if (!$owner.WaitForExit(120000) -or $owner.ExitCode) { throw 'Private restart failed' }
Wait-ClientMarker $owner Client 'Private restart passed'
Wait-ClientMarker $owner Client 'Host test complete'
Write-Output 'Host World passed.'
