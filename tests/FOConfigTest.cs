using System;
using System.IO;
using System.Linq;
using System.Windows.Forms;

static class ConfigTest
{
    static void Assert(bool ok, string message)
    {
        if (!ok) throw new Exception(message);
    }

    [STAThread]
    static int Main()
    {
        Application.EnableVisualStyles();
        var dir = Directory.CreateDirectory(Path.Combine(Path.GetTempPath(),Guid.NewGuid().ToString("N"))).FullName;
        string a = Path.Combine(dir,"FOnline.cfg"), b = Path.Combine(dir,"Reloaded.cfg");
        try
        {
            var tools = Path.Combine(dir,"Tools","FOConfig");
            Assert(GamePaths.ClientConfig(tools) == Path.Combine(dir,"Client"), "Tools fallback");
            File.Copy("PReloaded/Client/FOnline.cfg",a);
            Assert(GamePaths.ClientConfig(dir) == dir, "Local client config takes priority");
            File.Copy("PReloaded/Client/Reloaded.cfg",b);
            var first = File.ReadAllBytes(a);
            var second = File.ReadAllBytes(b);
            using (var form = new Settings(dir))
            {
                form.SaveSettings();
                Assert(first.SequenceEqual(File.ReadAllBytes(a)) && second.SequenceEqual(File.ReadAllBytes(b)), "No-op save");
            }
            var game = File.ReadAllText(a).Replace("localhost","example.invalid").Replace("engl","russ")
                .Replace("ProxyType = 0","ProxyType = 2").Replace("2238","2241") + "\r\nUnknown = test\r\n";
            var extra = File.ReadAllText(b);
            File.WriteAllText(a,game);
            using (var form = new Settings(dir))
            {
                Assert(form.Controls.Find("Language",true).Length == 0 && form.Controls.Find("RemoteHost",true).Length == 1,"Connection fields");
                ((NumericUpDown)form.Controls.Find("ScreenWidth",true)[0]).Value = 1600;
                ((ComboBox)form.Controls.Find("InterfaceScale",true)[0]).SelectedItem = "150%";
                ((TextBox)form.Controls.Find("AimEyes",true)[0]).Text = "Ctrl E";
                ((CheckBox)form.Controls.Find("Awareness",true)[0]).Checked = false;
                form.SaveSettings();
            }
            Assert(File.ReadAllText(a) == game.Replace("russ","engl")
                .Replace("ProxyType = 2","ProxyType = 0").Replace("1900","1600").Replace("InterfaceScale = 0","InterfaceScale = 150"),"Client values");
            Assert(File.ReadAllText(b) == extra.Replace("AimEyes=Alt E","AimEyes=Ctrl E").Replace("\nAwareness=1","\nAwareness=0"),"Bindings and flags");
            using (var form = new Settings(dir))
            {
                Assert(((ComboBox)form.Controls.Find("InterfaceScale",true)[0]).SelectedItem.ToString() == "150%","Scale round trip");
                var address = (TextBox)form.Controls.Find("RemoteHost",true)[0];
                var port = (NumericUpDown)form.Controls.Find("RemotePort",true)[0];
                Assert(address.Text == "example.invalid" && port.Value == 2241,"Preserve server");
                address.Text = "bad:123";
                try { form.SaveSettings(); throw new Exception("Accepted invalid address"); }
                catch (InvalidDataException) {}
                address.Text = "192.0.2.10";
                port.Value = 3456;
                form.SaveSettings();
            }
            using (var form = new Settings(dir))
            {
                Assert(form.Controls.Find("RemoteHost",true)[0].Text == "192.0.2.10" &&
                    ((NumericUpDown)form.Controls.Find("RemotePort",true)[0]).Value == 3456,"Connection round trip");
                File.AppendAllText(b,"\r\n# external change");
                try { form.SaveSettings(); throw new Exception("Missed external edit"); }
                catch (IOException) {}
            }
            File.WriteAllText(a,File.ReadAllText(a).Replace("InterfaceScale = 150",""));
            using (var form = new Settings(dir))
            {
                var scale = (ComboBox)form.Controls.Find("InterfaceScale",true)[0];
                Assert(scale.SelectedIndex == 0, "Default auto scale");
                scale.SelectedItem = "200%";
                form.SaveSettings();
            }
            Assert(File.ReadAllText(a).Contains("InterfaceScale = 200"), "Upgrade previous config");
            Console.WriteLine("FOConfig x64 settings tests passed.");
            return 0;
        }
        catch (Exception e) { Console.Error.WriteLine(e); return 1; }
        finally
        {
            File.Delete(a);
            File.Delete(b);
            Directory.Delete(dir);
        }
    }
}
