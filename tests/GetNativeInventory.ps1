# Run after a Release build. Report tracked native files and observed compiler inputs.
param([string]$BuildDirectory = "$PSScriptRoot/../build/x64")
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/..").Path
$build = (Resolve-Path $BuildDirectory).Path
$cache = Get-Content -LiteralPath "$build/CMakeCache.txt"
if ($cache -notcontains 'CMAKE_BUILD_TYPE:STRING=Release' -or $cache -notcontains 'CMAKE_GENERATOR:INTERNAL=Ninja') {
    throw 'Expected a Ninja Release build'
}
$ninja = ($cache -match '^CMAKE_MAKE_PROGRAM:FILEPATH=') -replace '^.*?=',''
$tracked = @{}
$inputs = @{}
$units = @{}
$objects = @{}
$valid = @{}
$files = git -C $root ls-files
if ($LASTEXITCODE) { throw 'Cannot enumerate tracked files' }
foreach ($path in $files) {
    $tracked[$path] = $path
    if ($path -match '\.(cpp|h|c|cc|cxx|hpp|inl|hxx|rc|asm)$') { $inputs[$path] = @{} }
}
function Resolve-TrackedInput([string]$name) {
    $full = [IO.Path]::GetFullPath([IO.Path]::Combine($build,$name))
    if ($full.StartsWith("$root\",[StringComparison]::OrdinalIgnoreCase)) {
        return $tracked[$full.Substring($root.Length+1).Replace('\','/')]
    }
}
foreach ($line in [IO.File]::ReadLines("$build/build.ninja")) {
    if ($line -notmatch '^build (.*?CMakeFiles[\\/](.+?)\.dir[\\/].+?): (?:CXX|C|RC|ASM\w*)_COMPILER\S* ((?:\$\s|\S)+)') { continue }
    $obj = $Matches[1].Replace('\','/')
    $target = $Matches[2]
    $path = Resolve-TrackedInput $Matches[3].Replace('$:',':').Replace('$ ',' ')
    if (!$path) { continue }
    if (!$units[$path]) { $units[$path] = @{} }
    $units[$path][$target] = 1
    $objects[$obj] = $target
}
if (!$objects.Count) { throw 'No tracked compilation units found' }
$target = $null
& $ninja -C $build -t deps | ForEach-Object {
    if ($_ -match '^(.+): #deps .*') {
        $target = $null
        $obj = $Matches[1].Replace('\','/')
        if ($objects[$obj] -and $_.EndsWith('(VALID)')) {
            $target = $objects[$obj]
            $valid[$obj] = 1
        }
    } elseif ($target -and $_ -match '^    (.+)') {
        $path = Resolve-TrackedInput $Matches[1]
        if ($path) {
            if (!$inputs[$path]) { $inputs[$path] = @{} }
            $inputs[$path][$target] = 1
        }
    }
}
if ($LASTEXITCODE -or !$valid.Count) { throw 'No usable Ninja dependencies' }
$missing = @($objects.Keys | Where-Object { !$valid[$_] -and $_ -notmatch '\.res$' })
if ($missing.Count) { Write-Warning "Missing dependency records ($($missing.Count)): $($missing -join ', ')" }
foreach ($path in ($inputs.Keys | Sort-Object)) {
    $compiled = if ($units[$path]) { ($units[$path].Keys | Sort-Object) -join '|' } else { '' }
    [pscustomobject]@{
        Source = $path
        CompiledBy = $compiled
        IncludedBy = ($inputs[$path].Keys | Sort-Object) -join '|'
    }
}
