# Run with Windows PowerShell -STA after Build-Tools.bat.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
$root = Split-Path -Parent $PSScriptRoot
$work = Join-Path $root "build\critable-ui-$([guid]::NewGuid())"
$editor = "$work\Tools\CritableEditor"
$file = "$work\Server\scripts\critical_table.fos"
foreach ($dir in $editor,"$work\Server\scripts","$work\Server\text\engl") {
    [void][IO.Directory]::CreateDirectory($dir)
}
Copy-Item "$root\build\tools-x64\bin\CritableEditor.exe" $editor
Copy-Item "$root\PReloaded\Server\scripts\critical_table.fos" $file
Copy-Item "$root\Content\text\engl\FOCOMBAT.MSG" "$work\Server\text\engl"
# Pin both file paths to the fixture even if the developer has a custom INI.
[IO.File]::WriteAllLines("$editor\CritableEditor.ini", [string[]]@(
    $file, $file, "$work\Server\text\engl\FOCOMBAT.MSG", "$editor\all.html", "$editor\men.html"))
$original = (Get-FileHash $file).Hash
$cwd = [Environment]::CurrentDirectory
try {
    [Environment]::CurrentDirectory = $editor
    [void][Reflection.Assembly]::LoadFrom("$editor\CritableEditor.exe")
    $form = [CritableEditor.MainForm]::new()
    $form.ShowInTaskbar = $false
    $form.Opacity = 0
    $form.Show()
    $value = $form.Controls.Find('multiplier',$true)[0]
    $save = $form.Controls.Find('save',$true)[0]
    $load = $form.Controls.Find('load',$true)[0]
    $save.PerformClick()
    if ((Get-FileHash $file).Hash -ne $original) { throw 'No-op save changed bytes' }
    $expected = [CritableEditor.Data]::Table.Clone()
    if ($value.Value -ne $expected[0]) { throw 'Wrong initial multiplier' }
    $expected[0]++
    $value.Value = $expected[0]
    $save.PerformClick()
    if ((Get-FileHash $file).Hash -eq $original) { throw 'Edit was not saved' }
    $value.Value--
    $load.PerformClick()
    if ($value.Value -ne $expected[0] -or ($expected -join ',') -ne ([CritableEditor.Data]::Table -join ',')) {
        throw 'Reload did not restore the expected table'
    }
    Write-Host "CritableEditor form passed: $($expected.Length) values in $work"
} finally {
    [Environment]::CurrentDirectory = $cwd
    if ($form) { $form.Dispose() }
}
