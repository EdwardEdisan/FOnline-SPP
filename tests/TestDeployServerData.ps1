$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$work = Join-Path $root "build\deploy-test-$([guid]::NewGuid())"
$src = Join-Path $work 'PReloaded\Server'
$dst = Join-Path $work 'runtime\x64\Server'
$scriptPath = Join-Path $work 'cmake\DeployServerData.ps1'
foreach ($folder in 'data','maps','config','dialogs','proto','scripts','text') {
    $base = if ($folder -in 'data','config','scripts') { $src } else { "$work\Content" }
    [void][IO.Directory]::CreateDirectory("$base\$folder")
}
[void][IO.Directory]::CreateDirectory("$work\cmake")
Copy-Item "$root\cmake\DeployServerData.ps1" $scriptPath
Copy-Item "$root\cmake\ScriptSources.ps1" "$work\cmake"
[void][IO.Directory]::CreateDirectory("$work\Scripts\Mapper")
[void][IO.Directory]::CreateDirectory("$work\Scripts\Client")
[void][IO.Directory]::CreateDirectory("$work\Scripts\Server\Combat")
[void][IO.Directory]::CreateDirectory("$work\Scripts\Shared")
[IO.File]::WriteAllText("$work\Scripts\scripts.cfg", 'roles')
$table = 'scripts\critical_table.fos'
$map = 'maps\sample.fomap'
function Assert-Content($path, $expected) {
    if ([IO.File]::ReadAllText($path) -cne $expected) { throw "Unexpected content: $path" }
}
function Assert-Conflict {
    try { & $scriptPath }
    catch {
        if ($_.Exception.Message -like 'Server data differs*') { return }
        throw
    }
    throw 'Expected deployment to stop'
}

[IO.File]::WriteAllText("$work\Scripts\Server\Combat\critical_table.fos", '6')
[IO.File]::WriteAllText("$work\Content\$map", 'before')
[IO.File]::WriteAllText("$work\Scripts\Server\ignored.fosb", 'cache')
[void][IO.Directory]::CreateDirectory("$dst\scripts")
[IO.File]::WriteAllText("$dst\$table", '7')
Assert-Conflict
Assert-Content "$dst\$table" '7'
if (Test-Path "$dst\$map") { throw 'Partial deployment without baseline' }
[IO.File]::WriteAllText("$dst\$table", '6')
& $scriptPath
Assert-Content "$dst\$map" 'before'
if (Test-Path "$dst\scripts\ignored.fosb") { throw 'Compiled cache copied' }

[IO.File]::WriteAllText("$dst\$table", '7')
[IO.File]::WriteAllText("$work\Content\$map", 'after')
& $scriptPath
Assert-Content "$dst\$table" '7'
Assert-Content "$dst\$map" 'after'
$manifest = "$work\runtime\x64\server-data.sha256.csv"
$before = (Get-FileHash $manifest).Hash
[IO.File]::WriteAllText("$work\Scripts\Server\Combat\critical_table.fos", '8')
[IO.File]::WriteAllText("$work\Content\$map", 'pending')
Assert-Conflict
Assert-Content "$dst\$map" 'after'
Assert-Content "$dst\$table" '7'
if ((Get-FileHash $manifest).Hash -ne $before) { throw 'Conflict changed baseline' }
[IO.File]::WriteAllText("$work\Scripts\Server\Combat\critical_table.fos", '7')
& $scriptPath
Assert-Content "$dst\$map" 'pending'
[IO.File]::WriteAllText("$work\Scripts\Server\Combat\critical_table.fos", '9')
& $scriptPath
Assert-Content "$dst\$table" '9'
[IO.File]::WriteAllText("$dst\scripts\author.fos", 'personal')
[IO.File]::WriteAllText("$dst\scripts\critical_table.fosb", 'compiled')
[IO.File]::WriteAllText("$dst\scripts\critical_table.fosp", 'processed')
[IO.File]::WriteAllText("$dst\maps\sample.fomapb", 'compiled')
[IO.File]::Move("$work\Scripts\Server\Combat\critical_table.fos", "$work\Scripts\Server\renamed.fos")
[IO.File]::Delete("$work\Content\$map")
[IO.File]::WriteAllText("$dst\$map", 'edited')
Assert-Conflict
Assert-Content "$dst\$map" 'edited'
Assert-Content "$dst\$table" '9'
if (Test-Path "$dst\scripts\renamed.fos") { throw 'Rename applied despite conflict' }
[IO.File]::WriteAllText("$dst\$map", 'pending')
& $scriptPath
Assert-Content "$dst\scripts\renamed.fos" '9'
Assert-Content "$dst\scripts\author.fos" 'personal'
$archive = (Get-ChildItem "$work\runtime\x64" -Directory -Filter '.retired-*').FullName
foreach ($old in $table,$map,'scripts\critical_table.fosb','scripts\critical_table.fosp','maps\sample.fomapb') {
    if ((Test-Path "$dst\$old") -or !(Test-Path "$archive\$old")) { throw "Failed to retire $old" }
}
& $scriptPath
Assert-Content "$dst\scripts\author.fos" 'personal'
Add-Content -LiteralPath $manifest -Value ('"scripts\..\save\world.fo","' + ('A' * 64) + '"') -Encoding UTF8
try { & $scriptPath; throw 'Accepted unsafe manifest' }
catch { if ($_.Exception.Message -notlike 'Invalid server data manifest entry*') { throw } }
Write-Host "Server data deployment tests passed in $work"
