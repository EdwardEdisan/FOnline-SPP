using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;

sealed class NpcChange
{
    public string NPC { get; set; }
    public string Hex { get; set; }
    public string Field { get; set; }
    public string Before { get; set; }
    public string After { get; set; }
}

// A plan is calculated against one immutable map snapshot. No live rows are
// modified until the preview has been accepted.
sealed class NpcBatch
{
    internal static readonly string[] Standard={
        "ProtoId","Dir","ScriptName","FuncName","Critter_Cond","Critter_Anim1","Critter_Anim2"
    };
    internal readonly List<NpcChange> Changes=new List<NpcChange>();
    internal readonly Document Result;
    internal readonly int Matched;
    internal readonly int Modified;
    internal readonly string Original;

    internal static int Pid(Record row)
    {
        int value;
        if(!int.TryParse(row.Value,out value) || value<1 || value>9999)
            throw new InvalidDataException(row.Id+" has an invalid ProtoId.");
        return value;
    }

    internal static IEnumerable<Record> Ids(Document doc)
    {
        return doc.Rows.Where(r=>!r.Parameter && r.Field=="ProtoId");
    }

    internal static string[] Fields(Document doc,int pid)
    {
        var ids=new HashSet<string>(Ids(doc).Where(r=>Pid(r)==pid).Select(r=>r.Id));
        var parameters=doc.Rows.Where(r=>ids.Contains(r.Id) && r.Parameter &&
            !r.Field.StartsWith("Critter_ParamValue",StringComparison.Ordinal))
            .Select(r=>r.Field).Distinct().OrderBy(s=>s);
        return Standard.Concat(parameters).Distinct().ToArray();
    }

    static string Validate(string key,string raw)
    {
        string value=(raw??"").Trim();
        if(key=="ScriptName" || key=="FuncName") {
            if(!Regex.IsMatch(value,@"\A[A-Za-z_][A-Za-z_0-9]{0,24}\z"))
                throw new InvalidDataException(key+" requires an identifier of up to 25 characters.");
            return value;
        }
        int n;
        if(!int.TryParse(value,NumberStyles.AllowLeadingSign,CultureInfo.InvariantCulture,out n))
            throw new InvalidDataException(key+" requires a 32-bit integer.");
        if(key=="ProtoId" && (n<1 || n>9999)) throw new InvalidDataException("ProtoId range: 1 to 9999.");
        if(key=="Dir" && (n<0 || n>5)) throw new InvalidDataException("Direction range: 0 to 5.");
        if(key=="Critter_Cond" && (n<1 || n>3)) throw new InvalidDataException("Condition range: 1 to 3.");
        if(key.StartsWith("Critter_Anim",StringComparison.Ordinal) && n<0)
            throw new InvalidDataException("Animation IDs cannot be negative.");
        return n.ToString(CultureInfo.InvariantCulture);
    }

    static string Value(IGrouping<string,Record> group,string key)
    {
        var row=group.FirstOrDefault(r=>!r.Parameter && r.Field==key);
        return row==null ? "?" : row.Value;
    }

    internal NpcBatch(Document current,int pid,IDictionary<string,string> edits)
    {
        if(edits.Count==0) throw new InvalidDataException("Enter at least one new value.");
        Original=current.Content();
        var snapshot=current.ReparseMap(Original);
        var fields=Fields(snapshot,pid);
        var updates=new Dictionary<string,string>();
        foreach(var edit in edits) {
            if(!fields.Contains(edit.Key)) throw new InvalidDataException("Unsupported field: "+edit.Key);
            updates.Add(edit.Key,Validate(edit.Key,edit.Value));
        }
        var replacements=new Dictionary<Record,string>();
        foreach(var group in snapshot.Rows.GroupBy(r=>r.Id)) {
            var ids=group.Where(r=>r.Field=="ProtoId" && !r.Parameter).ToList();
            if(ids.Count!=1) throw new InvalidDataException(group.Key+" requires one ProtoId.");
            var id=ids[0];
            if(Pid(id)!=pid) continue;
            Matched++;
            int before=Changes.Count;
            string suffix="";
            foreach(var update in updates) {
                string key=update.Key;
                var rows=group.Where(r=>r.Field==key).ToList();
                if(rows.Count>1) throw new InvalidDataException(group.Key+" has duplicate "+key+" fields.");
                var row=rows.SingleOrDefault();
                if(row!=null && row.Value==update.Value) continue;
                if(row==null) {
                    if(!Standard.Contains(key))
                        throw new InvalidDataException(group.Key+" lacks "+key+". No changes applied.");
                    suffix+=snapshot.Newline+key.PadRight(21)+update.Value;
                } else replacements.Add(row,update.Value);
                Changes.Add(new NpcChange { NPC=group.Key,Hex=Value(group,"MapX")+", "+Value(group,"MapY"),
                    Field=key,Before=row==null?"(absent)":row.Value,After=update.Value });
            }
            if(before!=Changes.Count) Modified++;
            if(suffix.Length>0) replacements[id]=(replacements.ContainsKey(id)?replacements[id]:id.Value)+suffix;
        }
        if(Matched==0) throw new InvalidDataException("No NPCs match ProtoId "+pid+".");
        var output=new StringBuilder();
        int pos=0;
        foreach(var row in snapshot.Rows.Where(replacements.ContainsKey)) {
            output.Append(Original,pos,row.Start-pos);
            output.Append(replacements[row]);
            pos=row.Start+row.Length;
        }
        output.Append(Original,pos,Original.Length-pos);
        Result=current.ReparseMap(output.ToString());
    }
}
