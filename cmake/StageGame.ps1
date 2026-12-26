param(
    [Parameter(Mandatory)][ValidateSet('Runtime','Server','Client','Mapper')][string]$Profile,
    [Parameter(Mandatory)][string]$Dest,
    [string]$LibDir,
    [Parameter(Mandatory)][ValidateRange(1024,65535)][int]$Port
)
$ErrorActionPreference = 'Stop'
$src = Join-Path (Split-Path -Parent $PSScriptRoot) 'PReloaded'
$dest = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Dest)
$bundle = $Profile -in 'Runtime','Mapper'
$components = if ($bundle) { 'Server','Client','Mapper' } else { $Profile }
$paths = @{}
foreach ($name in $components) {
    $paths[$name] = if ($bundle) { Join-Path $dest $name } else { $dest }
}

if ($paths.Server) {
    $libraries = foreach ($name in 'Utils','client_utils','parameters','client_parameters',
        'check_look','online_stats','MapperUtils','IntellisenseCreator') {
        (Get-Item -LiteralPath (Join-Path $LibDir "$($name)64.dll")).FullName
    }
    $manifest = Join-Path $dest 'server-data.sha256.csv'
    & "$PSScriptRoot\DeployServerData.ps1" -ServerDirectory $paths.Server -ManifestPath $manifest
    foreach ($file in $libraries) {
        Copy-Item -LiteralPath $file -Destination "$($paths.Server)\scripts" -Force
    }
    if ($Profile -ne 'Mapper') {
        [void][IO.Directory]::CreateDirectory("$($paths.Server)\profiler")
        Copy-Item -LiteralPath "$src\Server\Restore-World.ps1" -Destination $paths.Server -Force
    }
}

# Existing settings belong to the installation. Preserve bytes in new configs.
$encoding = [Text.Encoding]::GetEncoding(28591)
foreach ($name in $components) {
    $target = $paths[$name]
    [void][IO.Directory]::CreateDirectory($target)
    foreach ($file in (Get-ChildItem -LiteralPath "$src\$name" -File)) {
        if ($file.Extension -notin '.cfg','.txt') { continue }
        $path = Join-Path $target $file.Name
        if (Test-Path -LiteralPath $path) {
            # Only migrate the unmodified client archive list shipped in aecb80a (LF or CRLF).
            if ($name -ne 'Client' -or $file.Name -ne 'DataFiles.cfg') { continue }
            $previousLists = @(
                '7956374BC4047D1D54FE5D2D4B1245494421B0F31FBD3742307BED4C092444B3'
                '243233F60BF6AF589F913F46E2A9B366956A6DDA08A5CEE91F34DF4B6E99AA9E'
            )
            if ((Get-FileHash -LiteralPath $path).Hash -in $previousLists) {
                [IO.File]::Copy($file.FullName, $path, $true)
            }
            continue
        }
        if ($Profile -ne 'Mapper' -and $file.Name -in 'Server.cfg','FOnline.cfg') {
            $settings = [IO.File]::ReadAllText($file.FullName, $encoding)
            if ($name -eq 'Server') {
                $settings = $settings.Replace('Port=2238', "Port=$Port")
            } else {
                $settings = $settings.Replace('RemotePort = 2238', "RemotePort = $Port")
                if ($Profile -eq 'Client') {
                    $settings = $settings.Replace('WindowName=FOClassic','WindowName=FOClassic x64')
                }
            }
            [IO.File]::WriteAllText($path, $settings, $encoding)
        } else {
            [IO.File]::Copy($file.FullName, $path)
        }
    }
    if ($name -eq 'Server') { continue }
    $assets = if ($name -eq 'Client') { Join-Path (Split-Path -Parent $src) 'Content\assets' } else { "$src\$name\data" }
    robocopy $assets "$target\data" /E /XD cache /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
    if ($LASTEXITCODE -ge 8) { throw "Cannot stage $name data" }
    if ($name -eq 'Client') {
        robocopy "$src\Client" $target fallout.dat /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
        if ($LASTEXITCODE -ge 8 -or !(Test-Path -LiteralPath "$target\fallout.dat")) { throw 'Missing fallout.dat' }
        if ($Profile -ne 'Mapper') { [void][IO.Directory]::CreateDirectory("$target\clientlogs") }
    }
}
