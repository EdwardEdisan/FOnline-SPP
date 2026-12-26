using System;
using System.IO;

// Installed tools live in Tools/<category>/<program> or Tools/<program>. FOConfig can also run from Client.
internal static class GamePaths
{
    private static string Installation(string folder)
    {
        DirectoryInfo parent = new DirectoryInfo(folder).Parent;
        if (parent.Parent != null && String.Equals(parent.Parent.Name, "Tools", StringComparison.OrdinalIgnoreCase))
            return parent.Parent.Parent.FullName;
        return parent.Parent.FullName;
    }

    internal static string Server(string toolFolder)
    {
        return Path.Combine(Installation(toolFolder), "Server");
    }

    internal static string ClientConfig(string folder)
    {
        if (File.Exists(Path.Combine(folder, "Engine.cfg"))) return folder;
        return Path.Combine(Installation(folder), "Client");
    }

    internal static string EditorFolder(string kind)
    {
        string relative = kind == "DialogEditor" ? "dialogs" :
            kind == "CritterTypesCFG_Editor" ? "data" :
            kind == "CritterProtoEditor" ? @"proto\critters" : "maps";
        return Path.Combine(Server(AppDomain.CurrentDomain.BaseDirectory), relative);
    }

    internal static string ClientAssets(string server)
    {
        if (String.Equals(Path.GetFileName(server), "Content", StringComparison.OrdinalIgnoreCase))
            return Path.Combine(server, "assets");
        return Path.GetFullPath(Path.Combine(server, @"..\Client\data"));
    }

    internal static string PortraitServer(string document, bool prototype)
    {
        // Prefer the selected document's tree when editing a different installation.
        string folder = Path.GetDirectoryName(Path.GetFullPath(document));
        string candidate = Path.GetFullPath(Path.Combine(folder, prototype ? @"..\.." : ".."));
        return File.Exists(Path.Combine(candidate, @"data\CritterTypes.cfg"))
            ? candidate : Server(AppDomain.CurrentDomain.BaseDirectory);
    }
}
