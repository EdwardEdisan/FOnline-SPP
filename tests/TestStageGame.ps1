$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$work = Join-Path $root "build\stage test $([guid]::NewGuid())"
$src = "$work\legacy"
$stage = "$work\cmake\StageGame.ps1"
function Put($path, $content) {
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path))
    [IO.File]::WriteAllText($path, $content)
}
function Check($path, $expected) {
    if ([IO.File]::ReadAllText($path) -cne $expected) { throw "Unexpected content in $path" }
}
[void][IO.Directory]::CreateDirectory("$work\cmake")
Copy-Item "$root\cmake\StageGame.ps1","$root\cmake\DeployServerData.ps1" "$work\cmake"
Copy-Item "$root\cmake\ScriptSources.ps1" "$work\cmake"
Put "$work\Scripts\Mapper\mapper_main.fos" 'mapper'
Put "$work\Scripts\Client\client_main.fos" 'client'
Put "$work\Scripts\Client\client\client_buffs.fos" 'nested'
Put "$work\Scripts\scripts.cfg" 'roles'
Put "$work\Scripts\Shared\config.fos" 'shared'
Put "$work\Scripts\Server\main.fos" 'server'
foreach ($lib in 'Utils','client_utils','parameters','client_parameters','check_look','online_stats','MapperUtils','IntellisenseCreator') {
    Put "$work\libs\$($lib)64.dll" $lib
}
foreach ($dir in 'data','maps','config','dialogs','proto','scripts','text') {
    $base = if ($dir -eq 'scripts') { "$src\Server" } else { "$work\Content" }
    Put "$base\$dir\sample" $dir
}
Put "$src\Server\scripts\_solution\intellisense.h" "IDE"
Put "$src\Server\scripts\uncrustify.header" "formatter"
Put "$work\Tools\WorldRecovery\Restore-World.ps1" 'restore'
Put "$work\Config\Server\Server.cfg" 'Port=2238'
Put "$work\Config\Client\Client.cfg" '[General]'
Put "$work\Config\Client\Resources.cfg" 'fallout.dat'
Put "$work\Config\Client\DataFiles.cfg" 'include Resources.cfg'
Put "$work\Config\Client\Engine.cfg" 'RemotePort = 2238'
Put "$work\Config\Mapper\Mapper.cfg" 'default'
Put "$src\Client\obsolete.cfg" 'ignored'
Put "$work\Content\fallout.dat" 'game'
foreach ($name in 'Client','Mapper','Server') {
    $assets = if ($name -eq 'Client') { "$work\Content\assets" } elseif ($name -eq 'Mapper') { "$work\Content\mapper" } else { "$work\Content\data" }
    Put "$assets\cache\ignored" 'cache'
    Put "$assets\asset" $name
}
foreach ($profile in 'Runtime','Server','Client','Mapper') {
    $dest = "$work\$profile"
    $port = if ($profile -eq 'Runtime') { 2241 } else { 2239 }
    $argsForStage = @{ Profile=$profile; Dest=$dest; Port=$port; LibDir="$work\libs" }
    & $stage @argsForStage
    $expected = if ($profile -eq 'Mapper') { 2238 } else { $port }
    if ($profile -ne 'Client') {
        $server = if ($profile -eq 'Server') { $dest } else { "$dest\Server" }
        Check "$server\Server.cfg" "Port=$expected"
        if ($profile -ne 'Mapper') { Check "$server\Restore-World.ps1" 'restore' }
        elseif (Test-Path "$server\Restore-World.ps1") { throw 'Restore script in Mapper profile' }
        foreach ($dir in 'config','dialogs','maps','proto','text') { Check "$server\$dir\sample" $dir }
        Check "$server\scripts\scripts.cfg" 'roles'
        foreach ($extra in "_solution","uncrustify.header","sample") {
            if (Test-Path "$server\scripts\$extra") { throw "Unexpected development file in $profile scripts: $extra" }
        }
        Check "$server\scripts\config.fos" 'shared'
        Check "$server\scripts\main.fos" 'server'
        Check "$server\scripts\Utils64.dll" 'Utils'
        Check "$server\scripts\mapper_main.fos" 'mapper'
        Check "$server\scripts\client_main.fos" 'client'
        Check "$server\scripts\client\client_buffs.fos" 'nested'
        Put "$server\scripts\client\client_buffs.fos" 'local client'
        Put "$server\scripts\mapper_main.fos" 'local mapper'
        Check "$server\data\asset" 'Server'
        if (Test-Path "$server\data\cache\ignored") { throw 'Server cache copied' }
        Put "$server\maps\sample" 'edited'
        Put "$server\save\world0001.fo" 'world'
        foreach ($snapshot in 'save','save-backups\current','save-backups\previous') {
            Put "$server\$snapshot\clients\test.client" "character $snapshot"
            Put "$server\$snapshot\world0002.fo" "world $snapshot"
        }
        Put "$server\Server.cfg" 'custom'
    }
    if ($profile -ne 'Server') {
        $client = if ($profile -eq 'Client') { $dest } else { "$dest\Client" }
        Check "$client\Client.cfg" '[General]'
        Check "$client\Resources.cfg" 'fallout.dat'
        Check "$client\DataFiles.cfg" 'include Resources.cfg'
        Check "$client\Engine.cfg" "RemotePort = $expected"
        if (Test-Path "$client\obsolete.cfg") { throw "Legacy template copied" }
        Check "$client\data\asset" 'Client'
        Check "$client\fallout.dat" 'game'
        if (Test-Path "$client\data\cache\ignored") { throw 'Client cache copied' }
        Put "$client\DataFiles.cfg" 'custom'
        Put "$client\Engine.cfg" 'custom'
    }
    if ($profile -in 'Runtime','Mapper') {
        Check "$dest\Mapper\data\asset" 'Mapper'
        Check "$dest\Mapper\Mapper.cfg" 'default'
        Put "$dest\Mapper\Mapper.cfg" 'custom'
    }
    & $stage @argsForStage
    if ($profile -in 'Runtime','Mapper') { Check "$dest\Mapper\Mapper.cfg" 'custom' }
    if ($profile -ne 'Server') { Check "$client\Engine.cfg" 'custom'; Check "$client\DataFiles.cfg" 'custom' }
    if ($profile -ne 'Client') {
        Check "$server\Server.cfg" 'custom'
        Check "$server\scripts\mapper_main.fos" 'local mapper'
        Check "$server\scripts\client\client_buffs.fos" 'local client'
        Check "$server\maps\sample" 'edited'
        Check "$server\save\world0001.fo" 'world'
        foreach ($snapshot in 'save','save-backups\current','save-backups\previous') {
            Check "$server\$snapshot\clients\test.client" "character $snapshot"
            Check "$server\$snapshot\world0002.fo" "world $snapshot"
        }
    }
}
Put "$work\Scripts\Shared\MAPPER_MAIN.fos" 'conflict'
try {
    & $stage @argsForStage
    throw 'Expected duplicate script path to fail'
} catch {
    if ($_.Exception.Message -notlike 'Duplicate script path *') { throw }
}
Check "$server\scripts\mapper_main.fos" 'local mapper'
Write-Host "Staging tests passed in $work"
