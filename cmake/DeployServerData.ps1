param(
    [string]$ServerDirectory,
    [string]$ManifestPath
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$serverSource = Join-Path $root 'PReloaded\Server'
$content = Join-Path $root 'Content'
$runtime = Join-Path $root 'runtime\x64'
$server = Join-Path $runtime 'Server'
$manifest = Join-Path $runtime 'server-data.sha256.csv'
if ($ServerDirectory) {
    if (!$ManifestPath) { throw 'An isolated server requires its own manifest.' }
    $server = $ServerDirectory
    $manifest = $ManifestPath
}
$folders = 'data','maps','config','dialogs','proto','scripts','text'
$previous = @{}
if (Test-Path -LiteralPath $manifest) {
    foreach ($row in (Import-Csv -LiteralPath $manifest -Encoding UTF8)) {
        $parts = $row.Path.Split('\')
        if ($parts.Count -lt 2 -or $parts[0] -notin $folders -or
            $row.Path -match '[:/]|(^|\\)(\.{1,2}|[^\\]*[. ]|)(\\|$)' -or
            $row.Hash -notmatch '^[0-9a-f]{64}$') {
            throw "Invalid server data manifest entry: $($row.Path)"
        }
        $previous.Add($row.Path, $row.Hash)
    }
}

# Plan every change before writing anything. The baseline is the last
# distributed content, never the hash of a locally edited file.
$directories = [Collections.Generic.List[string]]::new()
$copies = [Collections.Generic.List[object]]::new()
$conflicts = [Collections.Generic.List[string]]::new()
$scripts = & "$PSScriptRoot\ScriptSources.ps1"
$next = @(foreach ($folder in $folders) {
    $source = if ($folder -in 'dialogs','maps','proto','text') { $content } else { $serverSource }
    $directories.Add((Join-Path $server $folder))
    $entries = if ($folder -eq 'scripts') { $scripts.GetEnumerator() | Sort-Object Key }
               else { Get-ChildItem -LiteralPath (Join-Path $source $folder) -Recurse -Force }
    foreach ($item in $entries) {
        if ($folder -eq 'scripts') {
            $entry = $item.Value
            $path = "scripts\$($item.Key)"
            $directories.Add((Split-Path -Parent (Join-Path $server $path)))
        } else {
            $entry = $item
            $path = $entry.FullName.Substring($source.Length + 1)
        }
        if ($folder -eq 'data' -and $path -match '\\cache(\\|$)') { continue }
        $dest = Join-Path $server $path
        if ($entry.PSIsContainer) {
            $directories.Add($dest)
            continue
        }
        if ($folder -eq 'maps' -and $entry.Extension -eq '.fomapb') { continue }
        if ($folder -notin 'maps','data' -and $entry.Extension -in
            '.exe','.dll','.pdb','.fosb','.fosp','.fomapb','.bat','.sh') { continue }

        if ($entry.Extension -eq '.bak') { continue }
        $hash = (Get-FileHash -LiteralPath $entry.FullName).Hash
        [pscustomobject]@{ Path = $path; Hash = $hash }
        $local = $null
        if (Test-Path -LiteralPath $dest) {
            $local = (Get-FileHash -LiteralPath $dest).Hash
            if ($local -eq $hash) { continue }
            if ($previous[$path] -eq $hash) {
                Write-Host "Keeping local edit: $path"
                continue
            }
            if ($previous[$path] -ne $local) {
                $conflicts.Add($path)
                continue
            }
        }
        $copies.Add([pscustomobject]@{ Source=$entry.FullName; Dest=$dest; Before=$local; Hash=$hash })
    }
})

# A rename adds a new path and retires the old one. Never infer ownership
# from a directory scan. Only the previous manifest can establish it.
foreach ($row in $next) { $previous.Remove($row.Path) }
$retire = @{}
foreach ($path in $previous.Keys) {
    $dest = Join-Path $server $path
    if (Test-Path -LiteralPath $dest -PathType Leaf) {
        if ((Get-FileHash -LiteralPath $dest).Hash -ne $previous[$path]) {
            $conflicts.Add("$path (removed upstream, edited locally)")
            continue
        }
        $retire[$path] = $previous[$path]
    }
    $extensions = switch -Regex ($path) {
        '^scripts\\.*\.fos$' { '.fosb'; '.fosp' }
        '^maps\\.*\.fomap$' { '.fomapb' }
    }
    foreach ($ext in $extensions) {
        $cache = [IO.Path]::ChangeExtension($path, $ext)
        $file = Join-Path $server $cache
        if (Test-Path -LiteralPath $file -PathType Leaf) {
            $retire[$cache] = (Get-FileHash -LiteralPath $file).Hash
        }
    }
}
if ($conflicts.Count) {
    foreach ($path in $conflicts) { Write-Host "Conflict: $path" }
    throw 'Server data differs on both sides or has no baseline. Back up local edits, reconcile Content or PReloaded\Server with the staged Server folder, then retry.'
}
foreach ($dir in $directories) { [void][IO.Directory]::CreateDirectory($dir) }
foreach ($item in $copies) {
    $temp = $item.Dest + '.' + [guid]::NewGuid() + '.tmp'
    try {
        [IO.File]::Copy($item.Source, $temp)
        if ((Get-FileHash -LiteralPath $temp).Hash -ne $item.Hash) { throw "Source changed: $($item.Source)" }
        if ($null -eq $item.Before) {
            [IO.File]::Move($temp, $item.Dest)
        } else {
            if ((Get-FileHash -LiteralPath $item.Dest).Hash -ne $item.Before) { throw "Local file changed: $($item.Dest)" }
            [IO.File]::Replace($temp, $item.Dest, [NullString]::Value)
        }
    } finally {
        [IO.File]::Delete($temp)
    }
}
if ($retire.Count) {
    $archive = Join-Path (Split-Path -Parent $manifest) ".retired-$([guid]::NewGuid())"
    Write-Host "Retiring $($retire.Count) files to $archive"
    foreach ($path in $retire.Keys) {
        $file = Join-Path $server $path
        $part = $server
        foreach ($name in $path.Split('\')) {
            $part = Join-Path $part $name
            if ((Get-Item -Force -LiteralPath $part).Attributes -band [IO.FileAttributes]::ReparsePoint) {
                throw "Refusing to retire a linked path: $part"
            }
        }
        if ((Get-FileHash -LiteralPath $file).Hash -ne $retire[$path]) { throw "Local file changed: $file" }
        $target = Join-Path $archive $path
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
        [IO.File]::Move($file, $target)
    }
}
$temp = "$manifest.$([guid]::NewGuid()).tmp"
try {
    $next | Export-Csv -LiteralPath $temp -Encoding UTF8 -NoTypeInformation
    if ([IO.File]::Exists($manifest)) { [IO.File]::Replace($temp, $manifest, [NullString]::Value) }
    else { [IO.File]::Move($temp, $manifest) }
} finally {
    [IO.File]::Delete($temp)
}
Write-Host "Server data updated: $($copies.Count) files."
