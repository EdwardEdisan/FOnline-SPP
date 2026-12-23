#ifndef ___PLATFORM_SPECIFIC___
#define ___PLATFORM_SPECIFIC___

//
// Operating system
// FO_WINDOWS
// FO_LINUX
// FO_MACOSX
//
// CPU
// FO_X64
//
// Compiler
// FO_GCC
// FO_MSVC
//

//
// GCC options
// Compiler
//  Directories
//   ../Source
//  Options
//   -std=gnu++0x
//   -W
//   -Wno-invalid-offsetof
//   -Wno-unused-result
// Linker
//  Directories
//   ../Lib/Linux or ../Lib/MacOSX
//

// Detect operating system
#if defined (_WIN32) || defined (_WIN64)
# define FO_WINDOWS
#elif defined (__linux__)
# define FO_LINUX
#elif defined (__APPLE__)
# define FO_MACOSX
#else
# error "Unknown operating system."
#endif

// Detect compiler
#if defined (__GNUC__)
# define FO_GCC
#elif defined (_MSC_VER) && !defined (__MWERKS__)
# define FO_MSVC
#else
# error "Unknown compiler."
#endif

// The native script bridge and extension ABI require x86-64.
#if (defined(FO_MSVC) && defined(_M_X64) && !defined(_M_ARM64EC)) || (defined(FO_GCC) && defined(__x86_64__))
# define FO_X64
#else
# error "SPP requires an x86-64 target."
#endif

// TLS
#if defined (FO_MSVC)
# define THREAD    __declspec( thread )
#elif defined (FO_GCC)
# define THREAD    __thread
#endif

// Function name
#if defined (FO_MSVC)
# define _FUNC_    __FUNCTION__
#elif defined (FO_GCC)
# define _FUNC_    __PRETTY_FUNCTION__
#endif

// Disable deprecated notification in GCC
#if defined (FO_GCC)
# undef __DEPRECATED
#endif

#endif // ___PLATFORM_SPECIFIC___ //
