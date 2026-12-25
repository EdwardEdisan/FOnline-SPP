using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Text.RegularExpressions;
using System.Windows.Forms;

// The two editors share the original PNG collection. Additional standing
// frames are read directly from the local client's ZIPs without extraction.
sealed class CritterArt : IDisposable
{
    readonly Dictionary<string,Bitmap> images=new Dictionary<string,Bitmap>(StringComparer.OrdinalIgnoreCase);
    readonly Dictionary<string,string> sources=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
    readonly string directory;
    bool loadedFrames;

    internal CritterArt(string clientData)
    {
        directory=clientData;
        using(var zip=new ZipArchive(typeof(CritterArt).Assembly.GetManifestResourceStream("Portraits.zip"))) {
            foreach(var entry in zip.Entries) {
                if(!entry.Name.EndsWith("aa.png",StringComparison.OrdinalIgnoreCase)) continue;
                string name=entry.Name.Substring(0,entry.Name.Length-6);
                using(var stream=entry.Open())
                using(var raw=new Bitmap(stream)) {
                    images.Add(name,new Bitmap(raw));
                    sources.Add(name,"Built-in PNG");
                }
            }
        }
    }

    static Color[] Palette()
    {
        using(var reader=new StreamReader(typeof(CritterArt).Assembly.GetManifestResourceStream("Palette.h"))) {
            string data=Regex.Replace(reader.ReadToEnd(),@"//[^\n]*","");
            var bytes=Regex.Matches(data,@"\d+").Cast<Match>().Select(m=>byte.Parse(m.Value)).ToArray();
            if(bytes.Length!=1024) throw new InvalidDataException("Unexpected Fallout palette size.");
            return Enumerable.Range(0,256).Select(i=>Color.FromArgb(bytes[4*i+3],bytes[4*i+2],
                bytes[4*i+1],bytes[4*i])).ToArray();
        }
    }

    // FRM offsets are big-endian, relative to the end of the 62-byte header.
    internal static Bitmap ReadFrame(Stream input,Color[] palette)
    {
        using(var reader=new BinaryReader(input)) {
            var header=reader.ReadBytes(62);
            if(header.Length!=62 || (header[8]|header[9])==0) return null;
            int offset=(header[34]<<24)|(header[35]<<16)|(header[36]<<8)|header[37];
            if(offset<0 || offset>1048576 || reader.ReadBytes(offset).Length!=offset) return null;
            var frame=reader.ReadBytes(12);
            if(frame.Length!=12) return null;
            int width=frame[0]*256+frame[1],height=frame[2]*256+frame[3];
            int size=(frame[4]<<24)|(frame[5]<<16)|(frame[6]<<8)|frame[7];
            if(width<1 || height<1 || width>1024 || height>1024 || size!=width*height) return null;
            byte[] pixels=reader.ReadBytes(size);
            if(pixels.Length!=size) return null;
            var bitmap=new Bitmap(width,height);
            for(int i=0;i<size;i++) bitmap.SetPixel(i%width,i/width,palette[pixels[i]]);
            return bitmap;
        }
    }

    void LoadFrames()
    {
        loadedFrames=true;
        var palette=Palette();
        foreach(var file in new[]{"base.zip","tdummy.zip","new_critters.zip","punk_girl_FRM_anims_wszystkie.zip"}) {
            string path=Path.Combine(directory,file);
            if(!File.Exists(path)) continue;
            try {
                using(var zip=new ZipArchive(File.OpenRead(path))) {
                    foreach(var entry in zip.Entries) {
                        string key=entry.FullName.Replace('\\','/');
                        if(!key.StartsWith("art/critters/",StringComparison.OrdinalIgnoreCase) ||
                           !key.EndsWith("aa.frm",StringComparison.OrdinalIgnoreCase)) continue;
                        string name=Path.GetFileName(key);
                        name=name.Substring(0,name.Length-6);
                        if(images.ContainsKey(name)) continue;
                        using(var stream=entry.Open()) {
                            var frame=ReadFrame(stream,palette);
                            if(frame==null) continue;
                            images.Add(name,frame);
                            sources.Add(name,"FRM / "+file);
                        }
                    }
                }
            } catch(InvalidDataException) { continue; }
            catch(IOException) { continue; }
            catch(UnauthorizedAccessException) { continue; }
        }
    }

