param([ValidateRange(1024,65535)][int]$Port = 36619, [string]$FixtureSave, [string]$TestName, [string]$ObserverName, [string]$TestPassword)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dest = "$root\build\join-$([guid]::NewGuid())"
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
$remote = "$dest\Server"
$localPort = $Port
$argsMenu = '--CheckJoin'
if ($FixtureSave) {
    if (!$TestName -or !$ObserverName -or !$TestPassword) { throw 'Provide two disposable characters and their test password' }
    $remote = "$dest\Dedicated"
    $localPort = $Port + 1
    if ($localPort -gt 65535 -or [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners().Port -contains $localPort) {
        throw "Need a free adjacent port for the private world"
    }
    Copy-Item "$dest\Server" $remote -Recurse
    & "$root\cmake\StageGame.ps1" -Profile Client -Dest "$dest\Observer" -Port $Port
    Copy-Item "$bin\ClientGL.exe" "$dest\Observer"
    $cfg = "$dest\Server\Server.cfg"
    $encoding = [Text.Encoding]::GetEncoding(28591)
    [IO.File]::WriteAllText($cfg,[IO.File]::ReadAllText($cfg,$encoding).Replace("Port=$Port","Port=$localPort"),$encoding)
    $fixture = New-Item "$dest\Server\Worlds\Fixture" -ItemType Directory
    Copy-Item -LiteralPath $FixtureSave -Destination "$fixture\save" -Recurse
    Copy-Item -LiteralPath $FixtureSave -Destination "$remote\save" -Recurse
    $argsMenu += " --CheckJoinPort $Port --CheckLocalLogin --UserName $ObserverName --UserPass $TestPassword"
}
$server = Start-Process "$remote\Server.exe" -WorkingDirectory $remote -ArgumentList '--Start --FileLog --SmokeTest 55' -WindowStyle Hidden -PassThru
$log = "$remote\FOnlineServer.log"
for ($i = 0; $i -lt 90; $i++) {
    if ($server.HasExited) { throw 'Server failed' }
    if ((Test-Path $log) -and (Select-String -Quiet -Path $log -SimpleMatch 'Starting game loop')) { break }
    Start-Sleep -Seconds 1
}
if ($i -eq 90) { throw 'Server timeout' }
if ($FixtureSave) {
    $observer = Start-Process "$dest\Observer\ClientGL.exe" -WorkingDirectory "$dest\Observer" -ArgumentList "--CheckObserver --SkipIntro --UserName $ObserverName --UserPass $TestPassword" -WindowStyle Hidden -PassThru
    for ($i = 0; $i -lt 60; $i++) {
        if (Select-String -Quiet -Path "$dest\Observer\clientlogs\*.log" -SimpleMatch 'Observer authenticated' -ErrorAction SilentlyContinue) { break }
        Start-Sleep -Milliseconds 500
    }
    if ($i -eq 60) { throw 'Observer login timeout' }
    $oldName = $env:SPP_JOIN_TEST_NAME
    $oldPassword = $env:SPP_JOIN_TEST_PASSWORD
    $env:SPP_JOIN_TEST_NAME = $TestName
    $env:SPP_JOIN_TEST_PASSWORD = $TestPassword
}
try {
    $p = Start-Process "$dest\FOnline.exe" -WorkingDirectory $dest -ArgumentList $argsMenu -WindowStyle Hidden -PassThru
} finally {
    if ($FixtureSave) { $env:SPP_JOIN_TEST_NAME = $oldName; $env:SPP_JOIN_TEST_PASSWORD = $oldPassword }
}
if ($FixtureSave) {
    for ($i = 0; $i -lt 60; $i++) {
        if (Select-String -Quiet -Path "$dest\Client\clientlogs\*.log" -SimpleMatch 'Join menu returned' -ErrorAction SilentlyContinue) { break }
        Start-Sleep -Milliseconds 500
    }
    if ($i -eq 60 -or $observer.HasExited -or $server.HasExited) { throw 'Observer lost during guest exit' }
    Write-Output 'Observer stayed connected after guest exit.'
}
if (!$p.WaitForExit(180000)) { throw 'Join timeout' }
$logs = (Get-Content "$dest\Client\clientlogs\*.log" -Raw) -join "`n"
if ($p.ExitCode -or $logs -notmatch 'Guest cache ready' -or $logs -notmatch 'Join menu returned' -or
    !(Test-Path "$dest\Client\data\cache\join-127.0.0.1.$Port.cache") -or
    !(Test-Path "$dest\Client\data\cache\127.0.0.1.$localPort.cache")) { throw 'Join check failed' }
if ($FixtureSave -and ($logs -notmatch 'Guest connection failed before cache transfer' -or $logs -notmatch 'Guest authenticated' -or $logs -notmatch 'Local login check passed' -or
    $logs -notmatch "Connecting to server<127.0.0.1:$localPort>")) { throw 'Guest to private transition failed' }
if (!$FixtureSave -and $server.HasExited) { throw 'Guest exit stopped the server' }
if (!$server.WaitForExit(60000) -or $server.ExitCode) { throw 'Server shutdown failed' }
if ($FixtureSave -and !$observer.WaitForExit(15000)) { throw 'Observer did not exit after server shutdown' }
Write-Output 'Join passed.'
