using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Windows.Forms;

static class ToolsTest
{
    static void Check(bool ok,string message) { if(!ok) throw new Exception(message); }
    static void Reject(Action action,string label)
    {
        try { action(); } catch(InvalidDataException) { return; }
        throw new Exception("Expected rejection: "+label);
    }

    static void PrototypeTests()
    {
        const string root="Content/proto/critters";
        const string kind="CritterProtoEditor";
        int files=0,records=0;
        foreach(var name in File.ReadAllLines(root+"/critters.lst")) {
            string path=Path.Combine(root,name.Trim());
            if(!File.Exists(path)) continue;
            var collection=new PrototypeFile(new Document(path,kind));
            Check(collection.Doc.Bytes().SequenceEqual(File.ReadAllBytes(path)),path);
            files++;
            records+=collection.Blocks.Count;
        }
        var real=new PrototypeFile(new Document(root+"/2238",kind));
        var index=new PrototypeIndex(real,real.Doc.FileName);
        Check(files>0 && records>0 && index.Listed && index.Errors.Count==0,"Prototype catalog");
        Console.WriteLine("Prototype catalog: {0} collections, {1} records. {2}",files,records,index.Scope);
        string dir=Directory.CreateDirectory(Path.Combine(Path.GetTempPath(),Guid.NewGuid().ToString("N"))).FullName;
        string first=Path.Combine(dir,"a"),second=Path.Combine(dir,"b"),list=Path.Combine(dir,"critters.lst");
        try {
            File.WriteAllText(list,"a\nb\nmissing\n");
            File.WriteAllText(second,"[Critter proto]\nPid=9\n");
            var blank=Document.BlankPrototypes(first);
            var one=new PrototypeFile(new PrototypeFile(blank).Add(1,-1));
            Check(one.Doc.Changed && !File.Exists(first),"New collection stays in memory");
            var catalog=new PrototypeIndex(one,first);
            Check(catalog.Suggest()==2 && catalog.Missing.Single()=="missing","PID suggestion and missing file");
            Reject(()=>catalog.RequireFree(9),"different collection");
            Reject(()=>one.Add(1,0),"same file");
            Reject(()=>one.Add(0,0),"PID zero");
            Reject(()=>one.Renumber(0,10000),"PID limit");
            Check(new PrototypeFile(one.Delete(0)).Blocks.Count==0,"Remove last prototype");
            one.Doc.Rows.First(r=>r.Field=="ST_STRENGTH").Value="10";
            var pair=new PrototypeFile(new PrototypeFile(one.Doc).Add(9999,0));
            Check(pair.Doc.Rows.Count(r=>r.Field=="ST_STRENGTH" && r.Value=="10")==2,"Clone pending edits");
            Reject(()=>pair.Renumber(1,1),"renumber collision");
            var changed=new PrototypeFile(pair.Renumber(1,3));
            changed.Doc.Save(first);
            var reopened=new PrototypeFile(new Document(first,kind));
            Check(reopened.Blocks.Select(b=>b.Pid).SequenceEqual(new[]{1,3}),"Write and reopen");
            File.AppendAllText(second,"[Critter proto]\nPid=3\n");
            Check(new PrototypeIndex(reopened,first).Errors.Count==1,"Recheck external changes");
            var remaining=reopened.Delete(0);
            Check(new PrototypeFile(remaining).Blocks.Single().Pid==3,"Delete only selected block");
            File.AppendAllText(first,"\n");
            bool conflict=false;
            try { remaining.Save(first); } catch(IOException) { conflict=true; }
            Check(conflict,"Concurrent edit");
            File.WriteAllText(first,"; header\r\n[Critter proto]\r\nPid = 17\r\nST_LEVEL=1\r\n\r\n[Critter proto]\r\nPid=33");
            var original=new PrototypeFile(new Document(first,kind));
            var copy=new PrototypeFile(original.Add(99,0));
            Check(copy.Doc.Content().StartsWith(File.ReadAllText(first)+"\r\n\r\n[Critter proto]\r\nPid = 99\r\n"),"Preserve layout");
            Check(original.Delete(0).Content()=="; header\r\n[Critter proto]\r\nPid=33","Keep header and next record");
        } finally { File.Delete(first); File.Delete(second); File.Delete(list); Directory.Delete(dir); }
    }
    static void PortraitTests()
    {
        var types=new Document("Content/data/CritterTypes.cfg","CritterTypesCFG_Editor");
        var names=Editor.TypeNames(types);
        Check(names[0]=="hmjmps","Repeated type zero");
        using(var art=new CritterArt(GamePaths.ClientAssets(Path.GetFullPath("Content")))) {
            string source;
            Check(art.Get("HMJMPS",out source).Width>0 && source=="Built-in PNG","PNG preview");
            Check(art.Get("harrob",out source).Height>0 && source.StartsWith("FRM"),"FRM preview");
            Check(art.Get("missing_sprite",out source)!=null && source.StartsWith("Fallback"),"Missing preview");
            Check(CritterArt.ReadFrame(new MemoryStream(new byte[1]),new System.Drawing.Color[256])==null,"Short FRM");
            foreach(var group in types.Rows.Where(r=>r.Field=="Name").GroupBy(r=>{
                string label;
                art.Get(r.Value,out label);
                return label;
            })) Console.WriteLine(group.Key+" "+group.Count());
            const string root="Content/proto/critters/";
            int total=0,matched=0;
            foreach(string line in File.ReadAllLines(root+"critters.lst")) {
                string path=root+line.Trim();
                if(!File.Exists(path)) continue;
                foreach(var section in new Document(path,"CritterProtoEditor").Rows.GroupBy(r=>r.Section)) {
                    total++;
                    string name;
                    int id;
                    if(!int.TryParse(section.Where(r=>r.Field=="ST_BASE_CRTYPE").Select(r=>r.Value).FirstOrDefault()??"0",out id)
                        || !names.TryGetValue(id,out name)) continue;
                    art.Get(name,out source);
                    if(!source.StartsWith("Fallback")) matched++;
                }
            }
            Check(matched>0,"Prototype previews");
            Console.WriteLine("Prototype previews "+matched+"/"+total);
        }
    }