    internal Bitmap Get(string name,out string source)
    {
        if(!string.IsNullOrEmpty(name)) {
            if(!images.ContainsKey(name) && !loadedFrames) LoadFrames();
            if(images.ContainsKey(name)) {
                source=sources[name];
                return images[name];
            }
        }
        source="Fallback / no matching frame";
        return images["reserv"];
    }

    public void Dispose()
    {
        foreach(var bitmap in images.Values) bitmap.Dispose();
    }
}

sealed class CritterCanvas : Control
{
    internal Bitmap Frame;
    internal int Zoom;
    internal CritterCanvas()
    {
        DoubleBuffered=true;
        BackColor=Color.FromArgb(29,37,45);
    }
    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        if(Frame==null || Width<1 || Height<1) return;
        int scale=Zoom==0 ? Math.Min(6,Math.Min((Width-16)/Frame.Width,(Height-22)/Frame.Height)) : Zoom;
        scale=Math.Max(1,scale);
        int w=Frame.Width*scale,h=Frame.Height*scale;
        e.Graphics.InterpolationMode=InterpolationMode.NearestNeighbor;
        e.Graphics.PixelOffsetMode=PixelOffsetMode.Half;
        e.Graphics.DrawImage(Frame,new Rectangle((Width-w)/2,(Height-h)/2,w,h),
            0,0,Frame.Width,Frame.Height,GraphicsUnit.Pixel);
    }
}

sealed partial class Editor
{
    CritterArt portraits;
    CritterCanvas canvas;
    Label portraitName,portraitSource,portraitDetails;
    CheckBox showOverride;
    Dictionary<int,string> namesByType;
    string typesPath;
    Document portraitDocument;
    ILookup<int,Record> sections;

    internal static Dictionary<int,string> TypeNames(Document types)
    {
        var result=new Dictionary<int,string>();
        foreach(var group in types.Rows.GroupBy(r=>r.Section)) {
            int number;
            if(!int.TryParse(group.First(r=>r.Field=="ID").Value,out number))
                throw new InvalidDataException("Invalid type: "+group.Key);
            string name=group.First(r=>r.Field=="Name").Value, previous;
            // The shipped config repeats 0 / hmjmps. Only ambiguous IDs lack a preview.
            if(result.TryGetValue(number,out previous) && !string.Equals(previous,name,StringComparison.OrdinalIgnoreCase))
                name=null;
            result[number]=name;
        }
        return result;
    }

    void LoadTypes(string path)
    {
        namesByType=TypeNames(new Document(path,"CritterTypesCFG_Editor"));
        typesPath=path;
    }

