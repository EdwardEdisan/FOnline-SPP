using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;

[assembly: System.Reflection.AssemblyTitle("FOnline SPP Settings")]
[assembly: System.Reflection.AssemblyVersion("1.0.0.0")]

sealed class Config
{
    internal readonly string Path;
    internal readonly List<string> Lines;
    readonly Encoding encoding;
    readonly string ending;
    internal byte[] Original;
    internal Config(string path)
    {
        Path = path;
        Original = File.ReadAllBytes(path);
        encoding = new UTF8Encoding(false, true);
        string text;
        try { text = encoding.GetString(Original); }
        catch (DecoderFallbackException)
        {
            encoding = Encoding.GetEncoding(1251, EncoderFallback.ExceptionFallback, DecoderFallback.ExceptionFallback);
            text = encoding.GetString(Original);
        }
        ending = text.Contains("\r\n") ? "\r" : "";
        Lines = text.Split('\n').ToList();
    }

    // Edit values in place so comments, ordering and repeated keys survive.
    internal void Visit(Action<int,string,string,string> visit)
    {
        string section = "";
        for (int i = 0; i < Lines.Count; i++)
        {
            string line = Lines[i].TrimStart('\uFEFF').Trim();
            if (line.StartsWith("[") && line.EndsWith("]"))
                section = line.Substring(1, line.Length - 2).Trim();
            else if (line.Length > 0 && line[0] != '#' && line[0] != ';' && line.IndexOf('=') > 0)
            {
                int eq = line.IndexOf('=');
                visit(i, section, line.Substring(0, eq).Trim(), line.Substring(eq + 1).Trim());
            }
        }
    }

    internal void Set(int i, string value)
    {
        string line = Lines[i];
        int start = line.IndexOf('=') + 1;
        while (start < line.Length && (line[start] == ' ' || line[start] == '\t')) start++;
        Lines[i] = line.Substring(0, start) + value + line.Substring(Math.Max(start, line.TrimEnd().Length));
    }

    internal string Read(string section, string key, string fallback)
    {
        Visit(delegate(int i, string name, string option, string value) {
            if (section.Equals(name,StringComparison.OrdinalIgnoreCase) &&
                key.Equals(option,StringComparison.OrdinalIgnoreCase)) fallback = value;
        });
        return fallback;
    }

    internal void ApplyGameSettings(string host, int port, string scale)
    {
        var required = new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase) {
            {"Language","engl"}, {"RemoteHost",host}, {"RemotePort",port.ToString()}, {"ProxyType","0"}
        };
        if (scale != null) required["InterfaceScale"] = scale;
        var missing = new HashSet<string>(required.Keys, StringComparer.OrdinalIgnoreCase);
        Visit(delegate(int i, string section, string key, string value) {
            bool main = section.Equals("Game Options", StringComparison.OrdinalIgnoreCase);
            if (!main && !section.Equals("ClientGL", StringComparison.OrdinalIgnoreCase)) return;
            if (required.ContainsKey(key))
            {
                Set(i, required[key]);
                if (main) missing.Remove(key);
            }
        });
        int header = Lines.FindIndex(s => s.TrimStart('\uFEFF').Trim().Equals("[Game Options]", StringComparison.OrdinalIgnoreCase));
        if (header < 0) throw new InvalidDataException("Missing [Game Options] in FOnline.cfg.");
        int end = header + 1;
        while (end < Lines.Count && !Lines[end].TrimStart().StartsWith("[")) end++;
        foreach (string key in missing) Lines.Insert(end++, key + " = " + required[key] + ending);
    }

    internal static void Save(params Config[] files)
    {
        var pending = new Dictionary<Config,byte[]>();
        foreach (var f in files)
        {
            if (!File.ReadAllBytes(f.Path).SequenceEqual(f.Original))
                throw new IOException("Settings have changed on disk. Reopen the configurator before saving.");
            var bytes = f.encoding.GetBytes(string.Join("\n", f.Lines));
            if (!bytes.SequenceEqual(f.Original)) pending.Add(f, bytes);
        }
        var done = new List<Config>();
        string suffix = "." + Guid.NewGuid().ToString("N");
        try
        {
            foreach (var item in pending) File.WriteAllBytes(item.Key.Path + suffix, item.Value);
            foreach (var f in pending.Keys)
            {
                File.Replace(f.Path + suffix, f.Path, f.Path + suffix + ".bak");
                done.Add(f);
            }
        }
        catch
        {
            foreach (var f in done) File.Replace(f.Path + suffix + ".bak", f.Path, null);
            throw;
        }
        finally
        {
            foreach (var f in pending.Keys) File.Delete(f.Path + suffix);
        }
        foreach (var f in done)
        {
            f.Original = pending[f];
            File.Delete(f.Path + suffix + ".bak");
        }
    }
}

