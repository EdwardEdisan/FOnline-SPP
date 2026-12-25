using System;
using System.Collections.Generic;
using System.Drawing;
using System.Linq;
using System.Windows.Forms;

sealed partial class Editor
{
    ComboBox npcPid;
    Label npcCount;
    Button undoBatch;
    Document previousMap;
    string appliedContent;
    bool fillingIds;

    partial void SetupNpcs()
    {
        Text="FOnline   /   Map NPC editor   /   x64";
        MinimumSize=new Size(950,520);
        var bar=new FlowLayoutPanel {Dock=DockStyle.Top,Height=48,Padding=new Padding(6),WrapContents=false};
        bar.Controls.Add(new Label {Text="ProtoId",AutoSize=true,Margin=new Padding(5,8,6,0)});
        npcPid=new ComboBox {DropDownStyle=ComboBoxStyle.DropDownList,Width=114,MaxDropDownItems=20};
        npcPid.SelectedIndexChanged+=delegate { if(!fillingIds) RefreshRows(); };
        bar.Controls.Add(npcPid);
        ActionButton(bar,"Edit group...",EditGroup);
        ActionButton(bar,"Undo batch",UndoBatch);
        undoBatch=(Button)bar.Controls[bar.Controls.Count-1];
        undoBatch.Enabled=false;
        npcCount=new Label {AutoSize=true,Margin=new Padding(14,8,0,0),ForeColor=Color.FromArgb(20,78,96)};
        bar.Controls.Add(npcCount);
        Controls.Add(bar);
        grid.BringToFront();
        grid.CellEndEdit+=delegate(object sender,DataGridViewCellEventArgs e) {
            if(e.RowIndex<0 || e.RowIndex>=grid.Rows.Count) return;
            var row=grid.Rows[e.RowIndex].DataBoundItem as Record;
            if(row!=null && row.Field=="ProtoId") BeginInvoke(new Action(delegate {
                FillIds(null); RefreshRows();
            }));
        };
    }

    partial void ReloadNpcs()
    {
        if(npcPid==null) return;
        previousMap=null;
        undoBatch.Enabled=false;
        FillIds(null);
    }

    void FillIds(int? selected)
    {
        fillingIds=true;
        try {
            npcPid.Items.Clear();
            npcPid.Items.Add("All NPCs");
            foreach(int pid in NpcBatch.Ids(doc).Select(r=> {
                int n; return int.TryParse(r.Value,out n)?n:0;
            }).Where(n=>n>0 && n<=9999).Distinct().OrderBy(n=>n))
                npcPid.Items.Add(pid);
            npcPid.SelectedIndex=selected.HasValue && npcPid.Items.Contains(selected.Value)
                ? npcPid.Items.IndexOf(selected.Value) : 0;
        } finally { fillingIds=false; }
    }

    partial void FilterNpcs(List<Record> rows)
    {
        if(npcPid==null) return;
        if(npcPid.SelectedIndex>0) {
            int pid=(int)npcPid.SelectedItem;
            var matches=new HashSet<string>(NpcBatch.Ids(doc).Where(r=>{
                int n; return int.TryParse(r.Value,out n) && n==pid;
            }).Select(r=>r.Id));
            rows.RemoveAll(r=>!matches.Contains(r.Id));
            npcCount.Text=matches.Count+" NPCs in group   /   "+rows.Count+" visible fields";
        } else npcCount.Text="Choose a ProtoId to edit a group.";
    }

    void EditGroup()
    {
        if(doc==null) return;
        grid.EndEdit();
        if(npcPid.SelectedIndex<=0) { npcPid.DroppedDown=true; return; }
        int pid=(int)npcPid.SelectedItem;
        using(var dialog=new NpcPreview(doc,pid)) {
            if(dialog.ShowDialog(this)!=DialogResult.OK) return;
            var plan=dialog.Plan;
            if(plan.Original!=doc.Content()) throw new InvalidOperationException("Map changed. Preview again.");
            previousMap=doc;
            doc=plan.Result;
            appliedContent=doc.Content();
            undoBatch.Enabled=true;
            var newId=plan.Changes.FirstOrDefault(c=>c.Field=="ProtoId");
            FillIds(newId==null?pid:int.Parse(newId.After));
            search.Clear();
            RefreshRows();
            status.Text="  Unsaved   /   "+plan.Changes.Count+" fields changed on "+plan.Modified+" NPCs. Use Save as to write the map.";
        }
    }

    void UndoBatch()
    {
        grid.EndEdit();
        if(previousMap==null) return;
        if(doc.Content()!=appliedContent && MessageBox.Show("Also discard manual edits made after this batch?",
            Text,MessageBoxButtons.YesNo,MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)!=DialogResult.Yes) return;
        doc=previousMap;
        ReloadNpcs();
        search.Clear();
        RefreshRows();
    }
}

