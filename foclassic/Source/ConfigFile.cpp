#include "Core.h"

#include "CommandLine.h"
#include "ConfigFile.h"
#include "DisplayScale.h"
#include "FileManager.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "Ini.h"
#include "Log.h"
#include "Script.h"
#include "Text.h"

using namespace std;

Ini* ConfigFile = NULL;

const char* GetConfigFileName()
{
    static char name_config[MAX_FOPATH] = { 0 };

    static char name_full[15] =
    {
        #if defined (FOCLASSIC_CLIENT)
        "ClientGL.cfg\0"
        #elif defined (FOCLASSIC_MAPPER)
        "MapperGL.cfg\0"
        #elif defined (FOCLASSIC_SERVER)
        "Server.cfg\0"
        #endif
    };

    static char name_short[15] =
    {
        #if defined (FOCLASSIC_CLIENT)
        "Client.cfg\0"
        #elif defined (FOCLASSIC_MAPPER)
        "Mapper.cfg\0"
        #elif defined (FOCLASSIC_SERVER)
        "Server.cfg\0"
        #endif
    };

    static char name_fallback1[15] = { "FOClassic.cfg\0" };
    static char name_fallback2[15] = { "FOnline.cfg\0" };

    if( !name_config[0] )
    {
        string executable = GetExecutableName( false, false );

        if( !executable.empty() )
        {
            executable += ".cfg";
            Str::Copy( name_config, executable.c_str() );
        }
    }

    if( FileExist( name_config ) )
        return name_config;
    else if( FileExist( name_full ) )
        return name_full;
    else if( FileExist( name_short ) )
        return name_short;
    else if( FileExist( name_fallback1 ) )
        return name_fallback1;

    #if FOCLASSIC_STAGE >= 4
    # pragma STAGE_DEPRECATE(4,"FOnline.cfg")
    #endif
    return name_fallback2;
}

bool LoadConfigFile( const char* fname, const char* main /* = NULL */, const char* detail /* = NULL */ )
{
    if( CommandLine->IsOption( "dump-config" ) )
        WriteLog( "ConfigFile => %s\n", fname ? fname : "<NULL>" );

    if( !ConfigFile )
        ConfigFile = new Ini();

    bool result = ConfigFile->LoadFile( fname );

    if( result && main && detail )
    {
        ConfigFile->MergeSections( main, detail, true );
    }

    return result;
}

void UnloadConfigFile()
{
    if( ConfigFile )
    {
        ConfigFile->Unload();

        delete ConfigFile;
        ConfigFile = NULL;
    }
}

//

bool GetBool( const string& section, const string& key )
{
    bool result = false;

    if( section.size() && key.size() )
        result = ConfigFile->GetBool( section, key, result );

    if( !result && key.size() && CommandLine->IsOption( key ) )
        result = true;

    if( CommandLine->IsOption( "dump-config" ) )
        WriteLog( "[%s]->%s => %s\n", section.c_str(), key.c_str(), result ? "true" : "false" );

    return result;
}

int GetInt( const string& section, const string& key, const int& min, const int& max, const int& default_value )
{
    int result = default_value;

    if( section.size() && key.size() )
        result = ConfigFile->GetInt( section, key, result );

    if( key.size() )
        result = CommandLine->GetInt( key, result );

    if( result < min || result > max )
        result = default_value;

    if( CommandLine->IsOption( "dump-config" ) )
        WriteLog( "[%s]->%s => %d\n", section.c_str(), key.c_str(), result );

    return result;
}

string GetStr( const string& section, const string& key, const string& default_value )
{
    string result = default_value;

    if( section.size() && key.size() )
        result = ConfigFile->GetStr( section, key, result );

    if( key.size() )
        result = CommandLine->GetStr( key, result );

    if( CommandLine->IsOption( "dump-config" ) )
        WriteLog( "[%s]->%s => %s\n", section.c_str(), key.c_str(), result.c_str() );

    return result;
}

string GetStrPath( const string& section, const string& key, const string& default_value )
{
    string result = GetStr( section, key, default_value );

    char*  buf = Str::Duplicate( result.c_str() );
    FileManager::FormatPath( buf );
    result = string( buf );

    if( CommandLine->IsOption( "dump-config" ) )
        WriteLog( "[%s]->%s => %s\n", section.c_str(), key.c_str(), result.c_str() );

    return result;
}

#if defined (FOCLASSIC_CLIENT) || defined (FOCLASSIC_MAPPER)