sealed class Settings : Form
{
    static readonly Color Ink = Color.FromArgb(24,31,32), PanelColor = Color.FromArgb(36,45,46),
        Accent = Color.FromArgb(244,190,93), Pale = Color.FromArgb(225,233,226);
    readonly FlowLayoutPanel menu = new FlowLayoutPanel();
    readonly Panel body = new Panel();
    readonly Label title = new Label();
    readonly Dictionary<string, Panel> pages = new Dictionary<string,Panel>();
    readonly Dictionary<string, string> groups = new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
    readonly List<Action> updates = new List<Action>();
    readonly Config game, extra;
    bool dirty;

    static Button MakeButton(string text, int w, int h)
    {
        var b = new Button { Text = text, Size = new Size(w,h), FlatStyle = FlatStyle.Flat,
            ForeColor = Pale, BackColor = PanelColor, Margin = new Padding(0,0,0,3), Cursor = Cursors.Hand };
        b.FlatAppearance.BorderSize = 0;
        return b;
    }

    void SelectPage(string name)
    {
        foreach (Button b in menu.Controls)
        {
            b.BackColor = b.Text == name ? Accent : PanelColor;
            b.ForeColor = b.Text == name ? Ink : Pale;
        }
        title.Text = name;
        foreach (var page in pages) page.Value.Visible = page.Key == name;
        pages[name].BringToFront();
    }

    Panel Page(string name)
    {
        if (pages.ContainsKey(name)) return pages[name];
        var p = new Panel { Visible = false, Dock = DockStyle.Fill, AutoScroll = true, BackColor = Ink };
        pages.Add(name,p);
        body.Controls.Add(p);
        var button = MakeButton(name, 176, 31);
        button.TextAlign = ContentAlignment.MiddleLeft;
        button.Padding = new Padding(12,0,0,0);
        button.Click += delegate { SelectPage(name); };
        menu.Controls.Add(button);
        return p;
    }

    static readonly Dictionary<string,int[]> ranges = new Dictionary<string,int[]>(StringComparer.OrdinalIgnoreCase) {
        {"ScreenWidth",new[]{100,30000}}, {"ScreenHeight",new[]{100,30000}}, {"FixedFPS",new[]{-10000,10000}},
        {"Multisampling",new[]{-1,16}}, {"ScrollStep",new[]{4,32}}, {"TextDelay",new[]{1000,3000}},
        {"DamageHitDelay",new[]{0,30000}}, {"DoubleClickTime",new[]{0,1000}}, {"FlushValue",new[]{1,1000}},
        {"BaseTexture",new[]{128,8192}}, {"Animation3dFPS",new[]{0,1000}}, {"Animation3dSmoothTime",new[]{0,10000}}
    };
    static readonly Dictionary<string,string[]> choices = new Dictionary<string,string[]>(StringComparer.OrdinalIgnoreCase) {
        {"DefaultCombatMode",new[]{"Any","Real time","Turn based"}},
        {"IndicatorType",new[]{"Bars","Numbers","Both"}},
        {"CombatMessagesType",new[]{"Detailed","Brief"}}
    };

    string selectedScale;

