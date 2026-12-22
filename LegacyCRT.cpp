#include <cstdio>
#include <cstdint>
#include <fcntl.h>
#include <io.h>

// The bundled x86 JPEG, PNG and PortAudio objects only use __iob_func()
// + 0x40 to obtain stderr (two legacy 32-byte FILE entries).
extern "C" uintptr_t __cdecl __iob_func()
{
    static_assert(sizeof(void*) == 4, "Legacy CRT bridge is Win32 only");
    return reinterpret_cast<uintptr_t>(stderr) - 0x40;
}

// Emit the inline overload referenced by the bundled FLTK library.
int (__cdecl *LegacyWideOpen)(const wchar_t*, int, int) = &_wopen;
