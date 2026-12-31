param([Parameter(Mandatory)][string]$Server)
$ErrorActionPreference = 'Stop'
$build = [IO.Path]::GetFullPath("$PSScriptRoot\..\build") + '\'
if (![IO.Path]::GetFullPath($Server).StartsWith($build, [StringComparison]::OrdinalIgnoreCase)) { throw 'Expected staged server under build' }
Copy-Item "$PSScriptRoot\WorldContinuity.fos" "$server\scripts"
$main = "$server\scripts\main.fos"
$encoding = [Text.Encoding]::GetEncoding(28591)
$text = [IO.File]::ReadAllText($main,$encoding)
$hook = [regex]'(?m)^uint loop\(\)\s*\{'
if ($hook.Matches($text).Count -ne 1) { throw 'Missing server loop hook' }
$text = $hook.Replace($text, '#include "WorldContinuity.fos"' + "`n" + '$&' + "`n    VisitSharedContainer();")
$entry = [regex]'(?m)^void map_critter_in\(Map& map, Critter& cr\)\s*\{'
if ($entry.Matches($text).Count -ne 1) { throw 'Missing map entry hook' }
$text = $entry.Replace($text, '$&' + "`n    CheckContinuity(map, cr);")
[IO.File]::WriteAllText($main,$text,$encoding)