    void Add(Config file, int index, string key, string value, string group)
    {
        Panel p = Page(group);
        int y = p.Controls.Count * 22;
        string label = Regex.Replace(key, "([a-z])([A-Z])", "$1 $2").Replace("Treshold","Threshold").Replace("Fps","FPS");
        if (file == game && key == "FullScreen") label = "Borderless fullscreen";
        var row = new Label { Text = label, Left = 0, Top = y, Width = 295, Height = 41,
            Padding = new Padding(10,0,0,0), TextAlign = ContentAlignment.MiddleLeft,
            BackColor = PanelColor, AutoEllipsis = true };
        p.Controls.Add(row);
        Control input;
        Func<string> read;
        int n;
        bool flag;
        bool isNumber = int.TryParse(value, out n);
        if (file == game && key == "InterfaceScale" && isNumber)
        {
            var box = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, FlatStyle = FlatStyle.Flat };
            var scales = new List<int> {0, 100, 125, 150, 175, 200, 225, 250, 300};
            if (!scales.Contains(n)) scales.Add(n);
            foreach (int scale in scales) box.Items.Add(scale == 0 ? "Automatic (DPI and resolution)" : scale + "%");
            box.SelectedIndex = scales.IndexOf(n);
            input = box;
            read = () => scales[box.SelectedIndex].ToString();
            box.SelectedIndexChanged += delegate { dirty = true; };
        }
        else if (file == game && choices.ContainsKey(key) && isNumber && n >= 0 && n < choices[key].Length)
        {
            var box = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, FlatStyle = FlatStyle.Flat };
            box.Items.AddRange(choices[key]);
            box.SelectedIndex = n;
            input = box;
            read = () => box.SelectedIndex.ToString();
            box.SelectedIndexChanged += delegate { dirty = true; };
        }
        else if (file == extra && (value == "0" || value == "1") &&
            Regex.IsMatch(key, "^(Enabled|Awareness|ShowBulletTracers|ShowFactionEmblems|ShowNpcNames|ShowNpcAwareness|ShowPlayerAwareness|OnHeadAwareness|WindowNotifyBlink|WindowNotifySound|NpcNamesSearchBlink|BroadcastEnabled|StatusOverHeadEnabled|MiscOverHeadEnabled|CarTrackerBeep)$"))
        {
            var check = new CheckBox { Checked = value == "1", Text = value == "1" ? "On" : "Off", ForeColor = Accent };
            check.CheckedChanged += delegate { check.Text = check.Checked ? "On" : "Off"; dirty = true; };
            input = check;
            read = () => check.Checked ? "1" : "0";
        }
        else if (bool.TryParse(value, out flag))
        {
            var check = new CheckBox { Checked = flag, Text = flag ? "On" : "Off", ForeColor = Accent };
            check.CheckedChanged += delegate { check.Text = check.Checked ? "On" : "Off"; dirty = true; };
            input = check;
            read = () => check.Checked == flag ? value : (check.Checked ? "true" : "false");
        }
        else if (isNumber && (file == game || group == "Smart loot"))
        {
            int[] bounds;
            if (!ranges.TryGetValue(key,out bounds)) bounds = new[]{0, file == game ? 100 : 1000000};
            var number = new NumericUpDown { Minimum = Math.Min(n,bounds[0]), Maximum = Math.Max(n,bounds[1]), Value = n };
            number.ValueChanged += delegate { dirty = true; };
            number.TextChanged += delegate { dirty = true; };
            input = number;
            read = () => number.Value == n ? value : number.Value.ToString();
        }
        else
        {
            var field = new TextBox { Text = value, BorderStyle = BorderStyle.FixedSingle };
            field.TextChanged += delegate { dirty = true; };
            input = field;
            read = () => field.Text;
        }
        if (!(input is CheckBox))
        {
            input.BackColor = Pale;
            input.ForeColor = Ink;
        }
        input.Name = key;
        input.SetBounds(304,y+7,238,27);
        input.AccessibleName = label;
        p.Controls.Add(input);
        bool edited = false;
        updates.Add(delegate {
            var next = read();
            if (file == game && key == "InterfaceScale")
            {
                selectedScale = next != value || edited ? next : null;
                edited = next != value;
                return;
            }
            if (next != value || edited) file.Set(index,next);
            edited = next != value;
        });
    }

    void Group(string name, string keys)
    {
        Page(name);
        foreach (string key in keys.Split(' ')) groups.Add(key,name);
    }

    readonly TextBox host = new TextBox { Name = "RemoteHost", MaxLength = 253 };
    readonly NumericUpDown port = new NumericUpDown { Name = "RemotePort", Minimum = 1, Maximum = 65535 };

    static int PortNumber(string text, int fallback)
    {
        ushort n;
        return ushort.TryParse(text, out n) && n > 0 ? n : fallback;
    }

    void Connection(string folder)
    {
        var page = Page("Connection");
        string server = Path.Combine(folder,"..","Server","Server.cfg");
        int localPort = 2238;
        if (File.Exists(server))
            localPort = PortNumber(new Config(server).Read("Server","Port",""),localPort);

        host.Text = game.Read("ClientGL","RemoteHost",game.Read("Game Options","RemoteHost","localhost")).Trim();
        if (host.Text.Length == 0) host.Text = "localhost";
        port.Value = PortNumber(game.Read("ClientGL","RemotePort",game.Read("Game Options","RemotePort","")),localPort);
        host.TextChanged += delegate { dirty = true; };
        port.ValueChanged += delegate { dirty = true; };
        port.TextChanged += delegate { dirty = true; };
        foreach (Control input in new Control[] {host,port})
        {
            int y = input == host ? 0 : 44;
            input.AccessibleName = input == host ? "Server IP or hostname" : "Server port";
            page.Controls.Add(new Label { Text = input.AccessibleName, Left = 0, Top = y,
                Width = 230, Height = 41, Padding = new Padding(10,0,0,0),
                TextAlign = ContentAlignment.MiddleLeft, BackColor = PanelColor });
            input.SetBounds(240,y+7,302,27);
            input.BackColor = Pale;
            input.ForeColor = Ink;
            page.Controls.Add(input);
        }
        var reset = MakeButton("Use local server",180,38);
        reset.Name = "UseLocalServer";
        reset.Location = new Point(0,112);
        reset.ForeColor = Accent;
        reset.Click += delegate { host.Text = "localhost"; port.Value = localPort; };
        page.Controls.Add(reset);
        page.Controls.Add(new Label { Left = 0, Top = 164, Width = 540, Height = 64,
            Text = "Single-player default: localhost on port " + localPort + ".\nFor another server, enter its IPv4 address or hostname and port." });
    }

    internal Settings(string folder)
    {
        game = new Config(Path.Combine(folder,"FOnline.cfg"));
        extra = new Config(Path.Combine(folder,"Reloaded.cfg"));

        Text = "FOnline SPP  /  Settings";
        Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        StartPosition = FormStartPosition.CenterScreen;
        Font = new Font("Segoe UI",10);
        BackColor = Ink;
        ForeColor = Pale;
        ClientSize = new Size(808,612);
        FormBorderStyle = FormBorderStyle.FixedSingle;
        MaximizeBox = false;
        var brand = new Label { Text = "FONLINE", ForeColor = Accent, Left = 20, Top = 15,
            Font = new Font("Segoe UI",18,FontStyle.Bold), AutoSize = true };
        Controls.Add(brand);
        Controls.Add(new Label { Left=24,Top=53,Text="SINGLE PLAYER",AutoSize=true });
        title.SetBounds(218,18,550,42);
        title.Font = new Font("Segoe UI",18,FontStyle.Bold);
        Controls.Add(title);
        menu.SetBounds(20,91,191,449);
        menu.FlowDirection = FlowDirection.TopDown;
        menu.WrapContents = false;
        menu.AutoScroll = true;
        Controls.Add(menu);
        body.SetBounds(218,91,572,447);
        Controls.Add(body);
        Group("Display","ScreenWidth ScreenHeight FullScreen VSync FixedFPS Multisampling Light AlwaysOnTop");
        Group("Audio","MusicVolume SoundVolume SoundNotify");
        Group("Gameplay","AlwaysRun ScrollStep ScrollDelay DoubleClickTime TextDelay DamageHitDelay DefaultCombatMode IndicatorType CombatMessagesType InvertMessBox WinNotify");
        Connection(folder);
        Group("Advanced","Logging LoggingTime BaseTexture FlushValue Animation3dFPS Animation3dSmoothTime WindowName");
        Add(game,-1,"InterfaceScale",game.Read("ClientGL","InterfaceScale",
            game.Read("Game Options","InterfaceScale","0")),"Display");
        game.Visit(delegate(int i,string section,string key,string value) {
            if (section.Equals("Game Options",StringComparison.OrdinalIgnoreCase) && groups.ContainsKey(key))
                Add(game,i,key,value,groups[key]);
        });
        var names = new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase) {
            {"Reloaded","Interface"}, {"Bindings","Key bindings"}, {"GMT","Map tools"}, {"Timeouts","Timers"},
            {"Messages","Messages"}, {"CombatLog","Combat log"}, {"SmartLoot","Smart loot"}, {"Misc","Counters"}
        };
        extra.Visit(delegate(int i,string section,string key,string value) {
            if (names.ContainsKey(section) && !Regex.IsMatch(key,"Language|LangChange|RemoteHost|RemotePort|Proxy",RegexOptions.IgnoreCase))
                Add(extra,i,key,value,names[section]);
        });
        SelectPage("Display");
        Controls.Add(new Label { Left=21, Top=565, Width=410, Height=30, Text="Restart the client to apply changes." });
        var cancel = MakeButton("Cancel",116,38);
        cancel.Location = new Point(514,555);
        cancel.Click += delegate { Close(); };
        Controls.Add(cancel);
        CancelButton = cancel;
        var save = MakeButton("Save settings",144,38);
        save.Location = new Point(644,555);
        save.BackColor = Accent;
        save.ForeColor = Ink;
        save.Click += delegate {
            try { SaveSettings(); Close(); }
            catch (Exception e) { MessageBox.Show(this,e.Message,"Could not save settings",MessageBoxButtons.OK,MessageBoxIcon.Error); }
        };
        Controls.Add(save);
        FormClosing += delegate(object sender,FormClosingEventArgs args) {
            if (dirty && MessageBox.Show(this,"Discard unsaved changes?",Text,MessageBoxButtons.YesNo,
                MessageBoxIcon.Question,MessageBoxDefaultButton.Button2) != DialogResult.Yes) args.Cancel = true;
        };
        dirty = false;
    }

    internal void SaveSettings()
    {
        ValidateChildren();
        string address = host.Text.Trim();
        var kind = Uri.CheckHostName(address);
        if ((kind != UriHostNameType.IPv4 && kind != UriHostNameType.Dns) ||
            (Regex.IsMatch(address, @"^[0-9.]+$") && (kind != UriHostNameType.IPv4 || address.Split('.').Length != 4)))
        {
            SelectPage("Connection");
            host.Focus();
            throw new InvalidDataException("Enter an IPv4 address or hostname without a port.");
        }
        foreach (var update in updates) update();
        game.ApplyGameSettings(address,(int)port.Value,selectedScale);
        Config.Save(game,extra);
        dirty = false;
    }

    [STAThread]
    static void Main()
    {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        try
        {
            string folder = AppDomain.CurrentDomain.BaseDirectory;
            if (!File.Exists(Path.Combine(folder,"FOnline.cfg")))
                folder = Path.GetFullPath(Path.Combine(folder,@"..\..\Client"));
            Application.Run(new Settings(folder));
        }
        catch (Exception e) { MessageBox.Show(e.Message,"FOnline SPP Settings",MessageBoxButtons.OK,MessageBoxIcon.Error); }
    }
}
