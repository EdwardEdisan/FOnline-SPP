param(
    [Parameter(Mandatory)][ValidateSet('Runtime','Server','Client','Mapper')][string]$Profile,
    [Parameter(Mandatory)][string]$Dest,
    [string]$LibDir,
    [Parameter(Mandatory)][ValidateRange(1024,65535)][int]$Port
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$templates = Join-Path $root 'Config'
$content = Join-Path $root 'Content'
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
        Copy-Item -LiteralPath "$root\Tools\WorldRecovery\Restore-World.ps1" -Destination $paths.Server -Force
    }
}

# Existing settings belong to the installation. Preserve bytes in new configs.
$encoding = [Text.Encoding]::GetEncoding(28591)
foreach ($name in $components) {
    $target = $paths[$name]
    [void][IO.Directory]::CreateDirectory($target)
    foreach ($file in (Get-ChildItem -LiteralPath "$templates\$name" -File)) {
        if ($file.Extension -notin '.cfg','.txt') { continue }
        $path = Join-Path $target $file.Name
        if (Test-Path -LiteralPath $path) {
            # Refresh only unchanged templates that reference retired filenames (LF or CRLF).
            if ($name -eq 'Client' -and $file.Name -eq 'DataFiles.cfg') {
                $previousHashes = @(
                    '7956374BC4047D1D54FE5D2D4B1245494421B0F31FBD3742307BED4C092444B3'
                    '243233F60BF6AF589F913F46E2A9B366956A6DDA08A5CEE91F34DF4B6E99AA9E'
                    'EF57073443F845FB7D71D12AABCE21821D1931E3DF4E1503255AC8C573E52E62'
                    '6A58DDF2BF1E7E98B497BF86240C74DFEAD11CEE90C29425D391F216327436E0'
                )
            } elseif ($name -eq 'Mapper' -and $file.Name -eq 'Mapper.cfg') {
                $previousHashes = @(
                    '45A8E267EF9728078C5D8F904199F5EE68E4C3A200AF23288A3D2A9693457933'
                    '81301F599F4B5C578CA8CB69D164EA351D89E159C7A6B599951E529256BCA5EF'
                )
            } else { continue }
            if ((Get-FileHash -LiteralPath $path).Hash -in $previousHashes) {
                [IO.File]::Copy($file.FullName, $path, $true)
            }
            continue
        }
        if ($Profile -ne 'Mapper' -and $file.Name -in 'Server.cfg','Engine.cfg') {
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
    $assets = if ($name -eq 'Client') { "$content\assets" } else { "$content\mapper" }
    robocopy $assets "$target\data" /E /XD cache /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
    if ($LASTEXITCODE -ge 8) { throw "Cannot stage $name data" }
    if ($name -eq 'Client') {
        if (!(Test-Path -LiteralPath "$content\fallout.dat" -PathType Leaf)) { throw 'Missing Content/fallout.dat' }
        robocopy "$content" $target fallout.dat /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
        if ($LASTEXITCODE -ge 8 -or !(Test-Path -LiteralPath "$target\fallout.dat")) { throw 'Missing fallout.dat' }
        if ($Profile -ne 'Mapper') { [void][IO.Directory]::CreateDirectory("$target\clientlogs") }
    }
}
