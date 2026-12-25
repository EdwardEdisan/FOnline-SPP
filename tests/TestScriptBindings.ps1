param([string]$LogDirectory = "$PSScriptRoot/../build/x64/script-check",
      [string]$ContentRoot = "$PSScriptRoot/../Content")
$ErrorActionPreference = 'Stop'
$functions = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
foreach ($line in [IO.File]::ReadLines("$LogDirectory/Server.log")) {
    if ($line -cmatch '^Function\t(.+)\.fos\t(\w+) ([\w:]+)\((.*)\)$') {
        $name = $Matches[1].Replace('\','/') + '@' + $Matches[3]
        $signature = $Matches[2] + '(' + ($Matches[4] -replace '&inout','&' -replace ' = [^,]+','' -replace ' ','') + ')'
        [void]$functions.Add("$name $signature")
    }
}
if (!$functions.Count) { throw 'Run ASCompiler --Server --ScriptsCfg --ListFunctions first' }
$issues = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
$counts = @{}
$unresolved = [Collections.Generic.List[string]]::new()
$incomplete = 0
function Check-Binding($target, $signature, $position) {
    $counts[$kind]++
    foreach ($sig in $signature) {
        if ($functions.Contains("$target $sig")) { return }
    }
    $status = if ($active) { 'Registered' } else { 'Unregistered' }
    $key = "$status $kind $target $($signature -join '|')"
    $id = "$($file.Name) $kind $position $target"
    if ($active) { $unresolved.Add($id) }
    [void]$issues.Add("$key $($file.Name) $position")
}
$maps = @{}
foreach ($line in Get-Content "$ContentRoot/maps/Locations.cfg") {
    if ($line -match '^\s*map_\d+\s*=\s*(\S+)') { $maps[$Matches[1]] = $true }
}
$dialogs = @{}
foreach ($line in Get-Content "$ContentRoot/dialogs/dialogs.cfg") {
    if ($line -match '^\s*([^\s#]+)\s*=\s*[1-9]\d*') { $dialogs[$Matches[1]] = $true }
}
$items = @{}
foreach ($line in Get-Content "$ContentRoot/proto/items/items.lst") {
    $items[$line.Trim()] = $true
}
if (!$maps.Count -or !$dialogs.Count -or !$items.Count) { throw 'Empty content registry' }
foreach ($file in Get-ChildItem "$ContentRoot/maps" -Filter *.fomap) {
    $active = $maps.ContainsKey($file.BaseName)
    $text = [IO.File]::ReadAllText($file.FullName)
    if ($text -notmatch '(?m)^(ScriptModule|ScriptName|FuncName|ScriptFunc)\b') { continue }
    $start = 0
    $kind = 'Map'
    $module = ''
    $func = ''
    # Only parse blocks containing a binding. A new object resets both names.
    foreach ($field in [regex]::Matches($text, '(?m)^(MapObjType|ScriptModule|ScriptFunc|ScriptName|FuncName)[ \t]+(\S+)')) {
        $key = $field.Groups[1].Value
        $value = $field.Groups[2].Value
        if ($key -eq 'MapObjType') {
            if ($module -or $func) {
                $incomplete++
                if ($active -and ($kind -eq 'Map' -or ($module -and $kind -ne 'Scenery'))) {
                    throw "Incomplete $kind binding in $($file.Name) at offset $start"
                }
            }
            $start = $field.Index
            $kind = @('Critter','Item','Scenery')[[int]$value]
            $module = ''
            $func = ''
            continue
        }
        if ($value -eq '-') { continue }
        if ($key -in 'ScriptModule','ScriptName') { $module = $value } else { $func = $value }
        if (!$module -or !$func) { continue }
        $sig = "void($kind&,bool)"
        if ($kind -eq 'Scenery') {
            $end = $text.IndexOf('MapObjType',$start+1,[StringComparison]::Ordinal)
            if ($end -lt 0) { $end = $text.Length }
            $block = $text.Substring($start,$end-$start)
            $params = ''
            if ($block -match '(?m)^Scenery_ParamsCount\s+(\d+)') {
                if ([int]$Matches[1] -gt 5) { throw "Invalid scenery argument count in $($file.Name)" }
                $params = ',int' * [int]$Matches[1]
            }
            $sig = "bool(Critter&,Scenery&,int,Item@$params)"
            if ($block -match '(?m)^ProtoId\s+3852\b') { $sig = "void(Critter&,Scenery&,bool,uint8$params)" }
        }
        $position = 'header'
        if ($kind -ne 'Map') {
            $short = $text.Substring($start,$field.Index-$start)
            $position = [regex]::Match($short,'(?m)^ProtoId\s+(\d+)').Groups[1].Value
            $position += '/' + [regex]::Match($short,'(?m)^MapX\s+(\d+)').Groups[1].Value
            $position += '/' + [regex]::Match($short,'(?m)^MapY\s+(\d+)').Groups[1].Value
        }
        Check-Binding "$module@$func" $sig $position
        $module = ''
        $func = ''
    }
    if ($module -or $func) {
        $incomplete++
        if ($active -and ($kind -eq 'Map' -or ($module -and $kind -ne 'Scenery'))) {
            throw "Incomplete $kind binding in $($file.Name) at offset $start"
        }
    }
}
$kind = 'ItemProto'
foreach ($file in Get-ChildItem "$ContentRoot/proto" -Filter *.fopro -Recurse) {
    $active = $items.ContainsKey($file.Name)
    $text = [IO.File]::ReadAllText($file.FullName)
    foreach ($block in [regex]::Split($text,'(?m)^\[Proto\]')) {
        $module = [regex]::Match($block,'(?m)^ScriptModule[ \t]*=[ \t]*(\S+)').Groups[1].Value
        $func = [regex]::Match($block,'(?m)^ScriptFunc[ \t]*=[ \t]*(\S+)').Groups[1].Value
        if ($module -or $func) { Check-Binding "$module@$func" 'void(Item&,bool)' ([regex]::Match($block,'(?m)^ProtoId=.*').Value.Trim()) }
    }
}
foreach ($file in Get-ChildItem "$ContentRoot/dialogs" -Filter *.fodlg) {
    $active = $dialogs.ContainsKey($file.BaseName)
    $text = [IO.File]::ReadAllText($file.FullName)
    $dialog = [regex]::Match($text,'(?ms)^\[dialog\](.*?)(?=^\[|\z)').Groups[1].Value
    $calls = [regex]::Matches($dialog,'\b([DR])\s+_script\s+(\S+)\s+(\d+)')
    if ($active -and $calls.Count -ne [regex]::Matches($dialog,'\b_script\b').Count) {
        throw "Unparsed dialog binding in $($file.Name)"
    }
    foreach ($call in $calls) {
        if ([int]$call.Groups[3].Value -gt 5) { throw "Invalid argument count in $($file.Name)" }
        $kind = $call.Groups[1].Value
        $params = ',int' * [int]$call.Groups[3].Value
        $sig = "bool(Critter&,Critter@$params)"
        if ($kind -eq 'R') { $sig = @("void(Critter&,Critter@$params)", "uint(Critter&,Critter@$params)") }
        Check-Binding $call.Groups[2].Value $sig $call.Index
    }
    $kind = 'Dialog'
    foreach ($call in [regex]::Matches($dialog,'(?m)^[ \t]*\d+\s+\d+\s+(\S+@\S+)')) {
        Check-Binding $call.Groups[1].Value @('void(Critter&,Critter@,string@)','uint(Critter&,Critter@,string@)') $call.Index
    }
}
# Literal RPCs are candidates only. Sources can include debug-only and unregistered code.
$client = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
foreach ($line in [IO.File]::ReadLines("$LogDirectory/Client.log")) {
    if ($line -cmatch '^Function\t(.+)\.fos\tvoid ([\w:]+)\(int, int, int, string@, int\[\]@\)$') {
        [void]$client.Add($Matches[1].Replace('\','/') + '@' + $Matches[2])
    }
}
if (!$client.Count) { throw 'Missing client declarations' }
foreach ($file in Get-ChildItem "$PSScriptRoot/../Scripts" -Recurse -Filter *.fos) {
    $source = [IO.File]::ReadAllText($file.FullName) -replace '(?s)/\*.*?\*/|//[^\r\n]*',''
    foreach ($call in [regex]::Matches($source,'\b(RunClientScript|RunServerScriptUnsafe|RunServerScript)\s*\(\s*"([\w/]+@\w+)"\s*,')) {
        $target = $call.Groups[2].Value
        $counts['RPC']++
        if ($call.Groups[1].Value -eq 'RunClientScript') {
            $found = $client.Contains($target)
        } else {
            $found = $functions.Contains("$target void(Critter&,int,int,int,string@,int[]@)")
        }
        if (!$found) { [void]$issues.Add("RPC $target $($file.Name)") }
    }
}
$report = "$LogDirectory/BindingIssues.txt"
$issues | Sort-Object | Set-Content -LiteralPath $report -Encoding UTF8
foreach ($kind in ($counts.Keys | Sort-Object)) { Write-Host "$kind bindings checked $($counts[$kind])" }
Write-Host "Incomplete map fields (including unused editor fields) $incomplete"
Write-Host "Binding diagnostics $($issues.Count) in $report"
if ($unresolved.Count) { throw "Unresolved registered bindings: $($unresolved -join '; '). See $report" }