void GetClientOptions()
{
    # ifdef FOCLASSIC_MAPPER
    // Load client config
    FileManager::SetDataPath( GameOpt.ClientPath.c_str() );

    string cfg = GetStr( SECTION_MAPPER, "ClientName", "FOnline" ) + ".cfg";
    if( CommandLine->IsOption( "dump-config" ) )
        WriteLog( "ConfigFile Client => %s\n", FileManager::GetFullPath( cfg.c_str(), PATH_ROOT ) );

    ConfigFile->LoadFile( FileManager::GetFullPath( cfg.c_str(), PATH_ROOT ), false );
    ConfigFile->MergeSections( SECTION_CLIENT, SECTION_CLIENT_GL, true );
    # endif

    // Language
    // cfg.GetStr( SECTION_CLIENT, "Language", "engl", buf );
    // GETOPTIONS_CMD_LINE_STR( buf, "Language" );

    // Int / Bool
    GameOpt.OpenGLDebug = GetBool( SECTION_CLIENT, "OpenGLDebug" );
    GameOpt.AssimpLogging = GetBool( SECTION_CLIENT, "AssimpLogging" );
    GameOpt.FullScreen = GetBool( SECTION_CLIENT, "FullScreen" );
    GameOpt.VSync = GetBool( SECTION_CLIENT, "VSync" );
    GameOpt.Light = GetInt( SECTION_CLIENT, "Light", 0, 100, 20 );
    GameOpt.ScrollDelay = GetInt( SECTION_CLIENT, "ScrollDelay", 0, 100, 10 );
    GameOpt.ScrollStep = GetInt( SECTION_CLIENT, "ScrollStep", 4, 32, 12 );
    GameOpt.TextDelay = GetInt( SECTION_CLIENT, "TextDelay", 1000, 3000, 30000 );
    GameOpt.DamageHitDelay = GetInt( SECTION_CLIENT, "DamageHitDelay", 0, 30000, 0 );
    const int width = GetInt( SECTION_CLIENT, "ScreenWidth", 100, 30000, 800 );
    const int height = GetInt( SECTION_CLIENT, "ScreenHeight", 100, 30000, 600 );
    const int scale = GetInt( SECTION_CLIENT, "InterfaceScale", 0, 300, 0 );
    int dpi = 96;
    #ifdef FO_WINDOWS
    if( HDC desktop = GetDC( nullptr ) )
    {
        dpi = GetDeviceCaps( desktop, LOGPIXELSX );
        ReleaseDC( nullptr, desktop );
    }
    #endif
    GameDisplay = DisplayScale::Calculate( width, height, dpi, scale );
    GameOpt.ScreenWidth = GameDisplay.logicalWidth;
    GameOpt.ScreenHeight = GameDisplay.logicalHeight;
    WriteLog( "Display output=%dx%d logical=%dx%d dpi=%d requestedScale=%d\n",
              width, height, GameOpt.ScreenWidth, GameOpt.ScreenHeight, dpi, scale );
    GameOpt.MultiSampling = GetInt( SECTION_CLIENT, "MultiSampling", -1, 16, -1 );
    GameOpt.AlwaysOnTop = GetBool( SECTION_CLIENT, "AlwaysOnTop" );
    GameOpt.FlushVal = GetInt( SECTION_CLIENT, "FlushValue", 1, 1000, 50 );
    GameOpt.BaseTexture = GetInt( SECTION_CLIENT, "BaseTexture", 128, 8192, 1024 );
    GameOpt.FixedFPS = GetInt( SECTION_CLIENT, "FixedFPS", -10000, 10000, 100 );
    GameOpt.MsgboxInvert = GetBool( SECTION_CLIENT, "InvertMessBox" );
    GameOpt.MessNotify = GetBool( SECTION_CLIENT, "WinNotify" );
    GameOpt.SoundNotify = GetBool( SECTION_CLIENT, "SoundNotify" );
    GameOpt.Port = GetInt( SECTION_CLIENT, "RemotePort", 0, 0xFFFF, 4000 );
    GameOpt.ProxyType = GetInt( SECTION_CLIENT, "ProxyType", 0, 3, 0 );
    GameOpt.ProxyPort = GetInt( SECTION_CLIENT, "ProxyPort", 0, 0xFFFF, 1080 );
    GameOpt.AlwaysRun = GetBool( SECTION_CLIENT, "AlwaysRun" );
    GameOpt.DefaultCombatMode = static_cast<uint8>( GetInt( SECTION_CLIENT, "DefaultCombatMode", COMBAT_MODE_ANY, COMBAT_MODE_TURN_BASED, COMBAT_MODE_ANY ) );
    GameOpt.IndicatorType = GetInt( SECTION_CLIENT, "IndicatorType", INDICATOR_LINES, INDICATOR_BOTH, INDICATOR_LINES );
    GameOpt.DoubleClickTime = GetInt( SECTION_CLIENT, "DoubleClickTime", 0, 1000, 0 );
    GameOpt.CombatMessagesType = GetInt( SECTION_CLIENT, "CombatMessagesType", 0, 1, 0 );
    GameOpt.Animation3dFPS = GetInt( SECTION_CLIENT, "Animation3dFPS", 0, 1000, 10 );
    GameOpt.Animation3dSmoothTime = GetInt( SECTION_CLIENT, "Animation3dSmoothTime", 0, 10000, 250 );

    GameOpt.HelpInfo = CommandLine->IsOption( "HelpInfo" );
    GameOpt.DebugInfo = CommandLine->IsOption( "DebugInfo" );
    GameOpt.DebugNet = CommandLine->IsOption( "DebugNet" );
    GameOpt.DebugSprites = CommandLine->IsOption( "DebugSprites" );

    // Str
    GameOpt.DataPath = GetStrPath( SECTION_CLIENT, "DataPath", DIR_SLASH_SD "data" );
    GameOpt.Host = GetStr( SECTION_CLIENT, "RemoteHost", "localhost" );
    GameOpt.ProxyHost = GetStr( SECTION_CLIENT, "ProxyHost", "localhost" );
    GameOpt.ProxyUser = GetStr( SECTION_CLIENT, "ProxyUser", "" );
    GameOpt.ProxyPass = GetStr( SECTION_CLIENT, "ProxyPass", "" );
    GameOpt.Name = GetStr( SECTION_CLIENT, "UserName", "" );
    GameOpt.KeyboardRemap = GetStr( SECTION_CLIENT, "KeyboardRemap", "" );

    // Logging
    LogToDebugOutput( GetBool( SECTION_CLIENT, "LoggingDebugOutput" ) );
    LogWithTime( GetBool( SECTION_CLIENT, "LoggingTime" ) );
    LogWithThread( GetBool( SECTION_CLIENT, "LoggingThread" ) );
}
#endif // FOCLASSIC_CLIENT || FOCLASSIC_MAPPER

