using System;
using System.IO;
using System.Linq;
using System.Windows.Forms;

static class ToolsTest
{
    static void Check(bool ok,string message) { if(!ok) throw new Exception(message); }
    [STAThread]
    static int Main()
    {
        try {
            Check(Environment.Is64BitProcess,"Expected x64");
            Application.EnableVisualStyles();
            string[] names={"DialogEditor","CritterTypesCFG_Editor","CritterProtoEditor","FO2077_map_text_massive_critter_editor"};
            string[] paths={"dialogs/all_alco.fodlg","data/CritterTypes.cfg","proto/critters/2238","maps/ares_enter.fomap"};
            for(int i=0;i<names.Length;i++)
            {
                string file=Path.GetFullPath("PReloaded/Server/"+paths[i]);
                var doc=new Document(file,names[i]);
                Check(doc.Bytes().SequenceEqual(File.ReadAllBytes(file)),file);
                var r=doc.Rows.First(row => row.Field == new[]{"100","Alias","ST_STRENGTH","ST_TEAM_ID"}[i]);
                Check(!String.IsNullOrEmpty(r.Value),file);
                r.Value="876";
                string tmp=Path.Combine(Path.GetTempPath(),Guid.NewGuid().ToString("N"));
                try {
                    doc.Save(tmp);
                    var copy=new Document(tmp,names[i]);
                    Check(copy.Rows[doc.Rows.IndexOf(r)].Value=="876" && copy.Rows.Count==doc.Rows.Count,file);
                } finally { File.Delete(tmp); }
                using(var app=Utilities.Create(names[i],file)) Check(app.Controls.Count>0,names[i]);
                Console.WriteLine("{0}: {1} fields, round trip passed",names[i],doc.Rows.Count);
            }
            foreach(var name in new[]{"CleaningTool","code_generator","fonline_color_converter","fomap_5v4v_converter"})
                using(var app=Utilities.Create(name,null)) Check(app.Controls.Count>0,name);
            string map=Utilities.ConvertMap("[Header]\nVersion 5\n[Objects]\nMapObjType 0\nCritter_Dir 3\nCritter_ParamIndex ST_LEVEL\nCritter_ParamValue 7\n\nMapObjType 1\n");
            Check(map.Contains("Version              4") && map.Contains("Critter_ParamValue9  7") && map.Contains("Dir                  3") && map.Contains("MapObjType 1"),"Conversion");
            Check(Utilities.ConvertMap(map)==null,"Do not reconvert");
            Check(Utilities.Generate(new[]{"PERK"}).Contains("PERK:=linia2;"),"Code generation");
            string root=Directory.CreateDirectory(Path.Combine(Path.GetTempPath(),Guid.NewGuid().ToString("N"))).FullName;
            string src=Path.Combine(root,"test.fos");
            try {
                File.WriteAllText(src,"");
                File.WriteAllText(src+"b","");
                File.WriteAllText(src+"p","");
                File.SetLastWriteTimeUtc(src+"b",DateTime.UtcNow.AddMinutes(-1));
                Check(Utilities.Stale(root).Single()==src+"b","Cache selection");
            } finally { File.Delete(src); File.Delete(src+"b"); File.Delete(src+"p"); Directory.Delete(root); }
            Console.WriteLine("Tools x64 tests passed");
            return 0;
        } catch(Exception e){Console.Error.WriteLine(e);return 1;}
    }
}
