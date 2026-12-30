[CmdletBinding(SupportsShouldProcess)]
param(
    [ValidateSet('current', 'previous')][string]$Generation = 'current',
    [string]$WorldId
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
if ($PSBoundParameters.ContainsKey('WorldId')) {
    if ($WorldId -cnotmatch '\A[A-Za-z0-9][A-Za-z0-9_-]{0,47}\z' -or
        $WorldId -match '\A(CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9])\z') {
        throw 'Invalid WorldId'
    }
    $root = Join-Path $PSScriptRoot "Worlds/$WorldId"
}
$source = Join-Path $root "save-backups/$Generation"
$live = Join-Path $root 'save'
$id = [guid]::NewGuid().ToString('N')
$old = Join-Path $root "save-recovery-$id"
$stage = Join-Path $root "save-recovery-$id.new"
if (!$PSCmdlet.ShouldProcess($live, "Restore $Generation and preserve existing files in $old")) { return }

# The server takes the same exclusive lock before opening logs or loading saves.
$lock = [IO.File]::Open((Join-Path $PSScriptRoot 'server.lock'), 'OpenOrCreate', 'ReadWrite', 'None')
try {
    $world = @(Get-ChildItem -LiteralPath $source -File | Where-Object { $_.Name -match '^world[0-9]{4}\.fo$' })
    if ($world.Count -ne 1 -or $world[0].Length -lt 16 -or
        !(Test-Path -LiteralPath "$source/clients" -PathType Container)) {
        throw "Incomplete backup in $source"
    }
    Copy-Item -LiteralPath $source -Destination $stage -Recurse
    foreach ($file in Get-ChildItem -LiteralPath $source -Recurse -File) {
        $relative = $file.FullName.Substring($source.Length + 1)
        if ((Get-FileHash -LiteralPath $file.FullName).Hash -ne
            (Get-FileHash -LiteralPath (Join-Path $stage $relative)).Hash) {
            throw "Copy verification failed for $relative"
        }
    }
    # Keep server metadata outside the world and character snapshot.
    if (Test-Path -LiteralPath $live) {
        foreach ($entry in Get-ChildItem -LiteralPath $live -Force) {
            if ($entry.Name -notmatch '^(clients|publishing|world[0-9]{4}\.fo(\.pending)?)$') {
                Copy-Item -LiteralPath $entry.FullName -Destination $stage -Recurse -Force
            }
        }
        [IO.Directory]::Move($live, $old)
        Write-Output "Previous save preserved in $old"
    }
    try { [IO.Directory]::Move($stage, $live) }
    catch {
        if (Test-Path -LiteralPath $old) { [IO.Directory]::Move($old, $live) }
        throw
    }
    Write-Output "Restored $($world[0].Name) and clients from $Generation"
}
finally { $lock.Dispose() }