    static void NpcTests()
    {
        const string kind="FO2077_map_text_massive_critter_editor";
        const string path="Content/maps/ares_enter.fomap";
        var map=new Document(path,kind);
        var selected=new HashSet<string>(NpcBatch.Ids(map).Where(r=>NpcBatch.Pid(r)==9).Select(r=>r.Id));
        var plan=new NpcBatch(map,9,new Dictionary<string,string>{{"Dir","2"},{"ST_TEAM_ID","7777"}});
        Check(plan.Matched==14 && plan.Modified==14 && plan.Changes.Count==28,"NPC group count");
        Check(!map.Changed && map.Bytes().SequenceEqual(File.ReadAllBytes(path)),"Non-destructive preview");
        string tmp=Path.Combine(Path.GetTempPath(),Guid.NewGuid().ToString("N")+".fomap");
        try {
            plan.Result.Save(tmp);
            var copy=new Document(tmp,kind);
            Check(copy.Rows.Count==map.Rows.Count,"Preserve NPC fields");
            for(int i=0;i<map.Rows.Count;i++) {
                var row=map.Rows[i];
                string expected=row.Value;
                if(selected.Contains(row.Id) && row.Field=="Dir") expected="2";
                if(selected.Contains(row.Id) && row.Field=="ST_TEAM_ID") expected="7777";
                Check(copy.Rows[i].Value==expected && copy.Rows[i].Field==row.Field,"Only selected fields change");
            }
            string other="MapObjType 1\nProtoId 9\nDir 1\nMapObjType 0\nProtoId 90\nDir 1\n";
            string header="[Objects]\nMapObjType 0\nProtoId 9\n";
            string tail="Critter_ParamIndex1 ST_LEVEL\nCritter_ParamIndex2 ST_TEAM_ID\n"+
                        "Critter_ParamValue1 17\nCritter_ParamValue2 20\n"+other;
            var mixed=map.ReparseMap(header+tail);
            mixed.Rows.Single(r=>r.Field=="ST_TEAM_ID").Value="12345";
            var updates=new Dictionary<string,string>{{"Dir","0"},{"ST_LEVEL","22"},{"ProtoId","21"}};
            var batch=new NpcBatch(mixed,9,updates);
            Check(batch.Matched==1 && batch.Changes.Count==3,"Exact PID and missing direction");
            Check(batch.Result.Content()==header.Replace("ProtoId 9","ProtoId 21")+"Dir".PadRight(21)+"0\n"+
                tail.Replace("Value1 17","Value1 22").Replace("Value2 20","Value2 12345"),"Preserve unrelated bytes");
            Check(new NpcBatch(mixed,9,new Dictionary<string,string>{{"ST_LEVEL","17"}}).Changes.Count==0,"No-op");
            Reject(()=>new NpcBatch(mixed,9,new Dictionary<string,string>{{"ProtoId","10000"}}),"Bad NPC PID");
            Reject(()=>new NpcBatch(mixed,9,new Dictionary<string,string>{{"Dir","6"}}),"Bad direction");
            Reject(()=>new NpcBatch(mixed,9,new Dictionary<string,string>{{"FuncName","a\nb"}}),"Bad function");
            Reject(()=>new NpcBatch(mixed,9,new Dictionary<string,string>{{"UID","12"}}),"No mass UID edit");
            Reject(()=>new NpcBatch(map.ReparseMap(header+tail+header),9,updates),"Missing slot");
            Console.WriteLine("NPC preview: {0} NPCs, {1} field changes, verified after save",plan.Modified,plan.Changes.Count);
        } finally { File.Delete(tmp); }
    }

