using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Windows.Forms;

sealed partial class Editor
{
    TabControl views;
    TreeView tree;
    TextBox wording, find;
    Label heading, rule;
    ComboBox target;
    FlowLayoutPanel tableTools;
    DialogGraph graph;
    DialogLine active;
    bool updating;
    List<string> originalIssues;

    partial void SetupDialog(FlowLayoutPanel bar)
    {
        Text="FOnline   /   Dialog editor   /   x64";
        MinimumSize=new Size(960,600);
        Size=new Size(1140,730);
        views=new TabControl {Dock=DockStyle.Fill};
        var branch=new TabPage("Conversation") {Padding=new Padding(8),BackColor=Color.White};
        var table=new TabPage("All fields");
        views.TabPages.Add(branch);
        views.TabPages.Add(table);
        table.Controls.Add(grid);
        tableTools=new FlowLayoutPanel {Dock=DockStyle.Top,Height=46,Padding=new Padding(4)};
        while(bar.Controls.Count>2) tableTools.Controls.Add(bar.Controls[2]);
        table.Controls.Add(tableTools);
        Controls.Add(views);
        views.BringToFront();
        bar.Height=48;
        ActionButton(bar,"Check links",delegate { grid.EndEdit(); if(doc!=null) ShowIssues(new DialogGraph(doc)); });
        bar.Controls.Add(new Label {Text="Find",AutoSize=true,Margin=new Padding(16,8,2,0)});
        find=new TextBox {Width=215};
        bar.Controls.Add(find);
        ActionButton(bar,"Next",FindLine);
        find.KeyDown+=delegate(object sender,KeyEventArgs e) {
            if(e.KeyCode==Keys.Enter) { e.SuppressKeyPress=true; FindLine(); }
        };

        var split=new SplitContainer {Dock=DockStyle.Fill,Width=1040,SplitterDistance=432,
            Panel1MinSize=260,Panel2MinSize=430,SplitterWidth=6};
        branch.Controls.Add(split);
        tree=new TreeView {Dock=DockStyle.Fill,HideSelection=false,FullRowSelect=true,
            ShowLines=false,ItemHeight=27,BorderStyle=BorderStyle.FixedSingle,ShowNodeToolTips=true};
        split.Panel1.Controls.Add(tree);
        var panel=new TableLayoutPanel {Dock=DockStyle.Fill,ColumnCount=1,RowCount=7,Padding=new Padding(14,0,6,0)};
        panel.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));
        foreach(int height in new[]{44,30,0,38,60,50,60})
            panel.RowStyles.Add(new RowStyle(height==0?SizeType.Percent:SizeType.Absolute,height==0?100:height));
        split.Panel2.Controls.Add(panel);
        heading=new Label {Text="Open a .fodlg file to begin",Dock=DockStyle.Fill,TextAlign=ContentAlignment.MiddleLeft,
            Font=new Font("Segoe UI",13,FontStyle.Bold),ForeColor=Color.FromArgb(28,68,86)};
        panel.Controls.Add(heading);
        panel.Controls.Add(new Label {Text="Dialogue text",Dock=DockStyle.Fill});
        wording=new TextBox {Multiline=true,Dock=DockStyle.Fill,ScrollBars=ScrollBars.Vertical,Enabled=false};
        panel.Controls.Add(wording);
        panel.Controls.Add(new Label {Text="Reply destination",Dock=DockStyle.Fill,TextAlign=ContentAlignment.BottomLeft});
        var destinations=new FlowLayoutPanel {Dock=DockStyle.Fill,Padding=new Padding(0,6,0,0)};
        target=new ComboBox {Width=230,DropDownStyle=ComboBoxStyle.DropDownList,Enabled=false};
        destinations.Controls.Add(target);
        ActionButton(destinations,"Go to node",GoToNode);
        panel.Controls.Add(destinations);
        var edit=new FlowLayoutPanel {Dock=DockStyle.Fill};
        ActionButton(edit,"+ Node",delegate { AddLine(false); });
        ActionButton(edit,"+ Reply",delegate { AddLine(true); });
        ActionButton(edit,"Show in table",ShowRaw);
        panel.Controls.Add(edit);
        rule=new Label {Dock=DockStyle.Fill,ForeColor=Color.DimGray,AutoEllipsis=true};
        panel.Controls.Add(rule);
        tree.AfterSelect+=delegate { SelectEntry((DialogLine)tree.SelectedNode.Tag); };
        tree.BeforeExpand+=delegate(object sender,TreeViewCancelEventArgs e) {
            var branchLine=e.Node.Tag as DialogLine;
            if(branchLine==null || branchLine.Parent==null || e.Node.Nodes.Count==0 ||
               e.Node.Nodes[0].Tag!=null) return;
            e.Node.Nodes.Clear();
            AddBranch(e.Node.Nodes,graph.ById[branchLine.Number]);
            e.Node.Nodes[0].Expand();
        };
        target.SelectedIndexChanged+=delegate {
            if(updating || active==null || active.Parent==null || target.SelectedIndex<0) return;
            var pair=(KeyValuePair<uint,string>)target.SelectedItem;
            graph.Redirect(active,pair.Key);
            foreach(var n in tree.Nodes.Find(active.Row.Start.ToString(),true))
                ConfigureLink(n,active);
            rule.Text=active.Row.Value;
            status.Text="  Destination changed. Use Check links to review the conversation.";
        };
        wording.TextChanged+=delegate {
            if(updating || active==null || active.Text==null) return;
            active.Text.Value=wording.Text.Replace("\r\n","\n").Replace("\n",graph.File.Newline);
            foreach(var line in graph.Lines.Where(x=>x.Text==active.Text))
                foreach(var n in tree.Nodes.Find(line.Row.Start.ToString(),true)) Render(n,line);
        };
        views.Deselecting+=delegate(object sender,TabControlCancelEventArgs e) {
            if(updating || doc==null) return;
            grid.EndEdit();
            if(e.TabPage==table) {
                try { LoadGraph(new DialogGraph(doc),null); }
                catch(Exception ex) { e.Cancel=true; MessageBox.Show(ex.Message,Text); }
            } else RefreshRows();
        };
    }

    // Only materialize the path the user opens. A repeated ancestor is a
    // back edge, not a second subtree to expand indefinitely.
    void ConfigureLink(TreeNode n,DialogLine line)
    {
        n.Nodes.Clear();
        Render(n,line);
        if(!graph.ById.ContainsKey(line.Number)) return;
        for(var p=n.Parent;p!=null;p=p.Parent)
            if(p.Tag==graph.ById[line.Number]) {
                n.ToolTipText="Cycle. Use Go to node to return to the destination.";
                return;
            }
        n.Nodes.Add("Expand to follow this reply");
    }

    TreeNode AddBranch(TreeNodeCollection roots,DialogLine line)
    {
        var root=roots.Add(line.Row.Start.ToString(),line.Caption);
        root.Tag=line;
        Render(root,line);
        foreach(var child in line.Replies) {
            var item=root.Nodes.Add(child.Row.Start.ToString(),child.Caption);
            item.Tag=child;
            ConfigureLink(item,child);
        }
        return root;
    }

    void Render(TreeNode node,DialogLine line)
    {
        node.Text=line.Caption.Replace("\r"," ").Replace("\n"," ");
        node.ToolTipText=line.Row.Value;
        bool broken=line.Parent!=null && !DialogGraph.Actions.ContainsKey(line.Number) && !graph.ById.ContainsKey(line.Number);
        node.ForeColor=broken || line.Text==null ? Color.Firebrick :
            line.Parent==null ? Color.FromArgb(26,74,93) : Color.FromArgb(48,58,64);
    }

    void LoadGraph(DialogGraph value,int? index)
    {
        updating=true;
        tree.BeginUpdate();
        try {
            graph=value;
            doc=value.File;
            active=null;
            tree.Nodes.Clear();
            target.Items.Clear();
            foreach(var pair in DialogGraph.Actions) target.Items.Add(pair);
            foreach(var line in graph.Nodes) target.Items.Add(new KeyValuePair<uint,string>(line.Number,"Node "+line.Number));
            target.DisplayMember="Value";
            foreach(var line in graph.Nodes) AddBranch(tree.Nodes,line);
            TreeNode selected=index.HasValue ?
                tree.Nodes.Find(graph.Lines[index.Value].Row.Start.ToString(),true)[0] : tree.Nodes[0];
            tree.Nodes[0].Expand();
            tree.SelectedNode=selected;
            tree.SelectedNode.EnsureVisible();
            grid.DataSource=null;
            status.Text="  "+value.Nodes.Count+" nodes   /   "+(value.Lines.Count-value.Nodes.Count)
                +" replies   /   "+value.Issues.Count+" link or text issues   /   "+doc.FileName;
        } finally { tree.EndUpdate(); updating=false; }
        SelectEntry((DialogLine)tree.SelectedNode.Tag);
    }

    void SelectEntry(DialogLine line)
    {
        if(updating) return;
        updating=true;
        try {
            active=line;
            heading.Text=(line.Parent==null ? "Node "+line.Number : "Reply from node "+line.Parent.Number)
                +"    /    Text "+line.TextId+"    "+(line.Text==null?"":line.Text.Id);
            wording.Enabled=line.Text!=null;
            wording.Text=line.Text==null ? "" : line.Text.Value.Replace("\r\n","\n").Replace("\n","\r\n");
            rule.Text=line.Row.Value;
            target.Enabled=line.Parent!=null;
            target.SelectedIndex=-1;
            if(target.Enabled)
                for(int i=0;i<target.Items.Count;i++)
                    if(((KeyValuePair<uint,string>)target.Items[i]).Key==line.Number) {target.SelectedIndex=i;break;}
        } finally { updating=false; }
    }

    void GoToNode()
    {
        if(active==null || active.Parent==null || !graph.ById.ContainsKey(active.Number)) return;
        tree.SelectedNode=tree.Nodes[graph.Nodes.IndexOf(graph.ById[active.Number])];
        tree.SelectedNode.Expand();
        tree.Focus();
    }

    void FindLine()
    {
        if(graph==null) return;
        views.SelectedIndex=0;
        if(views.SelectedIndex!=0) return;
        int start=graph.Lines.IndexOf(active);
        for(int i=1;i<=graph.Lines.Count;i++) {
            var line=graph.Lines[(start+i)%graph.Lines.Count];
            string text=line.Row.Value+" "+(line.Text==null?"":line.Text.Value);
            if(text.IndexOf(find.Text,StringComparison.OrdinalIgnoreCase)<0) continue;
            tree.SelectedNode=tree.Nodes.Find(line.Row.Start.ToString(),true)[0];
            tree.SelectedNode.EnsureVisible();
            return;
        }
        status.Text="  No matches in this conversation.";
    }

    void ShowRaw()
    {
        if(active==null) return;
        search.Clear();
        views.SelectedIndex=1;
        grid.CurrentCell=grid.Rows[doc.Rows.IndexOf(active.Row)].Cells[2];
        grid.Focus();
    }

    void AddLine(bool reply)
    {
        if(active==null) return;
        using(var prompt=new Form {Text=reply?"New reply":"New node",StartPosition=FormStartPosition.CenterParent,
            ClientSize=new Size(490,155),Font=Font,FormBorderStyle=FormBorderStyle.FixedDialog,MaximizeBox=false,MinimizeBox=false}) {
            var input=new TextBox {Left=15,Top=49,Width=460};
            var ok=new Button {Text="Add",DialogResult=DialogResult.OK,Left=265,Top=100,Width=100,Height=32};
            var cancel=new Button {Text="Cancel",DialogResult=DialogResult.Cancel,Left=375,Top=100,Width=100,Height=32};
            prompt.Controls.AddRange(new Control[]{input,ok,cancel,new Label {Left=15,Top=15,Width=460,
                Text=graph.Languages.Length>1 ? "Initial text for all languages. Translate in All fields." :
                reply ? "Reply text. Choose the destination after adding." : "Node text. Link to this node from a reply."}});
            prompt.AcceptButton=ok; prompt.CancelButton=cancel;
            if(prompt.ShowDialog(this)!=DialogResult.OK) return;
            var parent=reply ? active.Parent??active : null;
            int index=reply ? graph.Lines.IndexOf(parent)+1+parent.Replies.Count : graph.Lines.Count;
            LoadGraph(graph.Append(parent,input.Text,0),index);
        }
    }

    partial void ReloadDialog()
    {
        if(views==null) return;
        updating=true;
        views.SelectedIndex=0;
        updating=false;
        try {
            var loaded=new DialogGraph(doc);
            originalIssues=loaded.Issues;
            LoadGraph(loaded,null);
        } catch(InvalidDataException ex) {
            graph=null;
            originalIssues=new List<string>();
            views.SelectedIndex=1;
            status.Text="  "+ex.Message+"  Repair the raw rows in All fields.";
        }
    }

    void ShowIssues(DialogGraph check)
    {
        MessageBox.Show(check.Issues.Count==0 ? "All reply destinations and text references exist." :
            string.Join(Environment.NewLine,check.Issues.Take(25))+(check.Issues.Count>25?"\nMore issues omitted.":""),
            "Dialog check   /   "+check.Issues.Count+" issues");
    }

    partial void CheckDialog(ref bool allow)
    {
        if(views==null) return;
        var check=new DialogGraph(doc);
        if(check.Issues.Count==0) return;
        if(check.Issues.Except(originalIssues).Any()) {
            allow=false;
            ShowIssues(check);
        } else allow=MessageBox.Show("This file already has unresolved links. Save anyway?",Text,MessageBoxButtons.YesNo)==DialogResult.Yes;
    }
}
