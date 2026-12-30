using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Threading;
using Spp;

class SessionX64
{
    static void Check(bool value, string message)
    {
        if (!value) throw new Exception(message);
    }

    static void Run(World world, bool cancel)
    {
        using (var session = new Session(world))
        {
            bool played = false;
            var clock = Stopwatch.StartNew();
            if (cancel) session.Stop();
            while (session.Update())
            {
                Check(clock.Elapsed.TotalMinutes < 6, "Session timeout");
                if (session.Playing && !played)
                {
                    played = true;
                    using (var duplicate = new Session(world))
                    {
                        while (duplicate.Update())
                        {
                            Check(!duplicate.Playing && clock.Elapsed.TotalMinutes < 6, "Duplicate launch");
                            Thread.Sleep(100);
                        }
                        Check(duplicate.Status.Contains("another running server"), "Missing lock error");
                    }
                }
                Thread.Sleep(100);
            }
            Check(session.Status == "Ready" && played != cancel, session.Status);
        }
        string log = File.ReadAllText(Path.Combine(World.Server, "FOnlineServer.log"));
        Check(log.Contains("World committed") && log.Contains("World saver thread stopped"), "Incomplete shutdown");
        Console.WriteLine((cancel ? "Cancelled " : "Played ") + world.Name);
    }

    static void CheckFailure(World world, string message, bool expectClient)
    {
        using (var session = new Session(world))
        {
            bool played = false;
            var clock = Stopwatch.StartNew();
            while (session.Update())
            {
                played |= session.Playing;
                Check(clock.Elapsed.TotalMinutes < 5, "Failure test timeout");
                Thread.Sleep(100);
            }
            Check(played == expectClient && session.Status.Contains(message), session.Status);
        }
    }

    [STAThread]
    static int Main(string[] args)
    {
        // In the client directory this executable delegates to the real renderer with a frame limit.
        if (args.Length > 0 && args[0] == "--SkipIntro")
        {
            if (File.Exists("simulate-failure")) return 17;
            var command = String.Join(" ", args);
            File.WriteAllText("launch.txt", command);
            var info = new ProcessStartInfo("EngineProbe.exe", command + " --GraphicsSmoke 240 --ScreenWidth 1024 --ScreenHeight 768");
            info.UseShellExecute = false;
            info.WindowStyle = ProcessWindowStyle.Hidden;
            using (var client = Process.Start(info))
            {
                if (!client.WaitForExit(90000)) { client.Kill(); return 1; }
                return client.ExitCode;
            }
        }
        try
        {
            var a = World.Create("Пустка A");
            var b = World.Create("Valley B");
            Check(World.List().Single(w => w.Id == a.Id).Name == a.Name, "Metadata mismatch");
            using (var menu = new WorldMenu())
            {
                menu.Opacity = 0;
                menu.Show();
                System.Windows.Forms.Application.DoEvents();
                Check(menu.Controls.OfType<System.Windows.Forms.ListView>().Single().Items.Count == 2, "Missing menu rows");
                menu.Close();
            }
            Run(a, false);
            Run(b, true);
            Run(b, false);
            Run(a, false);
            Check(World.List().All(w => w.LastSave > DateTime.MinValue), "Missing timestamps");
            Check(File.ReadAllText("Server/FOnlineServer.log").Contains("world0001.fo>... complete"), "A not reloaded");
            var listener = new TcpListener(IPAddress.Loopback, Int32.Parse(args[0]));
            listener.ExclusiveAddressUse = true;
            listener.Start();
            try { CheckFailure(a, "server stopped", false); }
            finally { listener.Stop(); }
            Check(File.ReadAllText("Server/FOnlineServer.log").Contains("Cannot bind localhost"), "No bind failure");
            File.WriteAllText("Client/simulate-failure", "");
            CheckFailure(b, "Client closed unexpectedly", true);
            Check(File.ReadAllText("Server/FOnlineServer.log").Contains("World committed"), "Missing final save");
            Console.WriteLine("Occupied port and client failure passed.");
            return 0;
        }
        catch (Exception e) { Console.Error.WriteLine(e); return 1; }
    }
}
