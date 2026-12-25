#ifndef ___EXCEPTION___
#define ___EXCEPTION___

// Uncomment for use minidumps (dmp) instead readable dumps (txt)
// #define EXCEPTION_MINIDUMP

enum class DiagnosticPhase { Startup, Initialization, Running, Shutdown };
void SetDiagnosticPhase( DiagnosticPhase phase );
void FormatDiagnostic( char (&line)[512], const char* event );
void LogDiagnostic( DiagnosticPhase phase, const char* event );

void CatchExceptions( const char* app_name );
void CreateDump( const char* appendix );

#endif // ___EXCEPTION___
