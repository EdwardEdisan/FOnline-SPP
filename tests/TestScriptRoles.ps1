# Compare literal registrations with the dependency index. No game files are written.
param([switch]$ListModules)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$scripts = & "$root/cmake/ScriptSources.ps1"
$index = Import-Csv "$root/docs/script-dependencies.csv"
$modules = @{}
$bindings = @()
$config = @()
$line = 0
foreach ($raw in Get-Content -LiteralPath $scripts['scripts.cfg'].FullName) {
    $line++
    $entry = ($raw -split '#',2)[0].Trim()
    if (!$entry) { continue }
    if ($entry -match '^\[(Server|Client|Mapper) (scripts|binds)\]$') {
        $role = $Matches[1]
        $section = $Matches[2]
        continue
    }
    if (!$role -or $entry -notmatch '^([^=]+?)\s*=\s*(.*)$') { throw "Unexpected scripts.cfg:$line $entry" }
    $name = $Matches[1]
    $value = $Matches[2]
    if ($section -eq 'scripts') {
        if ($value -cne 'load') { continue }
        if (!$scripts.ContainsKey("$name.fos".Replace('/','\'))) { throw "Missing $name.fos at scripts.cfg:$line" }
        if (!$modules.ContainsKey($name)) { $modules[$name] = @{} }
        if ($modules[$name].ContainsKey($role)) {
            Write-Warning "Duplicate $role $name at scripts.cfg:$($modules[$name][$role]),$line"
        } else { $modules[$name][$role] = $line }
        $target = $name
    } else {
        $target = "$name=$value"
        if ($value -notmatch '\s+extension$') {
            $bindings += [pscustomobject]@{Role=$role; Module=($value -split '\s+')[0]; Line=$line}
        }
    }
    $config += "$line|$role-$section|$target"
}
$expected = $index | Where-Object source -eq 'scripts/scripts.cfg' | ForEach-Object { "$($_.line)|$($_.kind)|$($_.target)" }
$diff = Compare-Object $expected $config -CaseSensitive
if ($diff) { throw "Update docs/script-dependencies.csv: $($diff | Select-Object -First 3 | Out-String)" }
foreach ($bind in $bindings) {
    if (!$modules[$bind.Module] -or !$modules[$bind.Module][$bind.Role]) {
        throw "Unregistered $($bind.Role) binding at scripts.cfg:$($bind.Line)"
    }
}
# Scan source independently so a missing CSV entry cannot hide a reciprocal import.
$imports = @{}
foreach ($key in $scripts.Keys) {
    if (!$key.EndsWith('.fos')) { continue }
    $source = $key.Substring(0,$key.Length-4).Replace('\','/')
    foreach ($match in [regex]::Matches([IO.File]::ReadAllText($scripts[$key].FullName), '(?m)^[ \t]*import\b[^\r\n]*?\bfrom\s*"([^"]+)"')) {
        $target = $match.Groups[1].Value
        if ($imports["$target>$source"] -and $source -ne $target) {
            throw "Reciprocal AngelScript imports: $source <-> $target"
        }
        $imports["$source>$target"] = $true
    }
}
$content = @{}
foreach ($group in ($index | Where-Object kind -in 'include','import' | Group-Object source)) {
    $key = $group.Name.Substring('scripts/'.Length).Replace('/','\')
    $lines = [IO.File]::ReadAllLines($scripts[$key].FullName)
    foreach ($ref in $group.Group) {
        $literal = '"' + $ref.target + '"'
        if ($lines[[int]$ref.line-1] -cnotmatch [regex]::Escape($literal)) { throw "Stale index: $ref" }
    }
}
foreach ($group in ($index | Where-Object kind -in '_script','ScriptModule' | Group-Object source)) {
    $lines = [IO.File]::ReadAllLines("$root/Content/$($group.Name)")
    foreach ($ref in $group.Group) {
        $prefix = if ($ref.kind -eq '_script') { '_script\s+' } else { 'ScriptModule\s+' }
        if ($lines[[int]$ref.line-1] -cnotmatch ($prefix + [regex]::Escape($ref.target) + '(?=@|\s|$)')) { throw "Stale index: $ref" }
        if (!$modules[$ref.target] -or !$modules[$ref.target].Server) { Write-Warning "Review $ref" }
        $content[$ref.target] = $true
    }
}
# Organized source directories must not become part of the module name.
foreach ($entry in Import-Csv "$root/docs/script-inventory.csv") {
    $leaf = [IO.Path]::GetFileName($entry.source)
    $expected = [IO.Path]::GetFullPath("$root/Scripts/$($entry.source)")
    if (!$scripts[$leaf] -or $scripts[$leaf].FullName -cne $expected) {
        throw "Expected $leaf to resolve to $expected"
    }
}
$report = foreach ($name in ($modules.Keys | Sort-Object)) {
    $roles = @('Server','Client','Mapper' | Where-Object { $modules[$name][$_] })
    $owner = if ($roles.Count -gt 1) { 'Shared' } else { $roles[0] }
    $key = "$name.fos".Replace('/','\')
    $expectedPath = Join-Path $root "Scripts\$owner\"
    if (!$scripts[$key].FullName.StartsWith($expectedPath, [StringComparison]::OrdinalIgnoreCase)) { throw "Expected $name in Scripts/$owner" }
    [pscustomobject]@{Module=$name; Roles=$roles -join '+'; IndexedContent=$content.ContainsKey($name)}
}
if ($ListModules) { $report } else {
    $report | Group-Object Roles | Select-Object Name,Count
    Write-Host "$($report.Count) modules, $($bindings.Count) script bindings, $($content.Count) indexed content targets"
}
