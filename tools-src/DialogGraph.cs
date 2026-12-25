using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Text.RegularExpressions;

// One graph entry per physical [dialog] line. Keep action, flags, demands
// and results verbatim, including script names containing '@'.
sealed class DialogLine
{
    internal Record Row, Text;
    internal DialogLine Parent;
    internal uint Number, TextId;
    internal char Marker;
    internal readonly List<DialogLine> Replies = new List<DialogLine>();
    internal string Caption {
        get {
            string body = Text == null ? "(missing text)" : Text.Value;
            return (Parent == null ? "Node " + Number : "To " + DialogGraph.Target(Number))
                + "   " + (body.Length > 78 ? body.Substring(0,75)+"..." : body);
        }
    }
}

sealed class DialogGraph
{
    internal readonly List<DialogLine> Nodes = new List<DialogLine>();
    internal readonly List<DialogLine> Lines = new List<DialogLine>();
    internal readonly List<string> Issues = new List<string>();
    internal readonly Document File;
    internal readonly string[] Languages;
    internal readonly Dictionary<uint,DialogLine> ById = new Dictionary<uint,DialogLine>();
    internal static readonly Dictionary<uint,string> Actions = new Dictionary<uint,string> {
        {0,"End"}, {65505,"Back"}, {65506,"Barter"}, {65507,"Attack"}
    };
    readonly Dictionary<string,int> sections = new Dictionary<string,int>();
    readonly HashSet<uint> usedText = new HashSet<uint>();
    readonly string source;
    static readonly Regex node = new Regex(@"^(\d+)\s+(\d+)\s+\S+\s+\d+\s*([#@&])$");
    static readonly Regex reply = new Regex(@"^(\d+)\s+(\d+)(?:\s+.*?)?\s*([#@&])$");

    internal static string Target(uint id)
    {
        return Actions.ContainsKey(id) ? Actions[id] : "node " + id;
    }

    internal DialogGraph(Document file)
    {
        if (file.Rows.Any(r=>r.Field!="Node / reply" && r.Value!=r.Original &&
            (r.Value??"").IndexOfAny(new[]{'{','}'})>=0))
            throw new InvalidDataException("Braces delimit dialog messages. Remove them from the edited text.");
        // Recalculate offsets after edits made in the table, including longer values.
        source = file.Content();
        File = file.ReparseDialog(source);
        var data = Regex.Match(source, @"(?ms)^[ \t]*\[data\](.*?)(?=^[ \t]*\[|\z)");
        var lang = Regex.Match(data.Groups[1].Value, @"(?im)^[ \t]*lang[ \t]*=[ \t]*([^\r\n;#]+)");
        if (!lang.Success) throw new InvalidDataException("Missing lang in [data].");
        Languages = Regex.Split(lang.Groups[1].Value.Trim(), @"\s+").Distinct().ToArray();
        foreach (string name in Languages) {
            var header = Regex.Match(source, @"(?m)^[ \t]*\["+Regex.Escape(name)+@"\][ \t]*\r?\n");
            if (!header.Success) throw new InvalidDataException("Missing ["+name+"] section.");
            sections.Add(name,header.Index+header.Length);
        }
        if (!Regex.IsMatch(source,@"(?m)^[ \t]*\[dialog\]\s+&\s"))
            throw new InvalidDataException("Expected & after [dialog].");
        DialogLine parent = null;
        char previous = '@';
        foreach (var row in File.Rows) {
            if (row.Id != "[dialog]") {
                uint textId;
                if (uint.TryParse(row.Field,out textId)) usedText.Add(textId);
                continue;
            }
            var m = (previous == '#' ? reply : node).Match(row.Value);
            uint number, id;
            if (previous == '&' || !m.Success || !uint.TryParse(m.Groups[1].Value,out number)
                || !uint.TryParse(m.Groups[2].Value,out id))
                throw new InvalidDataException("Invalid dialog line "+(Lines.Count+1)+": "+row.Value);
            var entry = new DialogLine {Row=row,Number=number,TextId=id,Marker=m.Groups[3].Value[0]};
            usedText.Add(id);
            if (previous == '#') {
                entry.Parent=parent;
                parent.Replies.Add(entry);
            } else {
                if (Actions.ContainsKey(number) || ById.ContainsKey(number))
                    throw new InvalidDataException("Reserved or duplicate node ID: "+number);
                ById.Add(number,entry);
                Nodes.Add(entry);
                parent=entry;
            }
            Lines.Add(entry);
            previous=entry.Marker;
        }
        if (previous != '&') throw new InvalidDataException("Expected & at the end of the last node.");
        foreach (var entry in Lines.Where(e=>e.Parent!=null))
            if (!Actions.ContainsKey(entry.Number) && !ById.ContainsKey(entry.Number))
                Issues.Add("Node "+entry.Parent.Number+", reply "+entry.TextId+": missing node "+entry.Number);
        string primary=Languages.Contains("engl") ? "engl" : Languages[0];
        foreach (var name in Languages) {
            var texts=File.Rows.Where(r=>r.Id=="["+name+"]").ToLookup(r=>r.Field);
            // FOMsg allows several variants under one ID. All remain in the table.
            foreach (var entry in Lines) {
                var matches=texts[entry.TextId.ToString()];
                if (!matches.Any()) Issues.Add(name+": missing text "+entry.TextId);
                if (name==primary) entry.Text=matches.FirstOrDefault();
            }
        }
    }

    internal void Redirect(DialogLine line,uint destination)
    {
        if (line.Parent==null || (!ById.ContainsKey(destination) && !Actions.ContainsKey(destination)))
            throw new InvalidDataException("Choose an existing node or a special action.");
        var value=line.Row.Value;
        line.Row.Value=destination+value.Substring(reply.Match(value).Groups[1].Length);
        line.Number=destination;
    }

    // A null parent appends a node. Otherwise append a reply before the next node.
    internal DialogGraph Append(DialogLine parent, string body, uint destination)
    {
        if (parent!=null && !Nodes.Contains(parent))
            throw new InvalidDataException("Select a node in this dialog.");
        if (File.Rows.Any(r=>r.Value!=r.Original)) {
            var current=new DialogGraph(File);
            return current.Append(parent==null ? null : current.ById[parent.Number],body,destination);
        }
        if (string.IsNullOrWhiteSpace(body) || body.IndexOfAny(new[]{'\r','\n','{','}'})>=0)
            throw new InvalidDataException("Enter a single line without braces.");
        if (parent!=null && !Actions.ContainsKey(destination) && !ById.ContainsKey(destination))
            throw new InvalidDataException("Unknown destination.");
        uint next=1;
        while (ById.ContainsKey(next) || Actions.ContainsKey(next) ||
            Lines.Any(l=>l.Parent!=null && l.Number==next)) next++;
        uint textId=1000;
        while (usedText.Contains(textId)) textId+=10;
        DialogLine last=parent==null ? Lines.Last() : parent.Replies.LastOrDefault() ?? parent;
        char marker=parent==null ? '@' : '#';
        string line=parent==null ? next+" "+textId+" None 0" : destination+" "+textId;
        string nl=File.Newline;
        int end=last.Row.Start+last.Row.Length-1;
        var edits=new SortedDictionary<int,string>();
        edits.Add(end,marker+nl+line+" "+last.Marker);
        foreach (int start in sections.Values) edits.Add(start,"{"+textId+"}{}{"+body+"}"+nl);
        string updated=source;
        foreach(var edit in edits.Reverse())
            updated=updated.Remove(edit.Key,edit.Key==end?1:0).Insert(edit.Key,edit.Value);
        return new DialogGraph(File.ReparseDialog(updated));
    }
}