sealed class NpcPreview : Form
{
    readonly Document source;
    readonly int pid;
    readonly DataGridView edits=new DataGridView(), changes=new DataGridView();
    readonly Label summary=new Label();
    readonly Button apply=new Button();
    internal NpcBatch Plan {get; private set;}

    internal NpcPreview(Document map,int selected)
    {
        source=map;
        pid=selected;
        int count=NpcBatch.Ids(map).Count(r=>NpcBatch.Pid(r)==pid);
        Text="Edit NPCs   /   ProtoId "+pid;
        Font=new Font("Segoe UI",10);
        ClientSize=new Size(1040,620);
        MinimumSize=new Size(950,520);
        StartPosition=FormStartPosition.CenterParent;
        Padding=new Padding(12);
        var header=new Label {Dock=DockStyle.Top,Height=58,
            Text="All "+count+" NPCs with ProtoId "+pid+" on this map, regardless of the text filter or selected rows.\r\n"+
            "Enter new values on the left. Blank cells keep existing values. Preview before applying."};
        var split=new SplitContainer {Dock=DockStyle.Fill,Width=1016,SplitterDistance=350,SplitterWidth=10,
            Panel1MinSize=290,Panel2MinSize=430};
        foreach(var g in new[]{edits,changes}) {
            g.Dock=DockStyle.Fill;
            g.AllowUserToAddRows=g.AllowUserToDeleteRows=g.AllowUserToResizeRows=false;
            g.RowHeadersVisible=false;
            g.BackgroundColor=Color.WhiteSmoke;
            g.AutoSizeColumnsMode=DataGridViewAutoSizeColumnsMode.Fill;
            g.RowTemplate.Height=27;
            g.AlternatingRowsDefaultCellStyle.BackColor=Color.AliceBlue;
            g.AutoGenerateColumns=false;
        }
        edits.Columns.Add("Field","Field");
        edits.Columns[0].ReadOnly=true;
        edits.Columns[0].FillWeight=165;
        edits.Columns.Add("NewValue","New value");
        foreach(string key in NpcBatch.Fields(source,pid)) edits.Rows.Add(key,"");
        edits.CellBeginEdit+=delegate { InvalidatePreview(); };
        edits.CellValueChanged+=delegate { InvalidatePreview(); };
        foreach(string key in new[]{"NPC","Hex","Field","Before","After"})
            changes.Columns.Add(new DataGridViewTextBoxColumn {DataPropertyName=key,HeaderText=key,
                FillWeight=key=="Field"?175:key=="NPC"?70:110});
        changes.ReadOnly=true;
        changes.SelectionMode=DataGridViewSelectionMode.FullRowSelect;
        split.Panel1.Controls.Add(edits);
        split.Panel2.Controls.Add(changes);
        var footer=new FlowLayoutPanel {Dock=DockStyle.Bottom,Height=49,Padding=new Padding(0,8,0,0)};
        var preview=new Button {Text="Preview",Width=112,Height=32};
        apply.Text="Apply to map";apply.Width=140;apply.Height=32;
        var cancel=new Button {Text="Cancel",Width=95,Height=32,DialogResult=DialogResult.Cancel};
        CancelButton=cancel;
        summary.AutoSize=true;
        summary.Margin=new Padding(12,9,0,0);
        footer.Controls.AddRange(new Control[]{preview,apply,cancel,summary});
        Controls.Add(split);Controls.Add(header);Controls.Add(footer);
        preview.Click+=delegate {
            try { Preview(); } catch(Exception e) { MessageBox.Show(e.Message,Text); }
        };
        apply.Click+=delegate { if(Plan!=null && Plan.Changes.Count>0) DialogResult=DialogResult.OK; };
        InvalidatePreview();
    }

    void InvalidatePreview()
    {
        Plan=null;
        apply.Enabled=false;
        changes.DataSource=null;
        summary.Text="No preview yet";
    }

    void Preview()
    {
        edits.EndEdit();
        InvalidatePreview();
        var updates=new Dictionary<string,string>();
        foreach(DataGridViewRow row in edits.Rows) {
            string value=Convert.ToString(row.Cells[1].Value);
            if(!string.IsNullOrWhiteSpace(value)) updates.Add((string)row.Cells[0].Value,value);
        }
        Plan=new NpcBatch(source,pid,updates);
        changes.DataSource=Plan.Changes;
        summary.Text=Plan.Modified+" of "+Plan.Matched+" NPCs   /   "+Plan.Changes.Count+" changes   /   No files written";
        apply.Enabled=Plan.Changes.Count>0;
    }
}