    partial void SetupPortrait()
    {
        MinimumSize=new Size(1030,600);
        Size=new Size(1190,725);
        var side=new TableLayoutPanel {Dock=DockStyle.Right,Width=280,ColumnCount=1,
            RowCount=7,Padding=new Padding(10),BackColor=Color.White};
        side.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));
        foreach(int h in new[]{40,0,51,45,37,38,42})
            side.RowStyles.Add(new RowStyle(h==0?SizeType.Percent:SizeType.Absolute,h==0?100:h));
        portraitName=new Label {Dock=DockStyle.Fill,TextAlign=ContentAlignment.MiddleLeft,
            Font=new Font(Font,FontStyle.Bold),Text="Select a character"};
        canvas=new CritterCanvas {Dock=DockStyle.Fill};
        portraitSource=new Label {Dock=DockStyle.Fill,TextAlign=ContentAlignment.MiddleLeft};
        portraitDetails=new Label {Dock=DockStyle.Fill};
        var zoom=new ComboBox {DropDownStyle=ComboBoxStyle.DropDownList,Dock=DockStyle.Fill};
        zoom.Items.AddRange(new object[]{"Auto zoom","1x","2x","3x","4x"});
        zoom.SelectedIndexChanged+=delegate {canvas.Zoom=zoom.SelectedIndex;canvas.Invalidate();};
        zoom.SelectedIndex=0;
        showOverride=new CheckBox {Text="Show override type",Dock=DockStyle.Fill};
        showOverride.CheckedChanged+=delegate {RefreshPortrait();};
        var choose=new Button {Text="Load CritterTypes.cfg...",Dock=DockStyle.Fill};
        choose.Click+=delegate {
            using(var picker=new OpenFileDialog {Filter="Critter types|*.cfg",FileName="CritterTypes.cfg"}) {
                if(picker.ShowDialog()!=DialogResult.OK) return;
                try { LoadTypes(picker.FileName); RefreshPortrait(); }
                catch(Exception ex) { MessageBox.Show(ex.Message,Text); }
            }
        };
        side.Controls.Add(portraitName); side.Controls.Add(canvas);
        side.Controls.Add(portraitSource); side.Controls.Add(portraitDetails); side.Controls.Add(zoom);
        if(kind=="CritterProtoEditor") {
            side.Controls.Add(showOverride); side.Controls.Add(choose);
        } else {
            side.RowStyles[5].Height=side.RowStyles[6].Height=0;
        }
        Controls.Add(side);
        grid.BringToFront();
        grid.CurrentCellChanged+=delegate {RefreshPortrait();};
        grid.CellEndEdit+=delegate {RefreshPortrait();};
        Disposed+=delegate {if(portraits!=null) portraits.Dispose();};
    }

    partial void RefreshPortrait()
    {
        if(canvas==null || canvas.IsDisposed) return;
        var row=grid.CurrentRow==null ? null : grid.CurrentRow.DataBoundItem as Record;
        if(row==null || doc==null) {
            canvas.Frame=null;canvas.Invalidate();
            portraitName.Text="Select a character";
            portraitSource.Text=portraitDetails.Text="";
            return;
        }
        if(portraitDocument!=doc) {
            sections=doc.Rows.ToLookup(r=>r.Section);
            if(portraitDocument==null || portraitDocument.FileName!=doc.FileName) {
                string root=Path.GetDirectoryName(Path.GetFullPath(doc.FileName));
                bool proto=kind=="CritterProtoEditor";
                string server=Path.GetFullPath(Path.Combine(root,proto?@"..\..":".."));
                string path=Path.Combine(server,@"data\CritterTypes.cfg");
                if(!File.Exists(path)) {
                    server=Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,@"..\..\Server"));
                    path=Path.Combine(server,@"data\CritterTypes.cfg");
                }
                if(portraits!=null) portraits.Dispose();
                portraits=new CritterArt(Path.Combine(server,@"..\Client\data"));
                namesByType=null;
                typesPath=path;
            }
            portraitDocument=doc;
        }
        var rows=sections[row.Section];
        Func<string,string> value=key=>rows.Where(r=>r.Field==key).Select(r=>r.Value).FirstOrDefault();
        string name=null,number;
        if(kind=="CritterTypesCFG_Editor") {
            number=value("ID");
            name=value("Name");
            portraitDetails.Text="Alias "+value("Alias")+"   /   Multihex "+value("Multihex");
        } else {
            string basic=value("ST_BASE_CRTYPE")??"0",over=value("ST_OVERRIDE_CRTYPE")??"0";
            int overrideId,id;
            showOverride.Enabled=int.TryParse(over,out overrideId) && overrideId>0;
            number=showOverride.Enabled && showOverride.Checked ? over : basic;
            portraitDetails.Text=row.Id+"   /   Base "+basic+"   /   Override "+over;
            if(namesByType==null && File.Exists(typesPath)) {
                try { LoadTypes(typesPath); }
                catch(IOException) { namesByType=null; }
                catch(InvalidDataException) { namesByType=null; }
                catch(UnauthorizedAccessException) { namesByType=null; }
            }
            if(namesByType!=null && int.TryParse(number,out id)) namesByType.TryGetValue(id,out name);
        }
        string source;
        canvas.Frame=portraits.Get(name,out source);
        canvas.Invalidate();
        portraitName.Text="Type "+number+"   /   "+(string.IsNullOrEmpty(name)?"Unknown":name);
        portraitSource.Text=kind=="CritterProtoEditor" && namesByType==null ?
            "Load CritterTypes.cfg to resolve types." : source+"   /   "+canvas.Frame.Width+" x "+canvas.Frame.Height;
    }
}
