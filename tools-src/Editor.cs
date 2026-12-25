using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;

// Keep offsets into the original file. Saving never serializes unrelated records.
sealed class Record
{
    public string Id { get; set; }
    public string Field { get; set; }
    public string Value { get; set; }
    internal int Start, Length;
    internal int Section;
    internal bool Parameter;
    internal string Original;
}

sealed class Document
{
    internal readonly List<Record> Rows = new List<Record>();
    internal readonly string FileName;
    readonly Encoding encoding;
    readonly byte[] input;
    readonly string text;
    internal string Newline { get { return text.Contains("\r\n") ? "\r\n" : "\n"; } }

    internal Document(string path, string kind) : this(path,kind,null,null) {}

    // Structural edits keep the original bytes for the on-disk conflict check.
    internal Document ReparseDialog(string updated)
    {
        return new Document(FileName,"DialogEditor",this,updated);
    }

    internal Document ReparsePrototypes(string updated)
    {
        return new Document(FileName,"CritterProtoEditor",this,updated);
    }

    internal Document ReparseMap(string updated)
    {
        return new Document(FileName,"FO2077_map_text_massive_critter_editor",this,updated);
    }

    internal static Document BlankPrototypes(string path)
    {
        return new Document(path,"CritterProtoEditor",null,"");
    }

    Document(string path, string kind, Document previous, string updated)
    {
        FileName = path;
        if (previous != null) {
            input = previous.input;
            encoding = previous.encoding;
            text = updated;
        } else {
            input = updated==null ? File.ReadAllBytes(path) : new byte[0];
            encoding = new UTF8Encoding(false,true);
            try { text = encoding.GetString(input); }
            catch (DecoderFallbackException) {
                encoding = Encoding.GetEncoding(1251,EncoderFallback.ExceptionFallback,DecoderFallback.ExceptionFallback);
                text = encoding.GetString(input);
            }
        }
        string id = "", section = "";
        var names=new Dictionary<string,string>();
        var values=new Dictionary<string,Record>();
        bool critter = false;
        int offset = 0, npc = 0, messageEnd = 0, block = -1;
        var message = new Regex(@"\G\{(\d+)\}\{[^}\r\n]*\}\{([^}]*)\}");
        foreach (var raw in text.Split('\n'))
        {
            int start = offset;
            offset += raw.Length + 1;
            if (start < messageEnd) continue;
            string line = raw.Trim('\r',' ','\t','\uFEFF');
            if (line.Length == 0 || line.StartsWith("#") || line.StartsWith(";")) continue;
            start += raw.IndexOf(line,StringComparison.Ordinal);
            if (line.StartsWith("[") && line.EndsWith("]")) {
                section = line; id = "";
                critter=false;
                if(section=="[Critter proto]") block++;
                continue;
            }
            if (kind == "DialogEditor")
            {
                if (section == "[dialog]" && line != "&") Add(start,section,"Node / reply",line);
                else if (line.StartsWith("{"))
                {
                    var msg = message.Match(text,start);
                    if (msg.Success) {
                        Add(msg.Groups[2].Index,section,msg.Groups[1].Value,msg.Groups[2].Value);
                        messageEnd = msg.Index + msg.Length;
                    }
                }
            }
            else if (kind == "CritterTypesCFG_Editor")
            {
                if (!line.StartsWith("@")) continue;
                var tokens = Regex.Matches(line.Split('#')[0],@"\S+");
                if (tokens.Count < 3) continue;
                block++;
                id = tokens[1].Value+"  "+tokens[2].Value;
                string[] fields = "ID Name Alias Multihex Type Walk Run Aim Armor Rotate A B C D E F G H I J K L M N O P Q R S T U V W X Y Z WalkTime RunTime Step1 Step2 Step3 Step4 Sound".Split(' ');
                for (int i=1; i<tokens.Count; i++) {
                    Add(start+tokens[i].Index,id,i<=fields.Length ? fields[i-1] : "Extra "+i,tokens[i].Value);
                    Rows[Rows.Count-1].Section=block;
                }
            }
            else if (kind == "CritterProtoEditor")
            {
                if (section!="[Critter proto]") continue;
                int eq = line.IndexOf('=');
                if (eq < 1) continue;
                string key = line.Substring(0,eq).Trim(), val = line.Substring(eq+1).TrimStart();
                if (key.Equals("Pid",StringComparison.OrdinalIgnoreCase)) id = "PID "+val;
                Add(start+line.Length-val.Length,id,key,val);
                Rows[Rows.Count-1].Section=block;
            }
            else
            {
                if (line.StartsWith("MapObjType"))
                {
                    critter = Regex.IsMatch(line,@"^MapObjType\s+0$");
                    if (critter) { id = "NPC "+(++npc); names.Clear(); values.Clear(); }
                    continue;
                }
                if (!critter) continue;
                var item = Regex.Match(line,@"^(\S+)\s+(.+)$");
                if (!item.Success) continue;
                string key = item.Groups[1].Value, val = item.Groups[2].Value;
                // Pair by slot number, even when index/value lines are interleaved.
                const string indexPrefix="Critter_ParamIndex", valuePrefix="Critter_ParamValue";
                if (key.StartsWith(indexPrefix,StringComparison.Ordinal)) {
                    string slot=key.Substring(indexPrefix.Length);
                    names[slot]=val;
                    if(values.ContainsKey(slot)) values[slot].Field=val;
                    continue;
                }
                Add(start+item.Groups[2].Index,id,key,val);
                if(key.StartsWith(valuePrefix,StringComparison.Ordinal)) {
                    string slot=key.Substring(valuePrefix.Length);
                    var r=Rows[Rows.Count-1];
                    r.Parameter=true;
                    values[slot]=r;
                    if(names.ContainsKey(slot)) r.Field=names[slot];
                }
            }
        }
        if (Rows.Count == 0 && !(kind=="CritterProtoEditor" && text.TrimStart('\uFEFF').Split('\n')
            .All(l=>string.IsNullOrWhiteSpace(l) || l.TrimStart().StartsWith(";") || l.TrimStart().StartsWith("#"))))
            throw new InvalidDataException("No matching records in this file.");
    }

