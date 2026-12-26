param(
    [Parameter(Mandatory)][string]$ServerDirectory,
    [ValidateRange(1024,65535)][int]$Port = 2261
)
$ErrorActionPreference = 'Stop'
$source = (Resolve-Path -LiteralPath $ServerDirectory).Path
$dir = Join-Path $PSScriptRoot "../build/world-test-$([guid]::NewGuid().ToString('N'))"
if (!(Test-Path -LiteralPath "$source/Server.exe") -or
    !(Get-ChildItem -LiteralPath "$source/save" -Filter 'world????.fo' -File)) {
    throw 'Use a stopped, staged test server with an existing world.'
}
New-Item -ItemType Directory -Path $dir | Out-Null
Write-Output "Isolated test directory $dir"
foreach ($item in Get-ChildItem -LiteralPath $source) {
    if ($item.Name -notmatch '^(save-recovery-|save-backups$|server.lock$|FOnlineServer.log$)') {
        Copy-Item -LiteralPath $item.FullName -Destination $dir -Recurse
    }
}
Copy-Item -LiteralPath "$PSScriptRoot/../Tools/WorldRecovery/Restore-World.ps1" -Destination $dir -Force
$cfg = Join-Path $dir 'Server.cfg'
$encoding = [Text.Encoding]::GetEncoding(28591)
$text = [IO.File]::ReadAllText($cfg, $encoding)
$text = $text -replace '(?m)^Port=\d+', "Port=$Port" -replace '(?m)^WorldSaveTime=\d+', 'WorldSaveTime=1'
[IO.File]::WriteAllText($cfg, $text, $encoding)

function Start-TestServer([int]$Seconds = 1) {
    Start-Process -FilePath "$dir/Server.exe" -WorkingDirectory $dir -WindowStyle Hidden -PassThru -ArgumentList "--Start --FileLog --SmokeTest $Seconds"
}
function Wait-TestServer($Process, [int]$Expected) {
    if (!$Process.WaitForExit(300000) -or $Process.ExitCode -ne $Expected) {
        throw "Unexpected server result for PID $($Process.Id), expected $Expected. See $dir/FOnlineServer.log"
    }
}

$server = Start-TestServer 126
Start-Sleep -Seconds 2
Wait-TestServer (Start-TestServer) 2
Wait-TestServer $server 0
$log = Get-Content -LiteralPath "$dir/FOnlineServer.log" -Raw
if ([regex]::Matches($log, 'World committed <').Count -lt 3 -or
    $log -notmatch '(?s)Final world save requested.*World committed.*Verified world backup.*World saver thread stopped') {
    throw 'Expected two periodic saves and a completed shutdown save.'
}
Copy-Item -LiteralPath "$dir/FOnlineServer.log" -Destination "$dir/interval.log"
$backup = "$dir/save-backups/current"
$world = @(Get-ChildItem -LiteralPath $backup -Filter 'world????.fo' -File)
if ($world.Count -ne 1 -or !(Test-Path -LiteralPath "$dir/save-backups/previous/clients")) {
    throw 'Backup generations missing.'
}
$live = Join-Path "$dir/save" $world[0].Name
if ((Get-FileHash -LiteralPath $live).Hash -ne (Get-FileHash -LiteralPath $world[0].FullName).Hash) {
    throw 'World backup mismatch.'
}
[IO.File]::WriteAllText($live, 'broken')
Wait-TestServer (Start-TestServer) 1
if ([IO.File]::ReadAllText($live) -ne 'broken' -or
    !(Select-String -LiteralPath "$dir/FOnlineServer.log" -SimpleMatch 'World load failed' -Quiet)) {
    throw 'Failed startup did not preserve the damaged world.'
}
& "$dir/Restore-World.ps1"
foreach ($file in Get-ChildItem -LiteralPath $backup -File -Recurse) {
    $relative = $file.FullName.Substring((Resolve-Path $backup).Path.Length + 1)
    if ((Get-FileHash -LiteralPath $file.FullName).Hash -ne (Get-FileHash -LiteralPath "$dir/save/$relative").Hash) {
        throw "Restore mismatch for $relative"
    }
}
Wait-TestServer (Start-TestServer) 0
if (!(Select-String -LiteralPath "$dir/FOnlineServer.log" -SimpleMatch "$($world[0].Name)>... complete" -Quiet)) {
    throw 'Restored world not loaded.'
}
Write-Output 'World recovery checks passed.'