    static void DialogTests()
    {
        const string root="Content/dialogs";
        int count=0, warnings=0;
        foreach(string file in Directory.GetFiles(root,"*.fodlg")) {
            var g=new DialogGraph(new Document(file,"DialogEditor"));
            Check(g.File.Bytes().SequenceEqual(File.ReadAllBytes(file)),file);
            if(g.Issues.Count>0) warnings++;
            count++;
        }
        Check(count>0,"Missing dialog corpus");
        Console.WriteLine("Dialog graphs: {0} files, {1} with existing warnings",count,warnings);
        var graph=new DialogGraph(new Document(root+"/intro_vaultexit.fodlg","DialogEditor"));
        var scripted=graph.ById[2].Replies.Single();
        string script=scripted.Row.Value.Substring(1);
        graph.Redirect(scripted,65505);
        scripted.Text.Value="Changed before adding a node";
        graph=graph.Append(null,"A new branch",0);
        uint nodeId=graph.Nodes.Last().Number;
        Check(graph.ById[2].Replies.Single().Row.Value=="65505"+script,"Preserve script and destination");
        Check(graph.ById[2].Replies.Single().Text.Value=="Changed before adding a node","Retain edits");
        graph=graph.Append(graph.ById[nodeId],"Loop",nodeId);
        graph=graph.Append(graph.ById[4],"Continue",nodeId);
        graph=graph.Append(graph.ById[nodeId],"Exit",0);
        Check(graph.ById[4].Replies.Last().Number==nodeId && graph.ById[nodeId].Replies.Count==2,"Branch links");
        Check(graph.Lines.Last().Marker=='&' && graph.Issues.Count==0,"End marker and both languages");
        string tmp=Path.GetTempFileName();
        File.Delete(tmp);
        try {
            graph.File.Save(tmp);
            var saved=new DialogGraph(new Document(tmp,"DialogEditor"));
            Check(saved.Issues.Count==0 && saved.ById[nodeId].Replies.First().Number==nodeId,"Reopen cycle");
            Check(saved.File.Rows.Count(r=>r.Value=="A new branch")==2,"Translated sections");
            saved.ById[nodeId].Replies.First().Row.Value="999999 999999 #";
            var broken=new DialogGraph(saved.File);
            Check(broken.Issues.Any(i=>i.Contains("missing node")) &&
                  broken.Issues.Any(i=>i.Contains("missing text")),"Broken link and text ID");
        } finally { File.Delete(tmp); }
        var multi=new DialogGraph(new Document(root+"/all_mr_handy.fodlg","DialogEditor"));
        Check(multi.Lines.Any(l=>l.TextId==15000 && l.Text.Value.Contains("@lex itemdis@")),"Multiline dialog");
        var duplicate=new Document(root+"/all_alco.fodlg","DialogEditor");
        duplicate.Rows.Last(r=>r.Id=="[dialog]").Value="1 2000 None 0 &";
        bool rejected=false;
        try { new DialogGraph(duplicate); }
        catch(InvalidDataException) { rejected=true; }
        Check(rejected,"Reject duplicate nodes");
    }
    // Export editor changes only to a new test tree, never into the source data.
    static void ExportContent(string output)
    {
        if (Directory.Exists(output)) throw new IOException("Expected a new fixture directory");
        foreach (var dir in new[]{"dialogs","maps","proto/critters"})
            Directory.CreateDirectory(Path.Combine(output,dir));
        var dialog = new DialogGraph(new Document("Content/dialogs/intro_vaultexit.fodlg","DialogEditor"));
        var dialogPath = Path.Combine(output,"dialogs/intro_vaultexit.fodlg");
        dialog.ById[4].Text.Value = "SPP staging test";
        dialog.File.Save(dialogPath);
        var reopened = new DialogGraph(new Document(dialogPath,"DialogEditor"));
        Check(reopened.ById[4].Text.Value == "SPP staging test", "Reopen intro dialogue");
        var map = new Document("Content/maps/ares_enter.fomap","FO2077_map_text_massive_critter_editor");
        var edit = new NpcBatch(map,9,new Dictionary<string,string>{{"Dir","2"}});
        Check(edit.Modified>0,"Missing test NPCs");
        edit.Result.Save(Path.Combine(output,"maps/ares_enter.fomap"));
        var proto = new Document("Content/proto/critters/2238","CritterProtoEditor");
        var strength = proto.Rows.First(r=>r.Field=="ST_STRENGTH");
        strength.Value = strength.Value=="6" ? "5" : "6";
        var protoPath = Path.Combine(output,"proto/critters/2238");
        proto.Save(protoPath);
        var saved = new Document(protoPath,"CritterProtoEditor");
        Check(saved.Rows.First(r=>r.Field=="Pid").Value=="266" &&
              saved.Rows.First(r=>r.Field=="ST_STRENGTH").Value==strength.Value, "Reopen NPC 266");
    }

