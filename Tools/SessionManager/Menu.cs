using System;
using System.Drawing;
using System.Windows.Forms;

namespace Spp
{
    internal sealed class WorldMenu : Form
    {
        readonly ListView worlds = new ListView();
        readonly TextBox name = new TextBox();
        readonly Label status = new Label();
        readonly Button play = new Button(), create = new Button(), cancel = new Button();
        readonly Timer timer = new Timer { Interval = 200 };
        Session session;
        bool closing;

        [STAThread]
        static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new WorldMenu());
        }

        void Add(Control control, string text, int x, int y, int width, int height)
        {
            control.Text = text;
            control.SetBounds(x, y, width, height);
            Controls.Add(control);
        }

        internal WorldMenu()
        {
            Text = "FOnline SPP";
            Font = new Font("Segoe UI", 10);
            AutoScaleMode = AutoScaleMode.Dpi;
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;
            StartPosition = FormStartPosition.CenterScreen;
            ClientSize = new Size(636, 490);
            BackColor = Color.FromArgb(25, 32, 30);
            ForeColor = Color.FromArgb(211, 231, 206);
            Add(new Label { Font = new Font(Font.FontFamily, 18, FontStyle.Bold) },
                "Local worlds", 24, 18, 410, 40);
            worlds.View = View.Details;
            worlds.FullRowSelect = true;
            worlds.HideSelection = false;
            worlds.MultiSelect = false;
            worlds.BackColor = Color.FromArgb(16, 22, 21);
            worlds.ForeColor = ForeColor;
            worlds.Columns.Add("World", 257);
            worlds.Columns.Add("Last saved", 183);
            worlds.Columns.Add("ID", 120);
            Add(worlds, "", 24, 68, 588, 224);
            Add(new Label(), "New world name", 24, 309, 280, 23);
            name.MaxLength = 64;
            Add(name, "", 24, 336, 422, 30);
            Add(create, "Create world", 460, 332, 152, 34);
            Add(status, "", 24, 387, 417, 87);
            Add(play, "Play", 460, 396, 152, 48);
            Add(cancel, "Cancel", 460, 396, 152, 48);
            foreach (var button in new[] { play, create, cancel })
            {
                button.FlatStyle = FlatStyle.Flat;
                button.BackColor = Color.FromArgb(46, 67, 56);
            }
            cancel.Visible = false;
            worlds.SelectedIndexChanged += delegate { SelectWorld(); };
            worlds.DoubleClick += delegate { StartSelected(); };
            play.Click += delegate { StartSelected(); };
            cancel.Click += delegate { if (session != null) session.Stop(); };
            name.TextChanged += delegate { create.Enabled = name.Text.Trim().Length > 0; };
            name.Enter += delegate { AcceptButton = create; };
            name.Leave += delegate { AcceptButton = play; };
            create.Click += delegate {
                try
                {
                    var world = World.Create(name.Text);
                    name.Clear();
                    Reload(world.Id);
                }
                catch (Exception e) { status.Text = e.Message; }
            };
            timer.Tick += delegate { Poll(); };
            FormClosing += delegate(object sender, FormClosingEventArgs e) {
                if (session == null) return;
                e.Cancel = true;
                closing = true;
                session.Stop();
            };
            Shown += delegate { Reload(null); };
        }

        void Reload(string selected)
        {
            worlds.Items.Clear();
            create.Enabled = name.Text.Trim().Length > 0;
            play.Enabled = false;
            status.Text = "Create a world to begin.";
            try
            {
                ListViewItem choice = null;
                foreach (World world in World.List())
                {
                    string saved = world.LastSave == DateTime.MinValue ? "New" :
                        world.LastSave.ToLocalTime().ToString("yyyy-MM-dd HH:mm");
                    string id = world.Id ?? "Original";
                    var row = new ListViewItem(new[] { world.Name, saved, id.Substring(0, Math.Min(id.Length, 10)) });
                    row.Tag = world;
                    worlds.Items.Add(row);
                    if (choice == null || (selected != null && world.Id == selected)) choice = row;
                }
                if (choice != null)
                {
                    choice.Selected = choice.Focused = true;
                    choice.EnsureVisible();
                    worlds.Focus();
                    AcceptButton = play;
                    SelectWorld();
                }
                else name.Focus();
            }
            catch (Exception e) { status.Text = e.Message; }
        }

        World Selected
        {
            get { return worlds.SelectedItems.Count == 1 ? (World)worlds.SelectedItems[0].Tag : null; }
        }

        void SelectWorld()
        {
            if (session != null) return;
            var world = Selected;
            play.Enabled = world != null && world.Problem == null;
            if (world != null) status.Text = world.Problem ?? "Close the game to save and return to this menu.";
        }

        void StartSelected()
        {
            if (session != null || !play.Enabled || Selected == null) return;
            try { session = new Session(Selected); }
            catch (Exception e) { status.Text = e.Message; return; }
            worlds.Enabled = name.Enabled = create.Enabled = play.Visible = false;
            cancel.Visible = cancel.Enabled = true;
            status.Text = session.Status;
            timer.Start();
        }

        void Poll()
        {
            bool running = session.Update();
            status.Text = session.Status;
            cancel.Enabled = session.CanCancel;
            if (running)
            {
                if (session.Playing) Hide();
                else if (!Visible && !closing) Show();
                return;
            }
            timer.Stop();
            string result = session.Status;
            string id = Selected == null ? null : Selected.Id;
            session.Dispose();
            session = null;
            if (closing) { Close(); return; }
            cancel.Visible = false;
            worlds.Enabled = name.Enabled = play.Visible = true;
            Show();
            Reload(id);
            if (result != "Ready") status.Text = result;
        }
    }
}
