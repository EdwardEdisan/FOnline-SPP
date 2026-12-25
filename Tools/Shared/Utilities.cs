using System;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Linq;
using System.Collections.Generic;
using System.Drawing;
using System.Windows.Forms;

static class Utilities
{
    static readonly string[] Keys = "ST_DIALOG_ID ST_AI_ID ST_BAG_ID ST_TEAM_ID ST_NPC_ROLE ST_REPLICATION_TIME ST_FACTION_RANK ST_FACTION_MODE ST_OVERRIDE_CRTYPE ST_LEVEL".Split(' ');

    internal static string ConvertMap(string source)
    {
        string nl=source.Contains("\r\n") ? "\r\n" : "\n";
        var lines=source.Replace("\r\n","\n").Split('\n');
        int version=Array.FindIndex(lines,s=>Regex.IsMatch(s,@"^\s*Version\s+5\s*$"));
        if(version<0) return null;
        lines[version]="Version              4";
        var result=new List<string>();
        for(int i=0;i<lines.Length;i++)
        {
            result.Add(lines[i]);
            if(!Regex.IsMatch(lines[i],@"^\s*MapObjType\s+0\s*$")) continue;
            var slots=new Dictionary<string,string>();
            while(i+1<lines.Length && !String.IsNullOrWhiteSpace(lines[i+1]) &&
                  !Regex.IsMatch(lines[i+1],@"^\s*(MapObjType|\[)"))
            {
                string line=lines[++i];
                var m=Regex.Match(line,@"^\s*Critter_ParamIndex\d*\s+(\S+)\s*$");
                if(!m.Success)
                {
                    if(line.TrimStart().StartsWith("Critter_Param")) throw new InvalidDataException("Invalid parameter at line "+(i+1));
                    result.Add(Regex.Replace(line,@"^\s*Critter_Dir\s+","Dir                  "));
                    continue;
                }
                string key=m.Groups[1].Value;
                var val=Regex.Match(++i<lines.Length ? lines[i] : "",@"^\s*Critter_ParamValue\d*\s+(-?\d+)\s*$");
                if(!val.Success || !Keys.Contains(key) || slots.ContainsKey(key))
                    throw new InvalidDataException("Unmapped, duplicate or incomplete parameter: "+key);
                slots[key]=val.Groups[1].Value;
            }
            for(int k=0;k<Keys.Length;k++)
            {
                result.Add(("Critter_ParamIndex"+k).PadRight(21)+Keys[k]);
                result.Add(("Critter_ParamValue"+k).PadRight(21)+(slots.ContainsKey(Keys[k])?slots[Keys[k]]:"0"));
            }
        }
        return String.Join(nl,result);
    }

    internal static string Generate(string[] names)
    {
        var b=new StringBuilder();
        foreach(string n in names.Select(s=>s.Trim()).Where(s=>s.Length>0))
        {
            if (!Regex.IsMatch(n,@"^[A-Za-z_]\w*$")) throw new InvalidDataException(n);
            b.AppendLine("          else").AppendLine("          if Copy(linia2,1,pozycja-1)= \""+n+"\" then")
                .AppendLine("          begin").AppendLine("            Delete(linia2,1,pozycja);")
                .AppendLine("            linia2:=Trim(linia2);").AppendLine("            "+n+":=linia2;").AppendLine("          end");
        }
        return b.ToString();
    }

    internal static IEnumerable<string> Stale(string root)
    {
        foreach(string file in Directory.EnumerateFiles(root))
        {
            var ext=Path.GetExtension(file).ToLowerInvariant();
            if(ext!=".fos" && ext!=".fomap") continue;
            foreach(string suffix in ext==".fos"?new[]{"b","p"}:new[]{"b"})
            {
                var cache=file+suffix;
                if(File.Exists(cache) && File.GetLastWriteTimeUtc(cache)<File.GetLastWriteTimeUtc(file) &&
                    (File.GetAttributes(cache)&FileAttributes.ReparsePoint)==0) yield return cache;
            }
        }
        foreach(string dir in Directory.EnumerateDirectories(root))
            if((File.GetAttributes(dir)&FileAttributes.ReparsePoint)==0)
                foreach(string f in Stale(dir)) yield return f;
    }

