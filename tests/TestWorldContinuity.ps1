param([ValidateRange(1024,65535)][int]$Port = 36645, [string]$FixtureSave, [string]$FirstName, [string]$SecondName, [string]$TestPassword, [switch]$CheckSlots, [switch]$CheckManualSave, [switch]$CheckClock)
if ($CheckManualSave) { $CheckSlots = $true }
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$server = Join-Path $root "build\continuity-$([guid]::NewGuid())\Server"
if ([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners().Port -contains $Port) {
    throw "Test port $Port unavailable"
}
Write-Host "World continuity: $server"
& "$root\cmake\StageGame.ps1" -Profile Server -Dest $server -Port $Port -LibDir "$root\build\x64\Source\Extensions"
Copy-Item "$root\build\x64\Source\Engine\Server.exe" $server
if (!$FixtureSave -or !$FirstName -or !$SecondName -or !$TestPassword) { throw 'Provide disposable ID 1 and 2 accounts' }
$base = Split-Path $server -Parent
& "$root\cmake\StageGame.ps1" -Profile Client -Dest "$base\Client" -Port $Port
Copy-Item "$root\build\x64\Source\Engine\ClientGL.exe" "$base\FOnline.exe"
$world = New-Item "$server\Worlds\Fixture" -ItemType Directory
Copy-Item -LiteralPath $FixtureSave -Destination "$world\save" -Recurse
& "$PSScriptRoot\StageWorldContinuity.ps1" -Server $server -CheckClock:$CheckClock
$phase = 0
$previous = ''
$clocks = @{}
function Invoke-Slot([string]$Operation, [switch]$Reject) {
    $process = Start-Process "$server\Server.exe" -WorkingDirectory $server -ArgumentList "--WorldId Fixture $Operation" -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$base\slots.out" -RedirectStandardError "$base\slots.err"
    if ($process.ExitCode -ne $(if ($Reject) { 2 } else { 0 })) {
        throw "$Operation returned $($process.ExitCode) $(Get-Content "$base\slots.err")"
    }
}
function Get-GenerationHash([string]$Directory) {
    (Get-ChildItem $Directory -Recurse -File | Sort-Object FullName | Get-FileHash | ForEach-Object { $_.Hash }) -join ','
}
$round = 0
$names = $FirstName,$SecondName,$FirstName,$SecondName
if ($CheckSlots) { $names += $SecondName,$FirstName,$SecondName }
foreach ($name in $names) {
    if ($CheckClock -and $phase -eq 1) { Start-Sleep -Seconds 8 }
    $argsMenu = "--CheckWorldMenu --CheckLocalLogin --UserName $name --UserPass $TestPassword"
    if ($CheckManualSave -and !$phase) { $argsMenu += " --CheckManualSave" }
    $p = Start-Process "$base\FOnline.exe" -ArgumentList $argsMenu -WorkingDirectory $base -WindowStyle Hidden -PassThru
    if (!$p.WaitForExit(240000)) { $p.Kill(); throw "Timeout in phase $phase" }
    $client = Get-ChildItem "$base\Client\clientlogs\*.log" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    $log = Get-Content "$server\FOnlineServer.log" -Raw
    Move-Item "$server\FOnlineServer.log" "$base\phase-$round-$phase.log"
    Select-String -Path "$base\phase-$round-$phase.log" -SimpleMatch "CONTINUITY" | ForEach-Object { Write-Host ($_.Line -replace " : main .*","") }
    if ($p.ExitCode -or !(Select-String -Path $client.FullName -SimpleMatch 'Local login check passed' -Quiet)) { throw "Login failed in phase $phase" }
    if ($previous -and !$log.Contains("Load world<Worlds\Fixture\save\$previous>... complete")) { throw 'Unexpected generation' }
    if ($CheckClock) {
        if ($log -notmatch 'CLOCK start second=(\d+) scale=(\d+)') { throw 'Missing startup clock' }
        $startSecond = [long]$Matches[1]
        $scale = [long]$Matches[2]
        if ($scale -lt 1) { throw 'Invalid game clock multiplier' }
        if ($previous -and $clocks[$previous] -ne "$startSecond/$scale") {
            throw "Clock mismatch for $previous. Saved $($clocks[$previous]), loaded $startSecond/$scale"
        }
        $samples = [regex]::Matches($log,'CLOCK save index=(\d+) second=(\d+) scale=(\d+)')
        if (!$samples.Count) { throw 'No saved clock' }
        foreach ($sample in $samples) {
            $file = 'world{0:D4}.fo' -f [int]$sample.Groups[1].Value
            $second = [long]$sample.Groups[2].Value
            if ($second -lt $startSecond -or [long]$sample.Groups[3].Value -ne $scale) { throw "Clock regressed at $file" }
            $clocks[$file] = "$second/$scale"
        }
        Write-Output "Clock round=$round phase=$phase start=$startSecond end=$second scale=$scale"
    }
    $commits = [regex]::Matches($log,'World committed <Worlds\\Fixture\\save\\(world\d{4}\.fo)>')
    if (!$commits.Count) { throw 'Missing world commit' }
    $previous = $commits[$commits.Count - 1].Groups[1].Value
    if ($log -notmatch "CONTINUITY passed phase=$phase (bag=\d+ item=(\d+) event=\d+ due=\d+) quest=(\d+)") { throw "Continuity failed in phase $phase" }
    if (!$phase) { $identity = $Matches[1]; $item = $Matches[2] }
    if ($Matches[1] -ne $identity) { throw 'Changed object or timer identity' }
    $fires = [regex]::Matches($log,"CONTINUITY fired item=$item\b").Count
    if ($fires -ne [int]($phase -eq 2)) { throw "Unexpected callback count $fires in phase $phase" }
    Write-Output "Phase $phase $previous $identity callbacks=$fires"
    if ($CheckSlots -and !$phase) {
        $before = 'Before'
        $firstWorld = $previous
        if ($CheckManualSave) {
            if ($log -notmatch 'Manual world slot saved <(Manual-[0-9-]+)>' -or
                !(Select-String -Path $client.FullName -SimpleMatch 'Manual save passed' -Quiet)) { throw 'Missing live slot' }
            $before = $Matches[1]
            $snapshot = @(Get-ChildItem "$world\slots\$before\data\world*.fo")
            if ($snapshot.Count -ne 1) { throw 'Expected one manual generation' }
            $firstWorld = $snapshot[0].Name
            if ($previous -eq $firstWorld -or !$log.Contains("World committed <Worlds\Fixture\save\$firstWorld>")) { throw 'Wrong manual snapshot' }
        } else {
            Invoke-Slot '--SaveSlot Before'
        }
        Invoke-Slot "--VerifySlot $before"
        Invoke-Slot "--SaveSlot $before" -Reject
        Invoke-Slot '--SaveSlot ../bad' -Reject
        $firstHash = Get-GenerationHash "$world\slots\$before\data"
    }
    if ($CheckSlots -and $phase -eq 3 -and !$round) {
        Invoke-Slot '--SaveSlot After'
        Invoke-Slot '--ListSlots'
        if (((Get-Content "$base\slots.out" | Where-Object { $_ -notmatch '^Auto-\d{8}-\d{6}-\d{3}$' } | Sort-Object) -join ',') -ne "After,$before") { throw 'Unexpected slot list' }
        $active = Get-GenerationHash "$world\save"
        $checksum = "$world\slots\$before\sha256"
        $original = [IO.File]::ReadAllBytes($checksum)
        [IO.File]::WriteAllBytes($checksum, [byte[]]@(0))
        Invoke-Slot "--LoadSlot $before" -Reject
        [IO.File]::WriteAllBytes($checksum, $original)
        $lock = [IO.File]::Open("$server\server.lock",'OpenOrCreate','ReadWrite','None')
        try { Invoke-Slot "--LoadSlot $before" -Reject } finally { $lock.Dispose() }
        $pending = New-Item "$world\.slot-restore" -ItemType Directory
        Move-Item "$world\save" "$pending\previous"
        Move-Item "$world\save-backups" "$pending\previous-backups"
        Invoke-Slot "--VerifySlot $before"
        if ((Get-GenerationHash "$world\save") -ne $active) { throw 'Interrupted restore changed live data' }
        Invoke-Slot "--LoadSlot $before"
        if ((Get-GenerationHash "$world\save-recovery-slot-2\previous") -ne $active) { throw 'Missing pre-restore data' }
        Invoke-Slot '--SaveSlot Replay'
        if ((Get-GenerationHash "$world\slots\Replay\data") -ne $firstHash) { throw 'Wrong restored generation' }
        New-Item "$world\hosted" -ItemType File | Out-Null
        Invoke-Slot '--LoadSlot After' -Reject
        $round++
        $previous = $firstWorld
        $phase = 1
        continue
    }
    $phase++
}
Write-Output 'World continuity passed.'
