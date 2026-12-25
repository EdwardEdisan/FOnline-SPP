# Resolve package-relative names before writing to the compiler or game tree.
param([string]$CompilerDirectory)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$files = @{"scripts.cfg" = Get-Item -LiteralPath "$root\Scripts\scripts.cfg"}
foreach ($folder in 'PReloaded\Server\scripts','Scripts\Server','Scripts\Client','Scripts\Mapper','Scripts\Shared') {
    $source = Join-Path $root $folder
    foreach ($file in Get-ChildItem -LiteralPath $source -Recurse -Force -File) {
        if ($folder -like 'Scripts\*') {
            if ($file.Extension -notin '.fos','.h','.header') { continue }
        } elseif ($file.Extension -in '.fos','.exe','.dll','.pdb','.fosb','.fosp','.fomapb','.bat','.sh','.bak') { continue }
        $name = $file.FullName.Substring($source.Length + 1)
        # Gameplay folders organize source files only. Existing client submodules keep their paths.
        if (($folder -eq 'Scripts\Server' -and $name -match '^(AI|Combat|Locations|Maps|NPC|Quests)\\') -or
            ($folder -eq 'Scripts\Shared' -and $name -match '^Combat\\')) {
            $name = $file.Name
        }
        if ($files.ContainsKey($name)) { throw "Duplicate script path '$name': $($files[$name]) and $file" }
        $files.Add($name,$file)
    }
}
if (!$CompilerDirectory) { return $files }
foreach ($name in $files.Keys) {
    if ($files[$name].Extension -notin '.fos','.cfg','.header','.h') { continue }
    $dest = Join-Path $CompilerDirectory $name
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dest))
    [IO.File]::Copy($files[$name].FullName,$dest,$true)
}
