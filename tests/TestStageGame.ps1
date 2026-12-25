$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$work = Join-Path $root "build\stage test $([guid]::NewGuid())"
$src = "$work\PReloaded"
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
foreach ($lib in 'Utils','client_utils','parameters','client_parameters','check_look','online_stats','MapperUtils','IntellisenseCreator') {
    Put "$work\libs\$($lib)64.dll" $lib
}
foreach ($dir in 'data','maps','config','dialogs','proto','scripts','text') {
    Put "$src\Server\$dir\sample" $dir
}
Put "$src\Server\Restore-World.ps1" 'restore'
Put "$src\Server\Server.cfg" 'Port=2238'
Put "$src\Client\FOnline.cfg" 'RemotePort = 2238'
Put "$src\Client\fallout.dat" 'game'
foreach ($name in 'Client','Mapper','Server') {
    Put "$src\$name\data\cache\ignored" 'cache'
    Put "$src\$name\data\asset" $name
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
        Check "$server\scripts\Utils64.dll" 'Utils'
        if (Test-Path "$server\data\cache\ignored") { throw 'Server cache copied' }
        Put "$server\maps\sample" 'edited'
        Put "$server\save\world0001.fo" 'world'
        Put "$server\Server.cfg" 'custom'
    }
    if ($profile -ne 'Server') {
        $client = if ($profile -eq 'Client') { $dest } else { "$dest\Client" }
        Check "$client\FOnline.cfg" "RemotePort = $expected"
        Check "$client\data\asset" 'Client'
        Check "$client\fallout.dat" 'game'
        if (Test-Path "$client\data\cache\ignored") { throw 'Client cache copied' }
        Put "$client\FOnline.cfg" 'custom'
    }
    if ($profile -in 'Runtime','Mapper') { Check "$dest\Mapper\data\asset" 'Mapper' }
    & $stage @argsForStage
    if ($profile -ne 'Server') { Check "$client\FOnline.cfg" 'custom' }
    if ($profile -ne 'Client') {
        Check "$server\Server.cfg" 'custom'
        Check "$server\maps\sample" 'edited'
        Check "$server\save\world0001.fo" 'world'
    }
}
Write-Host "Staging tests passed in $work"
