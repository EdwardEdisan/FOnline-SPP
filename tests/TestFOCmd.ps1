param([Parameter(Mandatory)][string]$Exe)
$ErrorActionPreference = 'Stop'
$Exe = (Resolve-Path -LiteralPath $Exe).Path
$dir = New-Item -ItemType Directory -Path (Join-Path $PWD "focmd-test-$([guid]::NewGuid())")
$path = Join-Path $dir.FullName 'world0001.fo'
Push-Location $dir.FullName
try {
    # V1 disk layout: signature, single-player flag, time, scores, location and critter counts.
    $critter = 6 + 4 + 16 + 50 * 72 + 4 + 4
    $bag = $critter + 6204
    # One critter, no critter events, six empty groups and the trailing version.
    $end = $critter + 7404 + 4 + 6 * 4
    $data = New-Object byte[] ($end + 2)
    [byte[]]$signature = 70,79,87,0,1,0
    $signature.CopyTo($data, 0)
    $data[$critter - 4] = 1
    $data[$critter] = 42
    $data[$bag - 1] = 2
    $data[$bag] = 74
    $data[$bag + 16] = 83
    $data[$end] = 1
    [IO.File]::WriteAllBytes($path, $data)
    $dump = & $Exe ShowWorld world0001.fo
    if ($LASTEXITCODE) { throw "ShowWorld failed ($LASTEXITCODE)" }
    function Assert-WorldField([int]$Offset, [string]$Field) {
        $pattern = '^0x0*{0:X}\s+\d+\s+\*?{1}$' -f $Offset, [regex]::Escape($Field)
        if (!($dump -match $pattern)) { throw "Missing $Field at byte $Offset" }
    }
    Assert-WorldField $critter 'Critter[0]::Data::Id = 42'
    Assert-WorldField $bag 'Critter[0]::Data::Bag[0]::ItemPid = 74'
    Assert-WorldField ($bag + 16) 'Critter[0]::Data::Bag[1]::ItemPid = 83'
    Assert-WorldField $end 'Version = 1'
    $data[$end] = 2
    [IO.File]::WriteAllBytes($path, $data)
    $invalid = & $Exe ShowWorld world0001.fo
    if (!$LASTEXITCODE -or !($invalid -match 'version mismatch')) { throw 'Expected version mismatch' }
    Write-Host 'FOCmd V1 offsets and version checks passed'
} finally {
    Pop-Location
    if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path }
    [IO.Directory]::Delete($dir.FullName)
}
