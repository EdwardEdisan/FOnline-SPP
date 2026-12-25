param(
    [Parameter(Mandatory)][string]$Directory,
    [Parameter(Mandatory)][ValidateSet('ClientGL', 'MapperGL')][string]$Component,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Map = 'landersp_Gate',
    [ValidateRange(1, 65535)][int]$MapPid = 595,
    [ValidateRange(1, 9999)][int]$Warmup = 180,
    [ValidateRange(1, 9999)][int]$Frames = 480,
    [switch]$Uncapped,
    [ValidatePattern('^[1-9][0-9]{2,4}x[1-9][0-9]{2,4}$')][string]$Resolution
)

$ErrorActionPreference = 'Stop'
$dir = (Resolve-Path -LiteralPath $Directory).Path
$total = $Warmup + $Frames
if ($total -gt 10000) { throw 'GraphicsSmoke supports up to 10000 frames' }
$category = [System.Diagnostics.PerformanceCounterCategory]::new('GPU Process Memory')
$null = $category.ReadCategory()
$options = "--GraphicsSmoke $total --ProfileFrames $Warmup"
if ($Uncapped) { $options += ' --FixedFPS 0' }
if ($Resolution) {
    $width, $height = $Resolution.Split('x')
    $options += " --ScreenWidth $width --ScreenHeight $height --InterfaceScale 0"
}
if ($Component -eq 'ClientGL') {
    $options += ' --Start'
    $pattern = "$dir/clientlogs/client_*.log"
    $scene = "pid<$MapPid>.*Local map loaded[.].*Chosen parameters"
} else {
    $options += " --Map $Map"
    $pattern = "$dir/Mapper.log"
    $scene = "Loaded map<$Map>"
}

$start = Get-Date
$process = Start-Process -FilePath "$dir/$Component.exe" -WorkingDirectory $dir -ArgumentList $options -WindowStyle Hidden -PassThru
$samples = @()
$log = $null
while (!$process.WaitForExit(250)) {
    if (((Get-Date) - $start).TotalMinutes -gt 5) { throw "Timeout for PID $($process.Id)" }
    if (!$log) {
        $log = Get-ChildItem -Path $pattern -ErrorAction SilentlyContinue |
            Where-Object { $_.LastWriteTime -ge $start } | Sort-Object LastWriteTime -Descending | Select-Object -First 1
        if (!$log) { continue }
    }
    $text = Get-Content -LiteralPath $log.FullName -Raw
    if ($text -notmatch 'Frame profile begin' -or $text -match 'Frame profile end') { continue }
    $data = $category.ReadCategory()
    $instances = @($data['Dedicated Usage'].Keys | Where-Object { $_ -like "pid_$($process.Id)_*" })
    if (!$instances.Count -or $process.HasExited) { continue }
    $dedicated = $shared = 0L
    foreach ($instance in $instances) {
        $dedicated += $data['Dedicated Usage'][$instance].RawValue
        $shared += $data['Shared Usage'][$instance].RawValue
    }
    $samples += [pscustomobject]@{ Dedicated = $dedicated; Shared = $shared }
}
if ($process.ExitCode -ne 0 -or !$log) { throw "$Component failed or missing log, exit $($process.ExitCode)" }
$text = Get-Content -LiteralPath $log.FullName -Raw
if ($text -notmatch "(?s)$scene.*Frame profile begin" -or
    $text -notmatch "Frame profile end samples=$Frames " -or
    ($Uncapped -and $text -notmatch 'fixedFPS=0 vsync=0') -or
    ($Resolution -and $text -notmatch "Frame profile begin .*size=$Resolution ") -or
    $text -match '(?s)Frame profile begin.*(Disconnect[.]|Script exception).*Frame profile end' -or
    $samples.Count -lt 2) { throw "Incomplete profile. Check $($log.FullName)" }
$d = $samples | Measure-Object Dedicated -Average -Maximum
$s = $samples | Measure-Object Shared -Average -Maximum
[pscustomobject]@{
    Component = $Component
    SpriteProfile = ($text -split '\r?\n' | Where-Object { $_ -match 'Sprite profile batches=' }) -join ' '
    Log = $log.FullName
    Profile = ($text -split '\r?\n' | Where-Object { $_ -match 'Frame profile (begin|end)' }) -join ' '
    MemorySamples = $samples.Count
    DedicatedMeanMiB = [math]::Round($d.Average / 1MB, 2)
    DedicatedPeakMiB = [math]::Round($d.Maximum / 1MB, 2)
    SharedMeanMiB = [math]::Round($s.Average / 1MB, 2)
    SharedPeakMiB = [math]::Round($s.Maximum / 1MB, 2)
}