#ifdef FOCLASSIC_MAPPER

void GetMapperOptions()
{
    // Read config file
    GameOpt.ClientPath = GetStrPath( SECTION_MAIN, "ClientPath", "" );
    GameOpt.ServerPath = GetStrPath( SECTION_MAIN, "ServerPath", "" );

    if( GameOpt.ClientPath.length() && GameOpt.ClientPath.c_str()[GameOpt.ClientPath.length() - 1] != DIR_SLASH_C )
        GameOpt.ClientPath += DIR_SLASH_S;

    if( GameOpt.ServerPath.length() && GameOpt.ServerPath.c_str()[GameOpt.ServerPath.length() - 1] != DIR_SLASH_C )
        GameOpt.ServerPath += DIR_SLASH_S;
}
#endif

#ifdef FOCLASSIC_SERVER
std::atomic_bool FOQuit = false;
int  ServerGameSleep = 10;
uint VarsGarbageTime = 3600000;
bool WorldSaveManager = true;
bool LogicMT = false;
#endif

#if defined (FOCLASSIC_SERVER) || defined (FOCLASSIC_MAPPER)
void GetServerOptions()
{
    # if defined (FOCLASSIC_MAPPER)
    // Load server config
    FileManager::SetDataPath( GameOpt.ServerPath.c_str() );

    string cfg = GetStr( SECTION_MAIN, "ServerName", "Server" ) + ".cfg";
    ConfigFile->LoadFile( FileManager::GetFullPath( cfg.c_str(), PATH_SERVER_ROOT ), false );
    # endif

    # if defined (FOCLASSIC_SERVER)
    ServerGameSleep = GetInt( SECTION_SERVER, "GameSleep", 0, 10000, 10 );
    Script::SetConcurrentExecution( ConfigFile->GetBool( SECTION_SERVER, "ScriptConcurrentExecution", false ) );
    WorldSaveManager = ConfigFile->GetInt( SECTION_SERVER, "WorldSaveManager", 1 ) == 1;
    # endif

    string scripts_dir = GetStrPath( SECTION_SERVER, "ScriptsDir", "scripts" );
    FileManager::SetPathType( PATH_SERVER_SCRIPTS, scripts_dir.c_str() );
}
#endif
