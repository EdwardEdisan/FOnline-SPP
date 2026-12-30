#include "Core.h"

#include <locale.h>
#ifndef FO_WINDOWS
# include <signal.h>
#endif

#include "FL/Fl.H"

#include "CommandLine.h"
#include "ConfigFile.h"
#include "Client.h"
#include "Exception.h"
#include "GameOptions.h"
#include "Ini.h"
#include "Keyboard.h"
#include "Log.h"
#include "LocalSession.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "Timer.h"
#include "Thread.h"
#include "Version.h"
#include "Window.h"
#include "SoundManager.h"
#if defined(SPP_GRAPHICS_TESTS)
#include "GraphicsResourcesX64.h"
#include "WorldMenuX64.h"
#endif

using namespace std;

FOWindow* MainWindow = NULL;
FOClient* FOEngine = NULL;

int main( int argc, char** argv )
{
    FOWindow::EnableDpiAwareness();
    setlocale( LC_ALL, "English" );

    // Threading
    #ifdef FO_WINDOWS
    pthread_win32_process_attach_np();
    #endif
    Thread::SetCurrentName( "Main" );
    #if defined(SPP_GRAPHICS_TESTS)
    if( argc == 2 && !std::strcmp( argv[1], "--CheckGraphicsResources" ) )
        return GraphicsResourcesX64::Run() ? 0 : 1;
    #endif

    // Exceptions
    GameOpt.OpenGLRendering = true;
    CatchExceptions( "ClientGL" );

    // Logging
    Timer::Init();

    CommandLine = new CmdLine( argc, argv );
    GAME_OPTION_EXT( CommandLine ) = CommandLine;
    if( !CommandLine->IsOption( "no-restore-directory" ) )
        RestoreMainDirectory();
    LocalSession::guest = CommandLine->IsOption( "JoinHost" );
    if( LocalSession::guest )
    {
        if( !SetCurrentDirectoryW( L"Client" ) ) return 1;
    }
    else if( CommandLine->IsOption( "WorldMenu" ) || !_stricmp( GetExecutableName( false, false ).c_str(), "FOnline" ) )
    {
        if( !LocalSession::Prepare() )
        {
            ShowMessage( "Cannot open the local installation. Check the Client directory." );
            return 1;
        }
    }

	//	Separate log files by adding timestamp
	time_t rawtime;
	struct tm * timeinfo;
	char buffer[80];

	time(&rawtime);
	timeinfo = localtime(&rawtime);

	strftime(buffer, sizeof(buffer), "clientlogs/client_%d-%m-%Y_%H-%M-%S.log", timeinfo);
	std::string str(buffer);
	fl_mkdir("clientlogs", 0);

    if( LocalSession::guest ) str.insert( str.size() - 4, "_guest" );
    LogToFile(str.c_str());
	//LogToFile("Client_1:2:3.log");
    WriteLog( "Starting Client (%s)...\n", FOCLASSIC_VERSION_LOGSTRING );
    LogDiagnostic( DiagnosticPhase::Initialization, "engine-init" );

    if( CommandLine->IsOption( "AudioSmoke" ) )
    {
        const bool ok = SndMngr.Init() && SndMngr.CheckOutput();
        const bool finished = SndMngr.Finish();
        LogFinish();
        Timer::Finish();
        delete CommandLine;
        return ok && finished ? 0 : 1;
    }

    // Options
    LoadConfigFile( FileManager::GetFullPath( GetConfigFileName(), PATH_ROOT ), SECTION_MAIN, SECTION_DETAIL );
    GAME_OPTION_EXT( ConfigFile ) = ConfigFile;
    GetClientOptions();
    if( LocalSession::guest )
    {
        const auto host = CommandLine->GetStr( "JoinHost" );
        const int target = LocalSession::JoinPort( host, CommandLine->GetStr( "JoinPort" ) );
        if( !target ) return 1;
        GameOpt.Host = host;
        GameOpt.Port = static_cast<uint16>( target );
        GameOpt.ProxyType = 0;
        GameOpt.Name = "";
    }
    else if( LocalSession::enabled )
    {
        GameOpt.Host = "127.0.0.1";
        GameOpt.Port = static_cast<uint16>( LocalSession::port );
        GameOpt.ProxyType = 0;
    }

    // Disable SIGPIPE signal
    #ifndef FO_WINDOWS
    signal( SIGPIPE, SIG_IGN );
    #endif

    // Check for already opened window
    #ifndef DEV_VERSION
    # ifdef FO_WINDOWS
	/*
    HANDLE h = CreateEvent( NULL, FALSE, FALSE, "foclassic_instance" ); // last change 20.09.2018
    if( !h || h == INVALID_HANDLE_VALUE || GetLastError() == ERROR_ALREADY_EXISTS )
    {
        ShowMessage( "FOClassic client is already running." );
        return 0;
    }
	*/
    # else
    // Todo: Linux
    # endif
    #endif

    // Create window
    MainWindow = new FOWindow();
    if( LocalSession::enabled )
    {
        static auto previousClose = MainWindow->callback();
        MainWindow->callback( []( Fl_Widget* widget, void* data ) {
            if( !LocalSession::RequestHostExit() ) previousClose( widget, data );
        } );
    }


    // Create engine
    FOEngine = new FOClient();
    #if defined(SPP_GRAPHICS_TESTS)
    if( CommandLine->IsOption( "CheckJoinGuest" ) ) FOEngine->WorldNeedsCache = true;
    #endif
    if( !FOEngine || !FOEngine->Init() )
    {
        LogDiagnostic( DiagnosticPhase::Initialization, "engine-init-failed" );
        WriteLog( "FOClassic engine initialization fail.\n" );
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
        if( CommandLine->IsOption( "CheckScale" ) )
        {
            const bool passed = GraphicsResourcesX64::CheckScale();
            WriteLog( "Display scale check: %s.\n", passed ? "passed" : "failed" );
            if( !passed )
                GameOpt.Quit = true;
        }
        if( CommandLine->IsOption( "CheckHud" ) )
        {
            const bool passed = GraphicsResourcesX64::CheckHud( *FOEngine );
            WriteLog( "HUD check: %s.\n", passed ? "passed" : "failed" );
            if( !passed )
                GameOpt.Quit = true;
        }
        if( CommandLine->IsOption( "CheckInventory" ) )
        {
            const bool passed = GraphicsResourcesX64::CheckInventory( *FOEngine );
            WriteLog( "Inventory check: %s.\n", passed ? "passed" : "failed" );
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
    {
        #if defined(SPP_GRAPHICS_TESTS) && defined(FO_WINDOWS)
        if( CommandLine->IsOption( "GraphicsSmoke" ) && CommandLine->IsOption( "CheckWorldmap" ) )
        {
            if( !GraphicsResourcesX64::CheckWorldmapFrame( *FOEngine ) )
                break;
            continue;
        }
        #endif
        if( LocalSession::GuestRunning() )
        {
            ShowWindow( fl_xid( MainWindow ), SW_HIDE );
            while( !GameOpt.Quit && LocalSession::GuestRunning() ) Fl::wait( 0.1 );
            ShowWindow( fl_xid( MainWindow ), SW_SHOW );
            MainWindow->KeyboardEvents.clear();
            MainWindow->KeyboardEventsText.clear();
            MainWindow->MouseEvents.clear();
            Keyb::Lost();
            continue;
        }
        #if defined(SPP_GRAPHICS_TESTS) && defined(FO_WINDOWS)
        if( CommandLine->IsOption( "CheckHostWorld" ) && LocalSession::enabled )
            CheckHostFrame( *FOEngine );
        if( CommandLine->IsOption( "CheckJoin" ) && LocalSession::enabled )
            CheckJoinFrame( *FOEngine );
        if( CommandLine->IsOption( "CheckJoinGuest" ) && LocalSession::guest )
            CheckGuestFrame( *FOEngine );
        if( CommandLine->IsOption( "CheckObserver" ) && !LocalSession::enabled )
            CheckObserverFrame( *FOEngine );
        if( CommandLine->IsOption( "CheckFieldCombat" ) && !LocalSession::enabled )
            CheckFieldFrame( *FOEngine );
        if( CommandLine->IsOption( "CheckDuoTurn" ) && !LocalSession::enabled )
            CheckDuoTurnFrame( *FOEngine );
        if( CommandLine->IsOption( "CheckWorldMenu" ) && LocalSession::enabled )
            CheckWorldMenuFrame( *FOEngine );
        #endif
        if( !FOEngine->MainLoop() )
            Thread::Sleep( 100 );
        if( GameOpt.Quit && LocalSession::RequestHostExit() ) GameOpt.Quit = false;
    }
    GameOpt.Quit = true;

    if( Script::PrepareContext( ClientFunctions.Finish, _FUNC_, "Game" ) )
        Script::RunPrepared();

    // Destroy engine
    LogDiagnostic( DiagnosticPhase::Shutdown, "engine-finish" );
    FOEngine->Finish();
    LocalSession::Finish();
    SAFEDEL( FOEngine );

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
    WriteLog( "FOClassic finished.\n" );
    LogFinish();
    Timer::Finish();
    delete CommandLine;
    UnloadConfigFile();

    return result;
}
