#include <windows.h>
#include <cstdio>
#include <cstdlib>

int main(int argc, char** argv)
{
    if (argc != 3)
        return 2;

    // The server unloads mapper extensions before parsing client pragmas.
    for (int cycle = 0; cycle < 3; ++cycle)
    {
        HMODULE module = LoadLibraryA(argv[1]);
        if (!module || !FreeLibrary(module))
        {
            std::fprintf(stderr, "Extension load/unload failed (%lu)\n", GetLastError());
            return 1;
        }
        // Runtime input keeps the CRT calls observable in optimized builds.
        if (std::atoi(argv[2]) != 2242 || std::atof(argv[2]) != 2242.0)
            return 1;
    }
    std::puts("Mapper extension unload and CRT conversions passed");
    return 0;
}
