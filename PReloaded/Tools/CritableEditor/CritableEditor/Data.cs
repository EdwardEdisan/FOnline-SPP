using System;
using System.Collections.Generic;
using System.Text;
using System.IO;
using System.Globalization;
using System.Text.RegularExpressions;

namespace CritableEditor
{
    public static partial class Data
    {
        public static void Init()
        {
            Data.loadIni();
            Data.loadText();
        }

        // Keep the original byte offsets, including comments and non-ASCII text.
        private static readonly Encoding SourceEncoding = Encoding.GetEncoding(28591);
        private static string source;
        private static int bodyOffset;
        private static MatchCollection values;
        private static int[] original;

        public static void LoadTable()
        {
            string text = SourceEncoding.GetString(File.ReadAllBytes(FileInput));
            string code = Regex.Replace(text, @"//[^\r\n]*|/\*[\s\S]*?\*/",
                m => new string(' ', m.Length));
            Match array = Regex.Match(code, @"\bCriticalTable\s*=\s*\{(?<body>[^{}]*)\}\s*;");
            if (!array.Success)
                throw new InvalidDataException("CriticalTable array not found.");

            Group body = array.Groups["body"];
            const string number = @"(?:0[xX][0-9a-fA-F]+|-?[0-9]+)";
            if (!Regex.IsMatch(body.Value, @"^\s*" + number + @"(?:\s*,\s*" + number + @")*\s*,?\s*$"))
                throw new InvalidDataException("Invalid CriticalTable entry.");
            MatchCollection entries = Regex.Matches(body.Value, number);
            if (entries.Count != Table.Length)
                throw new InvalidDataException("Expected " + Table.Length + " CriticalTable values, got " + entries.Count);

            int[] parsed = new int[entries.Count];
            for (int i = 0; i < parsed.Length; i++)
            {
                string token = entries[i].Value;
                parsed[i] = token.StartsWith("0x", StringComparison.OrdinalIgnoreCase)
                    ? Convert.ToInt32(token, 16) : int.Parse(token, CultureInfo.InvariantCulture);
                if (i % 7 == 2)
                {
                    // The UI reserves index zero for "None" (stored as -1).
                    if (parsed[i] < -1 || parsed[i] >= StatNames.Length - 1)
                        throw new InvalidDataException("Unknown stat at entry " + i);
                    parsed[i]++;
                }
            }

            source = text;
            bodyOffset = body.Index;
            values = entries;
            original = parsed;
            Table = (int[])parsed.Clone();
            Inited = true;
        }

        public static void SaveTable()
        {
            if (!Inited || source == null)
                throw new InvalidOperationException("Load a critical table before saving.");
            StringBuilder output = new StringBuilder(source);
            for (int i = Table.Length - 1; i >= 0; i--)
            {
                if (Table[i] == original[i]) continue;
                int value = i % 7 == 2 ? Table[i] - 1 : Table[i];
                string token = i % 7 == 1 || i % 7 == 4
                    ? "0x" + value.ToString("X8") : value.ToString(CultureInfo.InvariantCulture);
                int offset = bodyOffset + values[i].Index;
                output.Remove(offset, values[i].Length).Insert(offset, token);
            }
            File.WriteAllBytes(FileOutput, SourceEncoding.GetBytes(output.ToString()));
        }

        public static bool HasKey(int key)
        {
            return Dict.ContainsKey(key);
        }

        public static String GetKey(int key)
        {
            return Dict[key];
        }

        public static void SetFlag(int index, int flag, bool set)
        {
            if(set)
                Data.Table[index] |= flag;
            else
                Data.Table[index] &= ~flag;
        }

        private static string getCombatString(int num)
        {
            if(!Dict.ContainsKey(num))
                return "?";
            return Dict[num];
        }

        private static string getStatName(int num)
        {
            if(num == 0) return "-";
            return StatNames[num].ToString();
        }

        private static void loadIni()
        {
            StreamReader file;
            file = File.OpenText(".\\CritableEditor.ini");
            FileInput = file.ReadLine();
            FileOutput = file.ReadLine();
            FOCombat = file.ReadLine();
            FileHTML = file.ReadLine();
            FileHTML_Men = file.ReadLine();
            file.Close();
        }

        public static void loadText()
        {
            Dict = new Dictionary<int, string>();
            StreamReader file;
            file = File.OpenText(FOCombat);
            string s;
            s = file.ReadLine();

            while(!file.EndOfStream)
            {
                if((s.Length > 0) && (s[0] == '{'))
                {
                    int i = 0;
                    while(s[i] != '}') i++;
                    int number = int.Parse(s.Substring(1, i - 1));
                    string rest = s.Substring(i + 4, s.Length - 5 - i);
                    if(!Dict.ContainsKey(number))
                        Dict.Add(number, rest);
                }
                s = file.ReadLine();
            }
            file.Close();
        }

    }
}
