param([ValidateRange(1024,65535)][int]$Port = 36249)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$server = Join-Path $root "build\car-transfer-$([guid]::NewGuid())\Server"
if ([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners().Port -contains $Port) {
    throw "Test port $Port unavailable"
}
Write-Host "Car transfer test: $server"
& "$root\cmake\StageGame.ps1" -Profile Server -Dest $server -Port $Port -LibDir "$root\build\x64\PReloaded\Server\extensions"
Copy-Item "$root\build\x64\foclassic\Source\Server.exe" $server
Copy-Item "$PSScriptRoot\CarTransfer.fos" "$server\scripts"
# Inject only into the disposable copy. Preserve the original script encoding.
$main = "$server\scripts\main.fos"
$encoding = [Text.Encoding]::GetEncoding(28591)
$text = [IO.File]::ReadAllText($main,$encoding)
$loop = [regex]'(?m)^uint loop\(\)\s*\{'
if ($loop.Matches($text).Count -ne 1) { throw 'Expected one main loop' }
$text = $loop.Replace($text, '#include "CarTransfer.fos"' + "`n" + '$&' + "`n    CheckCarTransfer();")
[IO.File]::WriteAllText($main,$text,$encoding)
$process = Start-Process "$server\Server.exe" -WorkingDirectory $server -ArgumentList '--Start --FileLog --SmokeTest 4' -WindowStyle Hidden -PassThru
if (!$process.WaitForExit(180000)) { $process.Kill(); throw 'Server timed out' }
$log = "$server\FOnlineServer.log"
if ($process.ExitCode -or !(Select-String -LiteralPath $log -SimpleMatch 'Car transfer passed:' -Quiet)) {
    throw "Car transfer failed. See $log"
}
Select-String -LiteralPath $log -SimpleMatch 'Car transfer passed:' | ForEach-Object Line
