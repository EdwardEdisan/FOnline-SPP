# Run from a checkout with Release x64 and ToolsTest.exe already built.
param([ValidateRange(1024,65535)][int]$Port = 2251)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$work = Join-Path $root "build\content-$([guid]::NewGuid())"
$server = "$work\stage\Server"
$mapper = "$work\stage\Mapper"
$bin = "$root\build\x64\foclassic\Source"
$libs = "$root\build\x64\Source\Extensions"
function Invoke-Smoke($directory, $name, $options) {
    $p = Start-Process -FilePath "$directory\$name.exe" -WorkingDirectory $directory -ArgumentList $options -WindowStyle Hidden -PassThru
    if (!$p.WaitForExit(180000)) { $p.Kill(); throw "$name timed out" }
    if ($p.ExitCode) { throw "$name failed with $($p.ExitCode)" }
}
Write-Host "Content test: $work"
[void][IO.Directory]::CreateDirectory("$work\cmake")
Copy-Item "$root\cmake\StageGame.ps1","$root\cmake\DeployServerData.ps1" "$work\cmake"
Copy-Item "$root\cmake\ScriptSources.ps1" "$work\cmake"
[void][IO.Directory]::CreateDirectory("$work\Tools\WorldRecovery")
Copy-Item "$root\Tools\WorldRecovery\Restore-World.ps1" "$work\Tools\WorldRecovery"
foreach ($dir in 'Config','Content','Scripts') {
    robocopy "$root\$dir" "$work\$dir" /E /XD cache save save-backups extensions clientlogs /XF *.exe *.dll *.fomapb *.fosb *.fosp *.bak /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
    if ($LASTEXITCODE -ge 8) { throw "Cannot copy $dir" }
}
Push-Location $root
try {
    & "$root\build\tools-x64\ToolsTest.exe" --export-content "$work\edits"
    if ($LASTEXITCODE) { throw 'Editor export failed' }
} finally { Pop-Location }
$files = 'dialogs\intro_vaultexit.fodlg','maps\ares_enter.fomap','proto\critters\2238'
foreach ($path in $files) {
    if ((Get-FileHash "$work\edits\$path").Hash -eq (Get-FileHash "$root\Content\$path").Hash) {
        throw "No change exported for $path"
    }
    Copy-Item "$work\edits\$path" "$work\Content\$path" -Force
}
& "$work\cmake\StageGame.ps1" -Profile Runtime -Dest "$work\stage" -Port $Port -LibDir $libs
foreach ($path in $files) {
    if ((Get-FileHash "$work\edits\$path").Hash -ne (Get-FileHash "$server\$path").Hash) {
        throw "Staged copy differs for $path"
    }
}
Copy-Item "$bin\Server.exe" $server
Copy-Item "$bin\MapperGL.exe" $mapper
if (!(Select-String "$server\Server.cfg" -Pattern "^Port=$Port$") -or
    ([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners().Port -contains $Port)) {
    throw "Test port $Port unavailable"
}
Invoke-Smoke $server Server @('--Start','--FileLog','--SmokeTest')
foreach ($match in 'Smoke test completed','Load dialog<\d+:intro_vaultexit>','Load map proto<\d+:ares_enter>') {
    if (!(Select-String -LiteralPath "$server\FOnlineServer.log" -Pattern $match)) { throw "Missing server result: $match" }
}
Invoke-Smoke $mapper MapperGL @('--GraphicsSmoke','30','--FileLog','--Map','ares_enter')
if (!(Select-String -LiteralPath "$mapper\Mapper.log" -SimpleMatch -Pattern 'Loaded map<ares_enter>')) { throw 'Map not opened' }
Write-Host 'Edited content staged, server started and Mapper loaded ares_enter.'
