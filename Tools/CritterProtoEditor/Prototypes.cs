using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text.RegularExpressions;

// CritterManager loads every collection into one array indexed by PID.
sealed class PrototypeFile
{
    internal const int MaxPid=9999;
    internal sealed class Block
    {
        internal int Start, End, IdStart, IdLength, Pid;
    }
    internal readonly List<Block> Blocks=new List<Block>();
    internal readonly Document Doc;
    readonly string source;
    static readonly Regex Header=new Regex(@"(?m)^[ \t]*\[Critter proto\][ \t]*\r?$");
    static readonly Regex PidLine=new Regex(@"(?m)^[ \t]*Pid[ \t]*=[ \t]*([0-9]+)[ \t]*\r?$");
    const string Defaults=@"ST_STRENGTH=5
ST_PERCEPTION=5
ST_ENDURANCE=5
ST_CHARISMA=5
ST_INTELLECT=5
ST_AGILITY=5
ST_LUCK=5
ST_MAX_LIFE=100
ST_AGE=25
ST_BASE_CRTYPE=0
ST_OVERRIDE_CRTYPE=0";

    internal PrototypeFile(Document doc)
    {
        foreach(var r in doc.Rows.Where(r=>r.Original!=r.Value)) {
            int number;
            if(!int.TryParse(r.Value,NumberStyles.AllowLeadingSign,CultureInfo.InvariantCulture,out number))
                throw new InvalidDataException(r.Id+" / "+r.Field+" requires a signed 32-bit integer.");
        }
        source=doc.Content();
        Doc=doc;
        int bom=source.StartsWith("\uFEFF",StringComparison.Ordinal)?1:0;
        var matches=Header.Matches(source.Substring(bom));
        if(Regex.Matches(source.Substring(bom),@"(?m)^[ \t]*\[").Count!=matches.Count)
            throw new InvalidDataException("Only [Critter proto] sections are supported in a collection.");
        for(int i=0;i<matches.Count;i++) {
            int start=matches[i].Index+bom;
            int end=i+1<matches.Count ? matches[i+1].Index+bom : source.Length;
            var ids=PidLine.Matches(source.Substring(start,end-start));
            int pid;
            if(ids.Count!=1 || !int.TryParse(ids[0].Groups[1].Value,out pid))
                throw new InvalidDataException("Section "+(i+1)+" must contain one numeric Pid.");
            var digits=ids[0].Groups[1];
            Blocks.Add(new Block {Start=start,End=end,IdStart=start+digits.Index,IdLength=digits.Length,Pid=pid});
        }
        if(doc.Rows.Count(r=>r.Field=="Pid")!=Blocks.Count)
            throw new InvalidDataException("Each prototype requires exactly one Pid.");
    }

    internal Document Add(int pid,int cloneIndex)
    {
        CheckRange(pid);
        if(Blocks.Any(b=>b.Pid==pid)) throw new InvalidDataException("PID "+pid+" is already in this file.");
        string nl=Doc.Newline;
        string body;
        if(cloneIndex<0) {
            body="[Critter proto]"+nl+"Pid="+pid+nl+Defaults.Replace("\r","").Replace("\n",nl)+nl;
        } else {
            var b=Blocks[cloneIndex];
            int tail=b.IdStart+b.IdLength;
            body=source.Substring(b.Start,b.IdStart-b.Start)+pid+source.Substring(tail,b.End-tail);
        }
        string gap=source.TrimStart('\uFEFF').Length==0 || source.EndsWith(nl+nl) ? "" :
            source.EndsWith(nl) ? nl : nl+nl;
        return Doc.ReparsePrototypes(source+gap+body);
    }

    internal Document Renumber(int index,int pid)
    {
        CheckRange(pid);
        var block=Blocks[index];
        if(Blocks.Any(b=>b!=block && b.Pid==pid)) throw new InvalidDataException("Duplicate PID "+pid);
        return Doc.ReparsePrototypes(source.Remove(block.IdStart,block.IdLength).Insert(block.IdStart,pid.ToString()));
    }

    internal Document Delete(int index)
    {
        var b=Blocks[index];
        return Doc.ReparsePrototypes(source.Remove(b.Start,b.End-b.Start));
    }

    internal static void CheckRange(int pid)
    {
        if(pid<1 || pid>MaxPid) throw new InvalidDataException("PID must be between 1 and "+MaxPid+".");
    }
}

sealed class PrototypeIndex
{
    readonly Dictionary<int,string> owners=new Dictionary<int,string>();
    internal readonly List<string> Missing=new List<string>();
    internal readonly List<string> Errors=new List<string>();
    internal readonly bool Listed, HasList;

    internal PrototypeIndex(PrototypeFile current,string path,int skip=-1,bool localOnly=false)
    {
        string full=Path.GetFullPath(path);
        string folder=Path.GetDirectoryName(full);
        string list=Path.Combine(folder,"critters.lst");
        if(string.Equals(full,list,StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Select a prototype collection, not critters.lst.");
        HasList=!localOnly && File.Exists(list);
        if(HasList) {
            foreach(string line in File.ReadLines(list)) {
                string name=line.Trim();
                if(name.Length==0 || name.StartsWith("#") || name.StartsWith(";")) continue;
                string other=Path.GetFullPath(Path.Combine(folder,name));
                if(string.Equals(other,full,StringComparison.OrdinalIgnoreCase)) { Listed=true; continue; }
                if(!File.Exists(other)) { Missing.Add(name); continue; }
                var collection=new PrototypeFile(new Document(other,"CritterProtoEditor"));
                foreach(var b in collection.Blocks) Register(b.Pid,name);
            }
        }
        for(int i=0;i<current.Blocks.Count;i++)
            if(i!=skip) Register(current.Blocks[i].Pid,Path.GetFileName(full));
    }

    void Register(int id,string name)
    {
        if(id<1 || id>PrototypeFile.MaxPid) Errors.Add(name+" has invalid PID "+id);
        else if(owners.ContainsKey(id)) Errors.Add("PID "+id+" in "+name+" conflicts with "+owners[id]);
        else owners.Add(id,name);
    }

    internal void RequireFree(int id)
    {
        PrototypeFile.CheckRange(id);
        if(owners.ContainsKey(id)) throw new InvalidDataException("PID "+id+" is already used by "+owners[id]+".");
    }

    internal int Suggest()
    {
        for(int i=1;i<=PrototypeFile.MaxPid;i++) if(!owners.ContainsKey(i)) return i;
        throw new InvalidDataException("No free PIDs.");
    }

    internal string Scope {
        get {
            if(!HasList) return "No critters.lst here. Only this file was checked.";
            return (Listed ? "Checked listed collections." : "File is not listed in critters.lst.")+
                (Missing.Count>0 ? " Missing: "+string.Join(", ",Missing) : "");
        }
    }
}
