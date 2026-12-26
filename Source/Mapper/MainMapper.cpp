#include "Core.h"

#include <locale.h>

#include "FL/Fl.H"

#include "CommandLine.h"
#include "ConfigFile.h"
#include "Exception.h"
#include "GameOptions.h"
#include "Ini.h"
#include "Log.h"
#include "Mapper.h"
#include "Script.h"
#include "SinglePlayer.h"
#include "Thread.h"
#include "Timer.h"
#include "Version.h"
#include "Window.h"
#if defined(SPP_GRAPHICS_TESTS)
#include "GraphicsResourcesX64.h"
#endif

FOWindow* MainWindow = NULL;
FOMapper* Mapper = NULL;

int main( int argc, char** argv )
{
    FOWindow::EnableDpiAwareness();
    setlocale( LC_ALL, "English" );

    // Threading
    #ifdef FO_WINDOWS
    pthread_win32_process_attach_np();
    #endif
    Thread::SetCurrentName( "GUI" );
    #if defined(SPP_GRAPHICS_TESTS)
    if( argc == 2 && !std::strcmp( argv[1], "--CheckGraphicsResources" ) )
        return GraphicsResourcesX64::Run() ? 0 : 1;
    #endif

    // Exceptions
    GameOpt.OpenGLRendering = true;
    CatchExceptions( "MapperGL" );

    // Logging
    LogToFile( "Mapper.log" );
    WriteLog( "Starting Mapper (%s)...\n", FOCLASSIC_VERSION_LOGSTRING );
    LogDiagnostic( DiagnosticPhase::Initialization, "engine-init" );

    // Command line
    CommandLine = new CmdLine( argc, argv );
    GAME_OPTION_EXT( CommandLine ) = CommandLine;
    if( !CommandLine->IsOption( "no-restore-directory" ) )
        RestoreMainDirectory();

    // Options
    LoadConfigFile( FileManager::GetFullPath( GetConfigFileName(), PATH_MAPPER_ROOT ), SECTION_MAIN, SECTION_DETAIL );
    GAME_OPTION_EXT( ConfigFile ) = ConfigFile;
    GetMapperOptions();
    GetClientOptions();
    GetServerOptions();
    Script::SetRunTimeout( 0, 0 );

    // Timer
    Timer::Init();

    // Create window
    MainWindow = new FOWindow();

    // Create engine
    Mapper = new FOMapper();
    if( !Mapper || !Mapper->Init() )
    {
        LogDiagnostic( DiagnosticPhase::Initialization, "engine-init-failed" );
        WriteLog( "FOnline engine initialization fail.\n" );
        GameOpt.Quit = true;
        return -1;
    }

    #if defined(FO_WINDOWS)
    if( CommandLine->IsOption( "GraphicsSmoke" ) )
    {
        SprMngr.StartGraphicsSmoke();
        #if defined(SPP_GRAPHICS_TESTS)
        if( CommandLine->IsOption( "CheckBorderless" ) )
        {
            const bool passed = GraphicsResourcesX64::CheckBorderless();
            WriteLog( "Borderless check: %s.\n", passed ? "passed" : "failed" );
            if( !passed )
                GameOpt.Quit = true;
        }
        if( CommandLine->IsOption( "CheckCamera" ) )
        {
            const bool passed = GraphicsResourcesX64::CheckCamera( Mapper->HexMngr );
            WriteLog( "Camera map check: %s.\n", passed ? "passed" : "failed" );
            if( !passed )
                GameOpt.Quit = true;
        }
        if( CommandLine->IsOption( "CheckScale" ) )
        {
            const bool passed = GraphicsResourcesX64::CheckScale();
            WriteLog( "Display scale check: %s.\n", passed ? "passed" : "failed" );
            if( !passed )
                GameOpt.Quit = true;
        }
        if( CommandLine->IsOption( "CheckSpr" ) )
        {
            const bool passed = GraphicsResourcesX64::CheckSpriteReadback();
            WriteLog( "SPR cache pixel check: %s.\n", passed ? "passed" : "failed" );
            if( !passed )
                GameOpt.Quit = true;
        }
        #endif
    }
    #endif

    // Loop
    LogDiagnostic( DiagnosticPhase::Running, "main-loop" );
    while( !GameOpt.Quit && Fl::check() )
        Mapper->MainLoop();
    GameOpt.Quit = true;

    if( Script::PrepareContext( MapperFunctions.Finish, _FUNC_, "Game" ) )
        Script::RunPrepared();

    // Destroy engine
    LogDiagnostic( DiagnosticPhase::Shutdown, "engine-finish" );
    Mapper->Finish();
    SAFEDEL( Mapper );

    int result = 0;
    #if defined(FO_WINDOWS)
    if( CommandLine->IsOption( "GraphicsSmoke" ) && !SprMngr.GraphicsSmokePassed() )
    {
        LogDiagnostic( DiagnosticPhase::Shutdown, "graphics-check-failed" );
        WriteLog( "Graphics smoke failed during rendering or cleanup.\n" );
        result = 1;
    }
    #endif

    // Finish
    #ifdef FO_WINDOWS
    if( Singleplayer )
        SingleplayerData.Finish();
    #endif
    WriteLog( "FOnline finished.\n" );
    LogFinish();

    delete CommandLine;
    UnloadConfigFile();

    return result;
}
