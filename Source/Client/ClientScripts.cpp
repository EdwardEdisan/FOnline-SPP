#include "Core.h"

#include "App.h"
#include "Client.h"
#include "ConfigFile.h"
#include "FileSystem.h"
#include "Ini.h"
#include "Log.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Script.h"
#include "ScriptBind.h"
#include "ScriptPragmas.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "Text.h"
#include "Version.h"

using namespace std;

bool FOClient::ReloadScripts( bool from_init /* = false */ )
{
    WriteLog( "Load scripts...\n" );

    FOMsg& msg_script = CurLang.Msg[TEXTMSG_INTERNAL];
    if( !msg_script.Count( STR_INTERNAL_SCRIPT_CONFIG ) ||
        !msg_script.Count( STR_INTERNAL_GAME_ENGINE_STAGE ) ||
        !msg_script.Count( STR_INTERNAL_GAME_ENGINE_VERSION ) ||
        !msg_script.Count( STR_INTERNAL_GAME_ENGINE_VERSION_CUSTOM ) ||
        !msg_script.Count( STR_INTERNAL_SCRIPT_ENGINE_VERSION ) ||
        !msg_script.Count( STR_INTERNAL_SCRIPT_MODULES ) ||
        !msg_script.Count( STR_INTERNAL_SCRIPT_MODULES + 1 ) )
    {
        WriteLog( "Main script section not found in MSG.\n" );
        if( !from_init )
            AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_FAIL_RUN_START_SCRIPT ) );
        return false;
    }

    bool old = false;
    if( !old )
        old = msg_script.GetInt( STR_INTERNAL_GAME_ENGINE_STAGE ) != FOCLASSIC_STAGE;
    if( !old )
        old = msg_script.GetInt( STR_INTERNAL_GAME_ENGINE_VERSION ) != FOCLASSIC_VERSION;
    if( !old )
        old = msg_script.GetInt( STR_INTERNAL_GAME_ENGINE_VERSION_CUSTOM ) != FOCLASSIC_VERSION_CUSTOM;
    if( !old )
        old = msg_script.GetInt( STR_INTERNAL_SCRIPT_ENGINE_VERSION ) != ANGELSCRIPT_VERSION;

    if( old )
    {
        WriteLog( "Old version of scripts.\n" );
        if( !from_init )
            AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_FAIL_RUN_START_SCRIPT ) );
        return false;
    }

    // Reinitialize engine
    Script::Finish();
    if( !Script::Init( false, APP_TYPE_CLIENT ) )
    {
        WriteLog( "Unable to start script engine.\n" );
        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_FAIL_RUN_START_SCRIPT ) );
        return false;
    }

    // Bind vars and functions, see ScriptBind.cpp
    asIScriptEngine* engine = Script::GetEngine();
    if( !Script::RegisterAll( engine, APP_TYPE_CLIENT ) )
    {
        WriteLog( "Bind fail\n" );
        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_FAIL_RUN_START_SCRIPT ) );
        return false;
    }

    // Options
    Script::SetScriptsPath( PATH_CACHE );
    Script::Define( "__CLIENT" );

    // Store dlls
    for( int i = STR_INTERNAL_SCRIPT_DLLS; ; i += 2 )
    {
        if( !msg_script.Count( i ) || !msg_script.Count( i + 1 ) )
            break;

        const char*  dll_name = msg_script.GetStr( i );
        uint         len;
        const uint8* dll_binary = msg_script.GetBinary( i + 1, len );
        if( !dll_binary )
            break;

        // Fix slashes
        char dll_name_[MAX_FOPATH];
        Str::Copy( dll_name_, dll_name );
        Str::Replacement( dll_name_, '\\', '.' );
        Str::Replacement( dll_name_, '/', '.' );
        dll_name = dll_name_;

        // Save to cache
        FileManager dll;
        if( dll.LoadStream( dll_binary, len ) )
        {
            dll.SwitchToWrite();
            dll.SaveOutBufToFile( dll_name, PATH_CACHE );
        }
    }

    // Pragmas
    StrVec pragmas;
    for( int i = STR_INTERNAL_SCRIPT_PRAGMAS; ; i += 2 )
    {
        if( !msg_script.Count( i ) || !msg_script.Count( i + 1 ) )
            break;
        pragmas.push_back( msg_script.GetStr( i ) );
        pragmas.push_back( msg_script.GetStr( i + 1 ) );
    }
    Script::CallPragmas( pragmas );

    // Load modules
    int errors = 0;
    for( int i = STR_INTERNAL_SCRIPT_MODULES; ; i += 2 )
    {
        if( !msg_script.Count( i ) || !msg_script.Count( i + 1 ) )
            break;

        const char*  module_name = msg_script.GetStr( i );
        uint         len;
        const uint8* bytecode = msg_script.GetBinary( i + 1, len );
        if( !bytecode )
            break;

        if( !Script::LoadScript( module_name, bytecode, len ) )
        {
            WriteLog( "Load script<%s> fail.\n", module_name );
            errors++;
        }
    }

    if( errors )
    {
        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_FAIL_RUN_START_SCRIPT ) );
        return false;
    }

    // Bind functions
    errors = Script::BindImportedFunctions();

    if( errors )
    {
        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_FAIL_RUN_START_SCRIPT ) );
        return false;
    }

    errors = Script::RebindFunctions();

    // Copy partial scripts.cfg from FOINTERNAL.MSG into ConfigFile
    Ini* scripts_cfg = new Ini();
    scripts_cfg->KeepKeysOrder = true;
    scripts_cfg->LoadStr( string( msg_script.GetStr( STR_INTERNAL_SCRIPT_CONFIG ) ) );
    ConfigFile->RemoveSection( SECTION_CLIENT_SCRIPTS_MODULES );
    ConfigFile->RemoveSection( SECTION_CLIENT_SCRIPTS_BINDS );
    Script::LoadConfigFile( scripts_cfg, ConfigFile, SECTION_CLIENT_SCRIPTS_MODULES, SECTION_CLIENT_SCRIPTS_BINDS );
    delete scripts_cfg;

    // Bind reserved functions
    ReservedFunctionsMap reserved_functions = GetClientFunctionsMap();
    if( !Script::BindReservedFunctions( SECTION_CLIENT_SCRIPTS_BINDS, "client", reserved_functions ) )
        errors++;

    if( errors )
    {
        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_FAIL_RUN_START_SCRIPT ) );
        return false;
    }

    AnimFree( RES_SCRIPT );

    if( !Script::PrepareContext( ClientFunctions.Start, _FUNC_, "Game" ) || !Script::RunPrepared() || Script::GetReturnedBool() == false )
    {
        WriteLog( "Execute start script fail.\n" );
        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_FAIL_RUN_START_SCRIPT ) );
        return false;
    }

    WriteLog( "Load scripts complete.\n" );
    return true;
}

int FOClient::ScriptGetHitProc( CritterCl* cr, int hit_location )
{
    if( !Chosen )
        return 0;
    int        use = Chosen->GetUse();
    ProtoItem* proto_item = Chosen->ItemSlotMain->Proto;
    if( !proto_item->IsWeapon() || !Chosen->ItemSlotMain->WeapIsUseAviable( use ) )
        return 0;

    if( Script::PrepareContext( ClientFunctions.ToHit, _FUNC_, "Game" ) )
    {
        Script::SetArgObject( Chosen );
        Script::SetArgObject( cr );
        Script::SetArgObject( proto_item );
        Script::SetArgUChar( MAKE_ITEM_MODE( use, hit_location ) );
        if( Script::RunPrepared() )
            return Script::GetReturnedUInt();
    }
    return 0;
}

void FOClient::DrawIfaceLayer( uint layer )
{
    if( Script::PrepareContext( ClientFunctions.RenderIface, _FUNC_, "Game" ) )
    {
        SpritesCanDraw = true;
        Script::SetArgUInt( layer );
        Script::RunPrepared();
        SpritesCanDraw = false;
    }
}
