# Run against a disposable deployment under build, never the user's runtime.
param([Parameter(Mandatory)][string]$Stage)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../build").Path + '\'
$stage = (Resolve-Path $Stage).Path
if (!$stage.StartsWith($root,[StringComparison]::OrdinalIgnoreCase)) { throw 'Expected a test deployment in build' }
Add-Type @'
using System;
using System.Text;
using System.Runtime.InteropServices;
public static class ToolWindow {
    delegate bool Visit(IntPtr h, IntPtr data);
    [DllImport("user32")] static extern bool EnumWindows(Visit cb, IntPtr data);
    [DllImport("user32")] static extern bool EnumChildWindows(IntPtr h, Visit cb, IntPtr data);
    [DllImport("user32")] static extern int GetWindowThreadProcessId(IntPtr h, out int pid);
    [DllImport("user32",CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h,StringBuilder text,int size);
    [DllImport("user32",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h,StringBuilder text,int size);
    [DllImport("user32")] static extern bool IsWindowEnabled(IntPtr h);
    [DllImport("user32")] static extern IntPtr SendMessageTimeout(IntPtr h,uint msg,IntPtr w,IntPtr l,uint flags,uint timeout,out IntPtr result);
    public static string Probe(int id) {
        string found = null;
        EnumWindows(delegate(IntPtr h, IntPtr unused) {
            int pid;
            GetWindowThreadProcessId(h,out pid);
            if (pid!=id || !IsWindowEnabled(h)) return true;
            var title=new StringBuilder(256);
            var cls=new StringBuilder(256);
            GetClassName(h,cls,256);
            if(GetWindowText(h,title,256)==0 || cls.ToString()=="#32770") return true;
            if(title.ToString()=="Microsoft .NET Framework") return true;
            int children=0;
            EnumChildWindows(h,delegate(IntPtr a,IntPtr b){children++;return true;},IntPtr.Zero);
            if(children==0 && !cls.ToString().StartsWith("GlassWndClass")) return true;
            IntPtr result;
            if(SendMessageTimeout(h,0,IntPtr.Zero,IntPtr.Zero,2,1500,out result)==IntPtr.Zero) return true;
            found=title+" | "+cls+" | controls="+children;
            return false;
        },IntPtr.Zero);
        return found;
    }
}
'@
$apps = @(Get-ChildItem "$stage/Tools/*/*.exe" -File)
if (Test-Path "$stage/Tools/Editors") {
    $apps = @(Get-ChildItem "$stage/Tools/*/*/*.exe" -File | Where-Object BaseName -ne FOCmd)
    $apps += Get-Item "$stage/Client/FOConfig.exe"
}
if ($apps.Count -ne 18) { throw "Expected 18 tools, found $($apps.Count)" }
$failed = @()
foreach ($app in $apps) {
    $launcher = Start-Process $app.FullName -WorkingDirectory $app.DirectoryName -WindowStyle Hidden -PassThru
    $ui = $launcher
    try {
        if ($app.BaseName -in 'FEV','Character-Planner') {
            Start-Sleep -Milliseconds 900
            $child = Get-CimInstance Win32_Process -Filter "ParentProcessId=$($launcher.Id) AND Name='javaw.exe'"
            if (!$child) { throw 'Java window process missing' }
            $ui = Get-Process -Id $child.ProcessId
        }
        $limit = [DateTime]::UtcNow.AddSeconds(15)
        do {
            Start-Sleep -Milliseconds 800
            if ($ui.HasExited) { throw "Exited early ($($ui.ExitCode))" }
            $result = [ToolWindow]::Probe($ui.Id)
            if ($app.BaseName -eq 'WorldEditor' -and $result -notlike 'FOnline WorldEditor *') { $result = $null }
            if ($app.BaseName -eq 'FOMonitor' -and $result -notlike 'FOMonitor *') { $result = $null }
        } until ($result -or [DateTime]::UtcNow -gt $limit)
        if (!$result) { throw 'No responsive main window' }
        "$($app.BaseName) | $result"
    } catch {
        $failed += $app.BaseName
        Write-Warning "$($app.BaseName) $_"
    } finally {
        try {
            if (!$ui.HasExited -and $ui.CloseMainWindow()) { [void]$ui.WaitForExit(2500) }
        } catch { if (!$ui.HasExited) { throw } }
        foreach ($process in $ui,$launcher) {
            if (!$process.WaitForExit(300)) {
                try { $process.Kill() } catch { if (!$process.HasExited) { throw } }
            }
        }
    }
}
if ($failed.Count) { throw "Failed windows: $failed" }