    void Add(int start,string id,string key,string value)
    {
        Rows.Add(new Record {Start=start, Length=value.Length, Id=id, Field=key, Value=value, Original=value});
    }

    internal bool Changed { get { return Rows.Any(r => r.Value != r.Original) || text != encoding.GetString(input); } }
    internal byte[] Bytes() { return encoding.GetBytes(Content()); }
    internal string Content()
    {
        var output = new StringBuilder();
        int pos = 0;
        foreach (var r in Rows.Where(r=>r.Value != r.Original))
        {
            output.Append(text,pos,r.Start-pos);
            output.Append(r.Value);
            pos = r.Start+r.Length;
        }
        output.Append(text,pos,text.Length-pos);
        return output.ToString();
    }

    internal void Save(string path)
    {
        if (String.Equals(Path.GetFullPath(FileName),Path.GetFullPath(path),StringComparison.OrdinalIgnoreCase) &&
            (File.Exists(path) ? !File.ReadAllBytes(path).SequenceEqual(input) : input.Length!=0))
            throw new IOException("File changed on disk. Reopen it first.");
        string tmp = path+"."+Guid.NewGuid().ToString("N");
        try {
            File.WriteAllBytes(tmp,Bytes());
            if (File.Exists(path)) File.Replace(tmp,path,tmp+".bak");
            else File.Move(tmp,path);
        } finally { File.Delete(tmp); }
    }
}

sealed partial class Editor : Form
{
    readonly DataGridView grid = new DataGridView();
    readonly TextBox search = new TextBox();
    readonly Label status = new Label();
    readonly string kind, filter, folder;
    Document doc;
    partial void SetupDialog(FlowLayoutPanel bar);
    partial void ReloadDialog();
    partial void CheckDialog(ref bool allow);
    partial void SetupPrototypes();
    partial void CheckPrototypes(Document value,string path,ref bool allow);
    partial void FilterPrototypes(List<Record> rows);
    partial void SetupPortrait();
    partial void RefreshPortrait();
    partial void SetupNpcs();
    partial void ReloadNpcs();
    partial void FilterNpcs(List<Record> rows);
    bool MayLeave()
    {
        grid.EndEdit();
        return doc == null || !doc.Changed || MessageBox.Show("Discard unsaved changes?",Text,MessageBoxButtons.YesNo)==DialogResult.Yes;
    }

    void RefreshRows()
    {
        if (doc == null) return;
        grid.EndEdit();
        var rows = doc.Rows.Where(r=> (r.Id+" "+r.Field+" "+r.Value).IndexOf(search.Text,StringComparison.OrdinalIgnoreCase)>=0).ToList();
        FilterNpcs(rows);
        grid.DataSource = rows;
        status.Text = "  "+rows.Count+" fields   |   "+doc.FileName;
        FilterPrototypes(rows);
        RefreshPortrait();
    }

    void Open(string path)
    {
        var opened = new Document(path,kind);
        bool allow=true;
        CheckPrototypes(opened,null,ref allow);
        doc = opened;
        ReloadNpcs();
        search.Clear();
        RefreshRows();
        ReloadDialog();
    }

    void ActionButton(FlowLayoutPanel bar,string label,Action action)
    {
        var button = new Button {Text=label,AutoSize=true,Height=30};
        button.Click += delegate {try { action(); } catch(Exception e) {MessageBox.Show(e.Message,Text);} };
        bar.Controls.Add(button);
    }

