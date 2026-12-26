param([string]$Destination = 'Game')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dest = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
if (Test-Path -LiteralPath $dest) { throw "Choose a new directory. Existing installation: $dest" }
$bin = "$root\build\x64\foclassic\Source"
$extensions = "$root\build\x64\Source\Extensions"
$work = "$root\build\distribution-$([guid]::NewGuid())"
$game = "$work\Game"
$tools = "$work\Tools"
foreach ($file in "$root\PReloaded\Client\fallout.dat","$root\Content\assets\base.zip") {
    if ((Get-Item $file).Length -lt 1024) { throw "Run git lfs pull for $file" }
}
& "$PSScriptRoot\StageGame.ps1" -Profile Runtime -Dest $game -LibDir $extensions -Port 2241
Move-Item "$game\server-data.sha256.csv" $work
Copy-Item "$bin\ClientGL.exe","$root\build\tools-x64\bin\FOConfig.exe" "$game\Client"
Copy-Item "$bin\Server.exe" "$game\Server"
Copy-Item "$bin\MapperGL.exe" "$game\Mapper"
Copy-Item "$bin\ASCompiler.exe" "$game\Server\scripts"
& cmake "-DFRESH_TOOLS=$tools" -DDEPLOY=ON -P "$PSScriptRoot\ToolFolders.cmake"
if ($LASTEXITCODE) { throw 'Tool deployment failed' }

# Keep original executable names. Several programs select their mode by EXE name.
$folders = [ordered]@{
    'Editors\DialogEditor' = 'DialogEditor'
    'Editors\ObjectEditor' = 'ObjectEditor'
    'Editors\WorldEditor' = 'WorldEditor'
    'Editors\TiledMapper' = 'TiledMapper'
    'Editors\CritableEditor' = 'CritableEditor'
    'Editors\CritterProtoEditor' = 'FonlineReloaded_Critter_Editor'
    'Editors\CritterTypesEditor' = 'CritterTypesCFG_Editor'
    'Editors\NPCBatchEditor' = 'fo2077_Map_Text_Massive_Critter_Editor'
    'Converters\MapConverter' = 'FOMAP_5v4v_Converter'
    'Converters\ColorConverter' = 'Fonline_Color_Converter'
    'Converters\MapperColorTool' = 'MapperColorTool'
    'Administration\FOMonitor' = 'FOMonitor'
    'Utilities\CharacterPlanner' = 'Character-Planner'
    'Utilities\CleaningTool' = 'CleaningTool'
    'Utilities\CodeGenerator' = 'CodeGenerator'
    'Utilities\MacGyver' = 'MacGyver'
    'Utilities\FEV' = 'FEV'
}
$assets = @{
    MacGyver = 'MacGyver.cfg'
    CodeGenerator = 'combat_perks.txt'
    CritableEditor = '*.ini','*.html'
    ObjectEditor = 'ObjectEditor.cfg','Custom.cfg','Flags.cfg','Template.lang','scripts'
    WorldEditor = 'WorldEditor.cfg','trains.fowm','scripts','graphics','data'
}
$encoding = [Text.Encoding]::GetEncoding(28591)
foreach ($entry in $folders.GetEnumerator()) {
    $name = $entry.Value
    $target = "$game\Tools\$($entry.Key)"
    [void][IO.Directory]::CreateDirectory($target)
    Copy-Item "$tools\$name\*" $target
    foreach ($asset in $assets[$name]) {
        Copy-Item "$root\PReloaded\Tools\$name\$asset" $target -Recurse
    }
    foreach ($cfg in Get-ChildItem "$target\*.cfg","$target\*.ini" -File) {
        $text = $encoding.GetString([IO.File]::ReadAllBytes($cfg.FullName))
        $text = $text.Replace('..\..\Server','..\..\..\Server').Replace('../../Server','../../../Server')
        $text = $text.Replace('..\\..\\Server','..\\..\\..\\Server').Replace('Scripts=.\Server','Scripts=..\..\..\Server')
        if ($cfg.Name -eq 'WorldEditor.cfg') {
            $text = $text -replace '(?m)^(Maps |ExtensionsDir ).*\r?\n',''
        }
        [IO.File]::WriteAllBytes($cfg.FullName,$encoding.GetBytes($text))
    }
}
[void][IO.Directory]::CreateDirectory("$game\Tools\Administration\FOCmd")
Copy-Item "$bin\Cmd\FOCmd.exe" "$game\Tools\Administration\FOCmd"
Copy-Item "$PSScriptRoot\Game-README.md" "$game\README.md"
Move-Item -LiteralPath $game -Destination $dest
Write-Host "Ready: $dest"