    [STAThread]
    static int Main(string[] args)
    {
        try {
            Check(Environment.Is64BitProcess,"Expected x64");
            Application.EnableVisualStyles();
            if (args.Length==2 && args[0]=="--export-content") {
                ExportContent(args[1]);
                return 0;
            }
            string server = Path.GetFullPath("Content");
            Check(GamePaths.Server(Path.GetFullPath("Game/Tools/Editors/DialogEditor")) == Path.GetFullPath("Game/Server"), "Grouped editor path");
            Check(GamePaths.Server(Path.GetFullPath("Game/Tools/DialogEditor")) == Path.GetFullPath("Game/Server"), "Installed server path");
            Check(GamePaths.PortraitServer("Content/proto/critters/2238",true) == server, "Prototype tree");
            Check(GamePaths.PortraitServer("Content/data/CritterTypes.cfg",false) == server, "Critter types tree");
            Check(GamePaths.ClientAssets(server) == Path.GetFullPath("Content/assets"), "Source assets");
            string installed = GamePaths.PortraitServer("Game/Server/proto/critters/2238",true);
            Check(installed == Path.GetFullPath("Game/Server") && GamePaths.ClientAssets(installed) == Path.GetFullPath("Game/Client/data"), "Installed portraits");
            DialogTests();
            PrototypeTests();
            NpcTests();
            PortraitTests();
            string[] names={"DialogEditor","CritterTypesCFG_Editor","CritterProtoEditor","FO2077_map_text_massive_critter_editor"};
            string[] paths={"dialogs/all_alco.fodlg","data/CritterTypes.cfg","proto/critters/2238","maps/ares_enter.fomap"};
            for(int i=0;i<names.Length;i++)
            {
                string file=Path.GetFullPath(Path.Combine("Content", paths[i]));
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
