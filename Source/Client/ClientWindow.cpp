#include "Core.h"

#include "FL/Fl.H"
#include "FL/x.H"

#include "App.h"
#include "Client.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "Log.h"
#include "LocalSession.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "Text.h"
#include "Timer.h"
#include "Window.h"

using namespace std;

void FOClient::TryExit()
{
    int active = GetActiveScreen();
    if( active != CLIENT_SCREEN_NONE )
    {
        switch( active )
        {
            case CLIENT_SCREEN_TIMER:
                TimerClose( false );
                break;
            case CLIENT_SCREEN_SPLIT:
                SplitClose( false );
                break;
            case CLIENT_SCREEN_WM_TOWNVIEW:
                Net_SendRefereshMe();
                break;
            case CLIENT_SCREEN_DIALOG:
                DlgKeyDown( true, DIK_ESCAPE, "" );
                break;
            case CLIENT_SCREEN_BARTER:
                DlgKeyDown( false, DIK_ESCAPE, "" );
                break;
            case CLIENT_SCREEN_DIALOGBOX:
                if( DlgboxType >= DIALOGBOX_ENCOUNTER_ANY && DlgboxType <= DIALOGBOX_ENCOUNTER_TB )
                    Net_SendRuleGlobal( GM_CMD_ANSWER, UINT_MAX );
            case CLIENT_SCREEN_PERK:
            case CLIENT_SCREEN_ELEVATOR:
            case CLIENT_SCREEN_SAY:
            case CLIENT_SCREEN_SKILLBOX:
            case CLIENT_SCREEN_USE:
            case CLIENT_SCREEN_AIM:
            case CLIENT_SCREEN_INVENTORY:
            case CLIENT_SCREEN_PICKUP:
            case CLIENT_SCREEN_MINIMAP:
            case CLIENT_SCREEN_CHARACTER:
            case CLIENT_SCREEN_PIPBOY:
            case CLIENT_SCREEN_FIXBOY:
            case CLIENT_SCREEN_MENU:
            default:
                ShowScreen( CLIENT_SCREEN_NONE );
                break;
        }
    }
    else
    {
        switch( GetMainScreen() )
        {
            case CLIENT_MAIN_SCREEN_LOGIN:
                if( LocalSession::RequestHostExit() ) break;
                if( LocalSession::enabled )
                    LocalSession::Stop();
                else
                    GameOpt.Quit = true;
                break;
            case CLIENT_MAIN_SCREEN_REGISTRATION:
            case CLIENT_MAIN_SCREEN_CREDITS:
                ShowMainScreen( CLIENT_MAIN_SCREEN_LOGIN );
                break;
            case CLIENT_MAIN_SCREEN_WAIT:
				WriteLog("DC: FOClient::TryExit()");
                NetDisconnect();
                break;
            case CLIENT_MAIN_SCREEN_WORLDMAP:
                ShowScreen( CLIENT_SCREEN_MENU );
                break;
            case CLIENT_MAIN_SCREEN_GAME:
                ShowScreen( CLIENT_SCREEN_MENU );
                break;
            default:
                break;
        }
    }
}

bool FOClient::IsCurInWindow()
{
    if( !MainWindow->Focused )
        return false;

    if( !GameOpt.FullScreen )
    {
        if( IsLMenu() )
            return true;

        int mx = 0, my = 0;
        Fl::get_mouse( mx, my );
        return mx >= MainWindow->x() && mx <= MainWindow->x() + MainWindow->w() &&
               my >= MainWindow->y() && my <= MainWindow->y() + MainWindow->h();
    }
    return true;
}

void FOClient::FlashGameWindow()
{
    if( MainWindow->Focused )
        return;

    #ifdef FO_WINDOWS
    if( GameOpt.MessNotify )
        FlashWindow( fl_xid( MainWindow ), true );
    if( GameOpt.SoundNotify )
        Beep( 100, 200 );
    #else
    // Todo: linux
    #endif
}

bool FOClient::SaveLogFile()
{
    if( MessBox.empty() )
        return false;

    DateTime dt;
    Timer::GetCurrentDateTime( dt );
    char     log_path[MAX_FOPATH];
    Str::Format( log_path, "messbox_%04d.%02d.%02d_%02d-%02d-%02d.txt",
                 dt.Year, dt.Month, dt.Day, dt.Hour, dt.Minute, dt.Second );

    if( Script::PrepareContext( ClientFunctions.FilenameLogfile, _FUNC_, "Game" ) )
    {
        char*         str = log_path;
        ScriptString* sstr = new ScriptString( str );
        Script::SetArgObject( sstr );
        if( Script::RunPrepared() )
            Str::Copy( log_path, sstr->c_str() );
        sstr->Release();
    }

    if( Str::Compare( log_path, "" ) )
        return false;

    FileManager::FormatPath( log_path );
    FileManager::CreateDirectoryTree( FileManager::GetFullPath( log_path, PATH_ROOT ) );

    void* f = FileOpen( log_path, true );
    if( !f )
        return false;

    char   cur_mess[MAX_FOTEXT];
    string fmt_log;
    for( uint i = 0; i < MessBox.size(); ++i )
    {
        MessBoxMessage& m = MessBox[i];
        // Skip
        if( IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) && std::find( MessBoxFilters.begin(), MessBoxFilters.end(), m.Type ) != MessBoxFilters.end() )
            continue;
        // Concat
        Str::Copy( cur_mess, m.Mess.c_str() );
        Str::EraseWords( cur_mess, '|', ' ' );
        fmt_log += MessBox[i].Time + string( cur_mess );
    }

    FileWrite( f, fmt_log.c_str(), (uint)fmt_log.length() );
    FileClose( f );
    return true;
}

bool FOClient::SaveScreenshot()
{
    if( !SprMngr.IsInit() )
        return false;

    DateTime dt;
    Timer::GetCurrentDateTime( dt );
    char     screen_path[MAX_FOPATH];
    Str::Format( screen_path, "screen_%04d.%02d.%02d_%02d-%02d-%02d.jpg",
                 dt.Year, dt.Month, dt.Day, dt.Hour, dt.Minute, dt.Second );

    if( Script::PrepareContext( ClientFunctions.FilenameScreenshot, _FUNC_, "Game" ) )
    {
        char*         str = screen_path;
        ScriptString* sstr = new ScriptString( str );
        Script::SetArgObject( sstr );
        if( Script::RunPrepared() )
            Str::Copy( screen_path, sstr->c_str() );
        sstr->Release();
    }

    if( Str::Compare( screen_path, "" ) )
        return false;

    FileManager::FormatPath( screen_path );
    FileManager::CreateDirectoryTree( FileManager::GetFullPath( screen_path, PATH_ROOT ) );

    SprMngr.SaveTexture( NULL, screen_path, false );

    return true;
}