    static Form Batch(string name)
    {
        bool clean=name=="CleaningTool", code=name=="code_generator";
        var form=new Form {Text=clean?"SPP | Stale cache cleaner":code?"SPP | Perk code generator":"SPP | Map converter 5 to 4",
            Size=new Size(820,520),Font=new Font("Segoe UI",10)};
        var log=new TextBox {Multiline=true,ReadOnly=true,ScrollBars=ScrollBars.Both,Dock=DockStyle.Fill,WordWrap=false};
        var button=new Button {Dock=DockStyle.Top,Height=46,Text=clean?"Scan a folder for older .fosb, .fosp and .fomapb files...":
            code?"Open perk names and generate Pascal source...":"Convert version 5 maps into a new Converted folder..."};
        form.Controls.Add(log);form.Controls.Add(button);
        button.Click+=delegate {
            try {
                if(code)
                {
                    using(var open=new OpenFileDialog {FileName="combat_perks.txt",InitialDirectory=AppDomain.CurrentDomain.BaseDirectory})
                    using(var save=new SaveFileDialog {FileName="wynik.txt"})
                    {
                        if(open.ShowDialog()!=DialogResult.OK) return;
                        log.Text=Generate(File.ReadAllLines(open.FileName));
                        if(save.ShowDialog()==DialogResult.OK) File.WriteAllText(save.FileName,log.Text);
                    }
                    return;
                }
                using(var picker=new FolderBrowserDialog())
                {
                    if(picker.ShowDialog()!=DialogResult.OK) return;
                    string root=picker.SelectedPath;
                    if(clean)
                    {
                        var old=Stale(root).ToArray();
                        log.Lines=old;
                        if(old.Length==0) {log.Text="No stale files.";return;}
                        if(MessageBox.Show("Delete "+old.Length+" older cache files under "+root+"?",form.Text,
                            MessageBoxButtons.YesNo,MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)!=DialogResult.Yes) return;
                        foreach(string f in old)
                        {
                            string source=f.Substring(0,f.Length-1);
                            if(File.Exists(source) && File.GetLastWriteTimeUtc(f)<File.GetLastWriteTimeUtc(source)) File.Delete(f);
                        }
                        log.AppendText("\r\nDone.");
                    }
                    else
                    {
                        log.Clear();
                        var enc=Encoding.GetEncoding(28591);
                        foreach(string f in Directory.GetFiles(root,"*.fomap"))
                        {
                            try {
                                string text=ConvertMap(enc.GetString(File.ReadAllBytes(f)));
                                if(text==null) {log.AppendText("Skipped "+f+"\r\n");continue;}
                                string dir=Directory.CreateDirectory(Path.Combine(root,"Converted")).FullName;
                                string path=Path.Combine(dir,Path.GetFileName(f));
                                using(var stream=new FileStream(path,FileMode.CreateNew,FileAccess.Write))
                                using(var writer=new StreamWriter(stream,enc)) writer.Write(text);
                                log.AppendText("Converted "+path+"\r\n");
                            } catch(Exception e){ log.AppendText(f+"  "+e.Message+"\r\n"); }
                        }
                        log.AppendText("Done.");
                    }
                }
            } catch(Exception e){ MessageBox.Show(e.Message,form.Text); }
        };
        return form;
    }

    static Form Colors()
    {
        var form=new Form {Text="FOnline | Color converter",ClientSize=new Size(500,280),Font=new Font("Segoe UI",11)};
        var input=new TextBox {Left=20,Top=48,Width=276,Text="#FFB946"};
        var pick=new Button {Left=310,Top=44,Width=165,Height=34,Text="Choose color..."};
        var output=new TextBox {Left=20,Top=100,Width=276,Height=147,Multiline=true,ReadOnly=true};
        var swatch=new Panel {Left=310,Top=100,Width=165,Height=147};
        form.Controls.AddRange(new Control[]{new Label{Left=20,Top=15,AutoSize=true,Text="Hex #RRGGBB, #AARRGGBB, decimal or R G B [A]"},input,pick,output,swatch});
        EventHandler update=delegate {
            try {
                string t=input.Text.Trim();
                var v=Regex.Split(t,@"[\s,]+");
                int argb;
                if(t.StartsWith("#") && (t.Length==7 || t.Length==9))
                    argb=Convert.ToInt32((t.Length==7?"FF":"")+t.Substring(1),16);
                else if(v.Length==3 || v.Length==4)
                    argb=Color.FromArgb(v.Length==4?Byte.Parse(v[3]):255,Byte.Parse(v[0]),Byte.Parse(v[1]),Byte.Parse(v[2])).ToArgb();
                else { long n=Int64.Parse(t); if(n<Int32.MinValue || n>UInt32.MaxValue)throw new FormatException();argb=(int)n; }
                var c=Color.FromArgb(argb);
                swatch.BackColor=Color.FromArgb(c.R,c.G,c.B);
                output.Text=String.Format("RGBA    {0} {1} {2} {3}\r\nARGB    #{4:X8}\r\nRGB      #{5:X6}\r\nRGB int  {5}\r\nSigned   {4}\r\nUInt32    {6}",c.R,c.G,c.B,c.A,argb,argb&0xffffff,(uint)argb);
            } catch {output.Text="Enter a valid color.";swatch.BackColor=SystemColors.Control;}
        };
        pick.Click+=delegate {using(var d=new ColorDialog {Color=swatch.BackColor,FullOpen=true}) if(d.ShowDialog()==DialogResult.OK)input.Text="#"+d.Color.ToArgb().ToString("X8");};
        input.TextChanged+=update; update(null,null); return form;
    }

    internal static Form Create(string name,string path)
    {
        switch(name)
        {
            case "fonline_color_converter": return Colors();
            case "CleaningTool": case "code_generator": case "fomap_5v4v_converter": return Batch(name);
            default: return new Editor(name,path);
        }
    }

    [STAThread]
    static int Main(string[] args)
    {
        Application.EnableVisualStyles();
        try {
            var name=Path.GetFileNameWithoutExtension(Application.ExecutablePath);
            Application.Run(Create(name,args.Length>0?Path.GetFullPath(args[0]):null));
            return 0;
        } catch(Exception e) { MessageBox.Show(e.Message); return 1; }
    }
}
