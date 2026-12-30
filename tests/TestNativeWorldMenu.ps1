param([ValidateRange(1024,65535)][int]$Port = 36575, [string]$FixtureSave, [string]$TestName, [string]$TestPassword, [switch]$CheckSoloTurn, [switch]$CheckLiveRules)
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
Copy-Item "$bin\FOnline.exe" $dest
$arguments = '--CheckWorldMenu'
if ($FixtureSave) {
    if (!$TestName -or !$TestPassword) { throw 'Use disposable test credentials.' }
    $fixture = New-Item "$dest\Server\Worlds\Fixture" -ItemType Directory
    Copy-Item -LiteralPath $FixtureSave -Destination "$($fixture.FullName)\save" -Recurse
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
    (Get-Content "$dir\world.json" -Encoding UTF8 -Raw | ConvertFrom-Json).Name
}
if (($names | Sort-Object) -join ',' -ine 'A,B') { throw "Unexpected worlds $names" }
Write-Output 'Native world menu passed.'
