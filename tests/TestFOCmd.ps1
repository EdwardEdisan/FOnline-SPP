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
    # V2 appends a combat count, ten words per active map and the ordered actor IDs.
    $data[4] = 2
    $v2 = [byte[]]$data[0..($end-1)]
    foreach ($word in 1,204,2,1,3,2,7,100,0,0,81002,5000001,42) {
        $v2 += [BitConverter]::GetBytes([uint32]$word)
    }
    $v2 += [byte[]](2,0)
    [IO.File]::WriteAllBytes($path,$v2)
    $dump = & $Exe ShowWorld world0001.fo
    if ($LASTEXITCODE) { throw 'V2 dump failed' }
    Assert-WorldField $end 'CombatCount = 1'
    Assert-WorldField ($end+40) 'Combat[0]::RemainingMs = 81002'
    Assert-WorldField ($end+48) 'Combat[0]::Actor[1] = 42'
    Assert-WorldField ($end+52) 'Version = 2'
    $v2[$end+12] = 2
    [IO.File]::WriteAllBytes($path,$v2)
    $null = & $Exe ShowWorld world0001.fo
    if (!$LASTEXITCODE) { throw 'Accepted an out-of-range turn cursor' }
    Write-Host 'FOCmd V1 and V2 offsets and version checks passed'
} finally {
    Pop-Location
    if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path }
    [IO.Directory]::Delete($dir.FullName)
}
