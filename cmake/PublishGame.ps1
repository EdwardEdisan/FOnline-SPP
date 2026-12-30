param([string]$Destination = 'Game')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dest = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
if (Test-Path -LiteralPath $dest) { throw "Choose a new directory. Existing installation: $dest" }
$bin = "$root\build\x64\Source\Engine"
$extensions = "$root\build\x64\Source\Extensions"
$work = "$root\build\distribution-$([guid]::NewGuid())"
$game = "$work\Game"
foreach ($file in "$root\Content\fallout.dat","$root\Content\assets\base.zip") {
    if ((Get-Item $file).Length -lt 1024) { throw "Run git lfs pull for $file" }
}
& "$PSScriptRoot\StageGame.ps1" -Profile Runtime -Dest $game -LibDir $extensions -Port 2241
Move-Item "$game\server-data.sha256.csv" $work
Copy-Item "$bin\SessionManager.exe" "$game"
Copy-Item "$bin\FOnline.exe" "$game"
Copy-Item "$bin\ClientGL.exe" "$game\Client"
Copy-Item "$bin\Server.exe" "$game\Server"
Copy-Item "$bin\MapperGL.exe" "$game\Mapper"
Copy-Item "$bin\ASCompiler.exe" "$game\Server\scripts"
& cmake "-DFRESH_TOOLS=$game" -DDEPLOY=ON -P "$PSScriptRoot\ToolFolders.cmake"
if ($LASTEXITCODE) { throw 'Tool deployment failed' }

$assets = @{
    MacGyver = 'MacGyver.cfg'
    CodeGenerator = 'combat_perks.txt'
    CritableEditor = '*.ini','*.html'
    ObjectEditor = 'ObjectEditor.cfg','Custom.cfg','Flags.cfg','Template.lang','scripts'
    WorldEditor = 'WorldEditor.cfg','trains.fowm','scripts','graphics','data'
}
$encoding = [Text.Encoding]::GetEncoding(28591)
foreach ($name in $assets.Keys) {
    $dirs = @(Get-ChildItem "$game\Tools\*\$name" -Directory)
    if ($dirs.Count -ne 1) { throw "Missing or ambiguous tool folder: $name" }
    $target = $dirs[0].FullName
    foreach ($asset in $assets[$name]) {
        Copy-Item "$root\Tools\Resources\$name\$asset" $target -Recurse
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
[void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dest))
[IO.Directory]::Move($game, $dest)
Write-Host "Ready: $dest"
