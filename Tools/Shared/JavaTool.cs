using System;
using System.IO;
using System.Diagnostics;
using System.Collections.Generic;
using System.Windows.Forms;

static class JavaTool
{
    static IEnumerable<string> Homes()
    {
        string home = Environment.GetEnvironmentVariable("JAVA_HOME");
        if (!String.IsNullOrEmpty(home)) yield return home;
        foreach (var vendor in new[]{"Java","Microsoft","Eclipse Adoptium","Android\\openjdk"})
        {
            var root = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),vendor);
            if (Directory.Exists(root))
                foreach (var dir in Directory.GetDirectories(root,"jdk*")) yield return dir;
        }
    }

    [STAThread]
    static int Main()
    {
        var dir = AppDomain.CurrentDomain.BaseDirectory;
        var jar = Path.GetFileNameWithoutExtension(Application.ExecutablePath) == "FEV" ? "FEV.jar" : "foclassic-char-planner.jar";
        try
        {
            if (jar == "FEV.jar") Directory.CreateDirectory(Path.Combine(dir,"Exports"));
            foreach (var home in Homes())
            {
                string exe = Path.Combine(home,"bin","javaw.exe");
                string release = Path.Combine(home,"release");
                if (!File.Exists(exe) || !File.Exists(release)) continue;
                string info = File.ReadAllText(release);
                if (!info.Contains("OS_ARCH=\"x86_64\"") && !info.Contains("OS_ARCH=\"amd64\"")) continue;
                if (FileVersionInfo.GetVersionInfo(exe).FileMajorPart < 17) continue;
                var start = new ProcessStartInfo(exe, "-jar " + jar) {
                    WorkingDirectory = dir, UseShellExecute = false, RedirectStandardError = true
                };
                using (var java = Process.Start(start))
                {
                    string error = java.StandardError.ReadToEnd();
                    java.WaitForExit();
                    if (java.ExitCode != 0) throw new Exception(error.Length > 0 ? error : "Java exited with code " + java.ExitCode);
                    return 0;
                }
            }
            throw new Exception("Set JAVA_HOME to a 64-bit JDK 17 or newer.");
        }
        catch (Exception e) { MessageBox.Show(e.Message,jar); return 1; }
    }
}
