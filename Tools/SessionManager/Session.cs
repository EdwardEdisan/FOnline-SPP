using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Web.Script.Serialization;

namespace Spp
{
    internal sealed class World
    {
        public string Id { get; set; }
        public string Name { get; set; }
        public int Schema { get; set; }
        public string CreatedUtc { get; set; }
        internal DateTime LastSave;
        internal string Problem;

        internal static readonly string Server = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "Server");
        static readonly string Worlds = Path.Combine(Server, "Worlds");
        static readonly JavaScriptSerializer Json = new JavaScriptSerializer();

        internal static World Create(string name)
        {
            name = name.Trim();
            if (name.Length == 0 || name.Length > 64 || Regex.IsMatch(name, @"\p{Cc}"))
                throw new ArgumentException("Use a world name of 1 to 64 printable characters.");
            var world = new World { Id = Guid.NewGuid().ToString("N"), Name = name,
                Schema = 1, CreatedUtc = DateTime.UtcNow.ToString("o") };
            Directory.CreateDirectory(Worlds);
            string temp = Path.Combine(Worlds, "." + world.Id);
            Directory.CreateDirectory(temp);
            File.WriteAllText(Path.Combine(temp, "world.json"), Json.Serialize(world), new UTF8Encoding(false));
            Directory.Move(temp, Path.Combine(Worlds, world.Id));
            return world;
        }

        static World Read(string root, string id)
        {
            var world = new World { Id = id, Name = id ?? "Original world" };
            string file = Path.Combine(root, "world.json");
            if (id != null && File.Exists(file))
            {
                try
                {
                    var info = Json.Deserialize<World>(File.ReadAllText(file));
                    if (info == null || info.Id != id || info.Schema != 1 || String.IsNullOrWhiteSpace(info.Name))
                        throw new InvalidDataException();
                    world = info;
                }
                catch (Exception)
                {
                    world.Problem = "Cannot read world.json for " + id + ". Check its name, ID and schema.";
                }
            }
            string save = Path.Combine(root, "save");
            if (Directory.Exists(save))
                foreach (string path in Directory.EnumerateFiles(save, "world????.fo"))
                    if (File.GetLastWriteTimeUtc(path) > world.LastSave)
                        world.LastSave = File.GetLastWriteTimeUtc(path);
            if (File.Exists(Path.Combine(save, "publishing")) ||
                (world.LastSave == DateTime.MinValue && Directory.Exists(Path.Combine(root, "save-backups"))))
                world.Problem = "Recovery required. See Restore-World.ps1 in the server directory.";
            return world;
        }

        internal static List<World> List()
        {
            var result = new List<World>();
            if (Directory.Exists(Path.Combine(Server, "save")) || Directory.Exists(Path.Combine(Server, "save-backups")))
                result.Add(Read(Server, null));
            if (Directory.Exists(Worlds))
                foreach (var dir in new DirectoryInfo(Worlds).EnumerateDirectories())
                    if (Regex.IsMatch(dir.Name, @"\A[A-Za-z0-9][A-Za-z0-9_-]{0,47}\z") &&
                        (dir.Attributes & FileAttributes.ReparsePoint) == 0)
                        result.Add(Read(dir.FullName, dir.Name));
            result.Sort((a,b) => b.LastSave.CompareTo(a.LastSave));
            return result;
        }
    }

    internal sealed class Session : IDisposable
    {
        readonly EventWaitHandle ready, stop;
        readonly Process server;
        readonly int port;
        readonly Stopwatch clock = Stopwatch.StartNew();
        Process client;
        bool stopping;
        string failure;
        internal string Status { get; private set; }
        internal bool Playing { get { return client != null && !stopping; } }
        internal bool CanCancel { get { return client == null && !stopping; } }

        static Process Launch(string folder, string exe, string args)
        {
            return Process.Start(new ProcessStartInfo(Path.Combine(folder, exe), args) {
                WorkingDirectory = folder, UseShellExecute = false });
        }

        internal Session(World world)
        {
            if (world.Problem != null) throw new InvalidOperationException(world.Problem);
            if (world.Id != null && !Directory.Exists(Path.Combine(World.Server, "Worlds", world.Id)))
                throw new DirectoryNotFoundException("World directory is missing.");
            string config = File.ReadAllText(Path.Combine(World.Server, "Server.cfg"));
            var match = Regex.Match(config, @"(?im)^[ \t]*Port[ \t]*=[ \t]*(\d+)\b");
            port = match.Success ? Int32.Parse(match.Groups[1].Value) : 4000;
            if (port < 1 || port > 65535) throw new InvalidDataException("Invalid port in Server.cfg.");
            string key = Guid.NewGuid().ToString("N");
            string prefix = @"Local\SPP-" + key;
            ready = new EventWaitHandle(false, EventResetMode.ManualReset, prefix + "-ready");
            try
            {
                stop = new EventWaitHandle(false, EventResetMode.ManualReset, prefix + "-stop");
                string args = "--LocalSession " + key + " --SessionOwner " + Process.GetCurrentProcess().Id +
                    " --SessionPort " + port;
                if (world.Id != null) args += " --WorldId " + world.Id;
                server = Launch(World.Server, "Server.exe", args);
                Status = "Starting " + world.Name + "...";
            }
            catch { Dispose(); throw; }
        }

        internal void Stop()
        {
            stopping = true;
            stop.Set();
            Status = "Waiting for the server to finish saving...";
        }

        // Poll from the UI timer so cancellation stays available during a cold start.
        internal bool Update()
        {
            if (server.HasExited)
            {
                if (server.ExitCode == 2)
                    failure = "Cannot start this session. Check for another running server and verify Server.cfg.";
                else if (server.ExitCode != 0 || !stopping)
                    failure = "The server stopped unexpectedly. Check Server/FOnlineServer.log before continuing.";
                Status = failure ?? "Ready";
                return false;
            }
            if (stopping) return true;
            if (client != null)
            {
                if (client.HasExited)
                {
                    if (client.ExitCode != 0) failure = "Client closed unexpectedly. Check Client/clientlogs.";
                    Stop();
                }
            }
            else if (ready.WaitOne(0))
            {
                try
                {
                    client = Launch(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "Client"), "ClientGL.exe",
                        "--SkipIntro --RemoteHost 127.0.0.1 --ProxyType 0 --RemotePort " + port);
                    Status = "Playing";
                }
                catch (Exception e) { failure = "Could not launch ClientGL. " + e.Message; Stop(); }
            }
            else if (clock.Elapsed.TotalMinutes >= 5)
            {
                failure = "Server startup timed out. Check Server/FOnlineServer.log.";
                Stop();
            }
            return true;
        }

        public void Dispose()
        {
            if (stop != null) { stop.Set(); stop.Dispose(); }
            ready.Dispose();
            if (client != null) client.Dispose();
            if (server != null) server.Dispose();
        }
    }
}