    internal Editor(string name,string path)
    {
        kind = name;
        bool dialog = kind=="DialogEditor", types=kind=="CritterTypesCFG_Editor", proto=kind=="CritterProtoEditor";
        filter = dialog ? "Dialog files|*.fodlg" : types ? "Critter types|*.cfg" : proto ? "Critter prototypes|*.*" : "Maps|*.fomap";
        folder = Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,@"..\..\Server",
            dialog ? "dialogs" : types ? "data" : proto ? @"proto\critters" : "maps"));
        Text = "FOnline   /   "+(dialog?"Dialog editor":types?"Critter types":proto?"Critter prototypes":"Map critters")+"   /   x64";
        Font = new Font("Segoe UI",10);
        Size = new Size(1060,680);
        MinimumSize = new Size(800,460);
        var bar = new FlowLayoutPanel {Dock=DockStyle.Top, Height=48,Padding=new Padding(6)};
        ActionButton(bar,"Open...",delegate {
            using (var picker = new OpenFileDialog {InitialDirectory=folder,Filter=filter+"|All files|*.*"})
                if (MayLeave() && picker.ShowDialog()==DialogResult.OK) Open(picker.FileName);
        });
        ActionButton(bar,"Save as...",delegate {
            if (doc == null) return;
            grid.EndEdit();
            bool allow=true;
            CheckDialog(ref allow);
            if(!allow) return;
            using (var picker = new SaveFileDialog {FileName=Path.GetFileName(doc.FileName),InitialDirectory=Path.GetDirectoryName(doc.FileName),Filter=filter})
                if (picker.ShowDialog()==DialogResult.OK) {
                    CheckPrototypes(doc,picker.FileName,ref allow);
                    if(!allow) return;
                    doc.Save(picker.FileName);
                    Open(picker.FileName);
                }
        });
        bar.Controls.Add(new Label{Text="Filter",AutoSize=true,Margin=new Padding(15,8,2,0)});
        search.Width=230;
        search.TextChanged += delegate { RefreshRows(); };
        bar.Controls.Add(search);
        ActionButton(bar,"Apply to selection",delegate {
            grid.EndEdit();
            if (grid.CurrentRow==null) return;
            var from=(Record)grid.CurrentRow.DataBoundItem;
            if(proto && from.Field=="Pid") { MessageBox.Show("Use Change PID to keep identifiers unique."); return; }
            var targets=grid.SelectedRows.Cast<DataGridViewRow>().Select(r=>(Record)r.DataBoundItem)
                .Where(r=>r.Field==from.Field && r!=from).ToList();
            if(targets.Count==0) { MessageBox.Show("Select multiple rows with the same field. The active row supplies the value."); return; }
            if(MessageBox.Show("Set "+from.Field+" to "+from.Value+" in "+targets.Count+" other rows?",Text,MessageBoxButtons.YesNo)==DialogResult.Yes)
            { foreach(var r in targets) r.Value=from.Value; grid.Refresh(); RefreshPortrait(); }
        });
        grid.Dock=DockStyle.Fill;
        grid.AutoGenerateColumns=false;
        grid.AllowUserToAddRows=grid.AllowUserToDeleteRows=false;
        grid.SelectionMode=DataGridViewSelectionMode.FullRowSelect;
        grid.RowHeadersVisible=false;
        grid.BackgroundColor=Color.WhiteSmoke;
        grid.RowTemplate.Height=28;
        grid.AlternatingRowsDefaultCellStyle.BackColor=Color.AliceBlue;
        foreach(var key in new[]{"Id","Field","Value"})
            grid.Columns.Add(new DataGridViewTextBoxColumn {HeaderText=key=="Id"?"Record":key,DataPropertyName=key,
                Width=key=="Id"?165:215,ReadOnly=key!="Value",AutoSizeMode=key=="Value"?DataGridViewAutoSizeColumnMode.Fill:DataGridViewAutoSizeColumnMode.None});
        status.Dock=DockStyle.Bottom;
        status.Height=32;
        status.Text="  Open a file to edit values. Save as keeps a backup when overwriting a file.";
        Controls.Add(grid); Controls.Add(status); Controls.Add(bar);
        if(dialog) SetupDialog(bar);
        if(proto) SetupPrototypes();
        if(types || proto) SetupPortrait();
        if(kind=="FO2077_map_text_massive_critter_editor") SetupNpcs();
        FormClosing += delegate(object sender,FormClosingEventArgs e){ e.Cancel=!MayLeave(); };
        if(path!=null) Open(path);
        else if(types && File.Exists(Path.Combine(folder,"CritterTypes.cfg"))) Open(Path.Combine(folder,"CritterTypes.cfg"));
    }
}
