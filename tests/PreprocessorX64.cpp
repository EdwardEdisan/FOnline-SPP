#include <algorithm>
#include <preprocessor.h>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

static bool Check(const fs::path& dir)
{
    if (!std::ofstream(dir / "empty.fos") ||
        !(std::ofstream(dir / "defs.fos") << "#define VALUE 42\nint included = VALUE;\n") ||
        !(std::ofstream(dir / "main.fos") <<
          "#include \"empty.fos\"\n#include \"defs.fos\"\n#ifdef SERVER\n"
          "#pragma test \"hello world\"\nint result = VALUE;\n#endif\n"))
        return false;

    Preprocessor pp;
    Preprocessor::StringOutStream out, errors;
    pp.Define("SERVER 1");
    const auto main = (dir / "main.fos").string();
    if (pp.Preprocess(main, out, &errors) || out.String.find("int included=42;") == std::string::npos ||
        out.String.find("int result=42;") == std::string::npos ||
        pp.GetFileDependencies() != std::vector<std::string>{"empty.fos", "defs.fos"} ||
        pp.GetParsedPragmas() != std::vector<std::string>{"test", "hello world"})
    {
        std::cerr << errors.String << out.String;
        return false;
    }
    const auto line = [&](const char* token) {
        const auto pos = out.String.find(token);
        return static_cast<unsigned>(std::count(out.String.begin(), out.String.begin() + pos, '\n'));
    };
    if (fs::path(pp.ResolveOriginalFile(line("int included"))).filename() != "defs.fos" ||
        pp.ResolveOriginalFile(line("int result")) != "main.fos" ||
        pp.ResolveOriginalLine(line("int result")) != 4)
    {
        std::cerr << "Incorrect include line mapping\n";
        return false;
    }
    pp.Undef("SERVER");
    out.String.clear();
    if (pp.Preprocess(main, out) || out.String.find("result") != std::string::npos ||
        !pp.GetParsedPragmas().empty())
        return false;
    out.String.clear();
    if (pp.Preprocess((dir / "missing.fos").string(), out, &errors) == 0 ||
        errors.String.empty() || pp.ResolveOriginalFile(0) != "ERROR" ||
        pp.ResolveOriginalLine(0) != 0 || !pp.GetFileDependencies().empty())
        return false;
    return pp.Preprocess((dir / "empty.fos").string(), out) == 0 &&
           out.String.empty() && pp.ResolveOriginalFile(0) == "empty.fos";
}

int main()
{
    const auto dir = fs::current_path() / "preprocessor-test";
    if (!fs::create_directory(dir))
        return 2;
    const bool ok = Check(dir);
    for (const auto* name : {"main.fos", "defs.fos", "empty.fos"})
        fs::remove(dir / name);
    fs::remove(dir);
    std::cout << "Preprocessor 0.7 tests " << (ok ? "passed" : "failed") << '\n';
    return ok ? 0 : 1;
}
