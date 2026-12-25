using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Windows.Forms;

sealed partial class Editor
{
    Label prototypeInfo;

    partial void SetupPrototypes()
    {
        Text="FOnline   /   Critter prototypes   /   x64";
        MinimumSize=new Size(940,500);
        var actions=new FlowLayoutPanel {Dock=DockStyle.Top,Height=46,Padding=new Padding(6),WrapContents=false};
        ActionButton(actions,"New file...",delegate { CreatePrototype(true,false); });
        ActionButton(actions,"+ Prototype",delegate { CreatePrototype(false,false); });
        ActionButton(actions,"Clone...",delegate { CreatePrototype(false,true); });
        ActionButton(actions,"Change PID...",ChangePid);
        ActionButton(actions,"Delete...",DeletePrototype);
        ActionButton(actions,"Check PIDs",delegate {
            if(doc==null) return;
            grid.EndEdit();
            var file=new PrototypeFile(doc);
            var index=new PrototypeIndex(file,doc.FileName);
            MessageBox.Show(Report(file,index),Text);
        });
        prototypeInfo=new Label {AutoSize=true,Margin=new Padding(15,8,0,0),ForeColor=Color.FromArgb(28,68,86)};
        actions.Controls.Add(prototypeInfo);
        Controls.Add(actions);
        grid.BringToFront();
        grid.CellBeginEdit+=delegate(object sender,DataGridViewCellCancelEventArgs e) {
            var row=grid.Rows[e.RowIndex].DataBoundItem as Record;
            if(row!=null && row.Field=="Pid") {
                e.Cancel=true;
                status.Text="  Use Change PID to check for conflicts before renumbering.";
            }
        };
        grid.CurrentCellChanged+=delegate {
            var r=grid.CurrentRow==null ? null : grid.CurrentRow.DataBoundItem as Record;
            prototypeInfo.Text=r==null ? "" : r.Id;
        };
    }

    partial void FilterPrototypes(List<Record> rows)
    {
        if(prototypeInfo!=null)
            status.Text="  "+doc.Rows.Count(r=>r.Field=="Pid")+" prototypes   /   "+rows.Count+
                " visible fields   /   "+(doc.Changed?"Unsaved   /   ":"")+doc.FileName;
    }

    static string Report(PrototypeFile file,PrototypeIndex index)
    {
        return file.Blocks.Count+" prototypes in this file. "+index.Scope+"\n\n"+
            (index.Errors.Count==0 ? "No conflicts found in the checked files." :
             string.Join("\n",index.Errors.Take(15)));
    }

    partial void CheckPrototypes(Document value,string path,ref bool allow)
    {
        if(prototypeInfo==null) return;
        var file=new PrototypeFile(value);
        if(path==null) return;
        var index=new PrototypeIndex(file,path);
        // An unlisted export may deliberately be a backup of a live collection.
        var required=index.Listed ? index : new PrototypeIndex(file,path,-1,true);
        if(required.Errors.Count!=0) throw new InvalidDataException(Report(file,required));
        if(!index.Listed || index.Missing.Count!=0)
            allow=MessageBox.Show(Report(file,index)+"\n\nSave this file? The editor does not change critters.lst.",
                Text,MessageBoxButtons.YesNo,MessageBoxIcon.Warning)==DialogResult.Yes;
    }

    int CurrentBlock()
    {
        var selected=grid.CurrentRow==null ? null : grid.CurrentRow.DataBoundItem as Record;
        if(selected==null) throw new InvalidOperationException("Select a prototype first.");
        return selected.Section;
    }

    int? ChoosePid(PrototypeIndex index,string title)
    {
        using(var prompt=new Form {Text=title,ClientSize=new Size(482,198),Font=Font,
            StartPosition=FormStartPosition.CenterParent,FormBorderStyle=FormBorderStyle.FixedDialog,
            MinimizeBox=false,MaximizeBox=false}) {
            int chosen=0;
            var number=new TextBox {Left=18,Top=44,Width=180,Text=index.Suggest().ToString()};
            var ok=new Button {Text="Confirm",Left=248,Top=148,Width=102,Height=33};
            var cancel=new Button {Text="Cancel",DialogResult=DialogResult.Cancel,Left=360,Top=148,Width=100,Height=33};
            ok.Click+=delegate {
                try {
                    if(!int.TryParse(number.Text,out chosen)) throw new InvalidDataException("Enter a numeric PID.");
                    index.RequireFree(chosen);
                    prompt.DialogResult=DialogResult.OK;
                }
                catch(InvalidDataException e) { MessageBox.Show(e.Message,title); number.Focus(); }
            };
            prompt.Controls.AddRange(new Control[]{number,ok,cancel,
                new Label {Text="PID (1-9999)   /   First free value suggested",Left=18,Top=15,Width=445},
                new Label {Text=index.Scope,Left=18,Top=82,Width=445,Height=58}});
            prompt.AcceptButton=ok;
            prompt.CancelButton=cancel;
            number.Select(0,number.Text.Length);
            if(prompt.ShowDialog(this)!=DialogResult.OK) return null;
            return chosen;
        }
    }

    void SelectBlock(Document updated,int block)
    {
        doc=updated;
        search.Clear();
        RefreshRows();
        var row=grid.Rows.Cast<DataGridViewRow>().FirstOrDefault(r=>((Record)r.DataBoundItem).Section==block);
        if(row==null) return;
        grid.CurrentCell=row.Cells[2];
        prototypeInfo.Text=((Record)row.DataBoundItem).Id;
        grid.FirstDisplayedScrollingRowIndex=row.Index;
        grid.Focus();
    }

    void CreatePrototype(bool newFile,bool clone)
    {
        grid.EndEdit();
        if(clone && doc==null) return;
        Document baseFile=doc;
        if(newFile || doc==null) {
            if(!MayLeave()) return;
            using(var picker=new SaveFileDialog {Title="Choose a new collection name (Save as writes it later)",
                Filter=filter,InitialDirectory=folder,AddExtension=false}) {
                if(picker.ShowDialog()!=DialogResult.OK) return;
                if(File.Exists(picker.FileName)) throw new IOException("Use Open to edit an existing collection.");
                baseFile=Document.BlankPrototypes(picker.FileName);
            }
        }
        var file=new PrototypeFile(baseFile);
        int selected=clone ? CurrentBlock() : -1;
        int? id=ChoosePid(new PrototypeIndex(file,baseFile.FileName),
            clone ? "Clone PID "+file.Blocks[selected].Pid : "New prototype");
        if(id.HasValue) SelectBlock(file.Add(id.Value,selected),file.Blocks.Count);
    }

    void ChangePid()
    {
        if(doc==null) return;
        grid.EndEdit();
        int i=CurrentBlock();
        var file=new PrototypeFile(doc);
        int? id=ChoosePid(new PrototypeIndex(file,doc.FileName,i),
            "Change PID "+file.Blocks[i].Pid+" (references are not updated)");
        if(id.HasValue) SelectBlock(file.Renumber(i,id.Value),i);
    }

    void DeletePrototype()
    {
        if(doc==null) return;
        grid.EndEdit();
        int i=CurrentBlock();
        var file=new PrototypeFile(doc);
        if(MessageBox.Show("Remove PID "+file.Blocks[i].Pid+" and all its parameters from this collection?\n"+
            "Maps and scripts are unchanged. Save as writes the change to disk.",Text,MessageBoxButtons.YesNo,
            MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)==DialogResult.Yes)
            SelectBlock(file.Delete(i),Math.Min(i,file.Blocks.Count-2));
    }
}
