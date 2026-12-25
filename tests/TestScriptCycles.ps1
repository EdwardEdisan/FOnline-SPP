# Read ASCompiler --ScriptsCfg --ListImports logs produced by Check-x64.bat.
param([string]$LogDirectory = "$PSScriptRoot/../build/x64/script-check")
$ErrorActionPreference = 'Stop'
$failed = $false
foreach ($role in 'Server','Client','Mapper') {
    $graph = @{}
    $expected = 0
    $actual = 0
    $log = Get-Content -LiteralPath "$LogDirectory/$role.log"
    foreach ($line in $log) {
        $line = $line.Replace('\','/')
        if ($line -match '^Imports\t(.+)\.fos\t(\d+)$') {
            $graph[$Matches[1]] = @{}
            $expected += [int]$Matches[2]
        } elseif ($line -match '^Import\t(.+?)\.fos\t([^\t]+)\t(.+)$') {
            $actual++
            $graph[$Matches[1]][$Matches[2]] = $true
        }
    }
    if ($actual -ne $expected -or !$graph.Count -or $graph.Count -ne @($log -ceq 'Success').Count) { throw "Incomplete $role compilation" }
    # Mutual reachability identifies strongly connected components.
    $reach = @{}
    $edges = 0
    foreach ($source in $graph.Keys) {
        $edges += $graph[$source].Count
        $seen = @{}
        $pending = New-Object System.Collections.Stack
        $pending.Push($source)
        while ($pending.Count) {
            $node = $pending.Pop()
            foreach ($target in $graph[$node].Keys) {
                if (!$graph.ContainsKey($target)) { throw "Unknown $role module $target imported by $node" }
                if (!$seen[$target]) {
                    $seen[$target] = $true
                    $pending.Push($target)
                }
            }
        }
        $reach[$source] = $seen
    }
    $done = @{}
    Write-Host "$role $($graph.Count) modules, $edges edges"
    foreach ($source in ($graph.Keys | Sort-Object)) {
        if ($done[$source] -or !$reach[$source][$source]) { continue }
        $group = @($reach[$source].Keys | Where-Object { $reach[$_][$source] } | Sort-Object)
        foreach ($node in $group) { $done[$node] = $true }
        $failed = $true
        Write-Warning "$role cyclic component ($($group.Count) modules) - $($group -join ', ')"
    }
}
if ($failed) { throw 'Cyclic AngelScript imports detected' }
