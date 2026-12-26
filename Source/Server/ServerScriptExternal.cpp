#include "Core.h"
#include "App.h"

#include <preprocessor.h>

#include "ConfigFile.h"
#include "Critter.h"
#include "FileSystem.h"
#include "Ini.h"
#include "Log.h"
#include "Map.h"
#include "MsgStr.h"
#include "Server.h"
#include "Script.h"
#include "ScriptBind.h"
#include "ScriptPragmas.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "Text.h"
#include "Version.h"

using namespace std;

extern Preprocessor* ScriptPreprocessor;

//
// Client/Mapper script processing
//

bool FOServer::ReloadExternalScripts( const uint8& app )
{
    if( app != APP_TYPE_CLIENT && app != APP_TYPE_MAPPER )
    {
        WriteLogF( _FUNC_, "Invalid application type<%u>\n", app );
        return false;
    }

    bool   success = false;

    string app_prefix = App.TypeToName( app ) + string( "_" );
    string app_define = string( "__" ) + App.TypeToName( app );
    string app_name_lower = App.TypeToName( app );
    transform( app_name_lower.begin(), app_name_lower.end(), app_name_lower.begin(), []( unsigned char ch ) { return static_cast<char>( ::tolower( ch ) ); } );

    WriteLog( "Reload %s scripts...\n", app_name_lower.c_str() );

    string               section_modules = (app == APP_TYPE_CLIENT ? SECTION_CLIENT_SCRIPTS_MODULES : SECTION_MAPPER_SCRIPTS_MODULES);
    string               section_binds = (app == APP_TYPE_CLIENT ? SECTION_CLIENT_SCRIPTS_BINDS : SECTION_MAPPER_SCRIPTS_BINDS);
    ReservedFunctionsMap reserved_functions = (app == APP_TYPE_CLIENT ? GetClientFunctionsMap() : GetMapperFunctionsMap() );

    // Remove previous configuration
    ConfigFile->RemoveSection( section_modules );
    ConfigFile->RemoveSection( section_binds );

    // Load current configuration
    Ini* scripts_cfg = new Ini();
    scripts_cfg->KeepKeysOrder = true;
    success = true;
    if( success && !scripts_cfg->LoadFile( FileManager::GetFullPath( FILENAME_SCRIPTS_CONFIG, PATH_SERVER_SCRIPTS ) ) )
    {
        WriteLog( "Scripts config file<%s> cannot be loaded\n", FileManager::GetFullPath( FILENAME_SCRIPTS_CONFIG, PATH_SERVER_SCRIPTS ) );
        success = false;
    }
    if( success && !Script::LoadConfigFile( scripts_cfg, ConfigFile, section_modules, section_binds ) )
    {
        WriteLog( "Scripts config file<%s> invalid\n", FileManager::GetFullPath( FILENAME_SCRIPTS_CONFIG, PATH_SERVER_SCRIPTS ) );
        success = false;
    }

    delete scripts_cfg;
    if( !success )
        return false;

    // AngelScript shares its allocator across engines. Win64 must keep
    // the same allocator while server objects and compiler caches are alive.

    // Create engine
    asIScriptEngine*      server_engine = Script::GetEngine();
    auto* target_engine = Script::CreateEngine( std::make_unique<ScriptPragmaCallback>( app ), App.TypeToName( app ) );
    if( !target_engine )
    {
        WriteLogF( _FUNC_, " - Script::CreateEngine fail\n" );
        ReloadExternalScriptsCleanup( NULL, NULL, "" );

        return false;
    }

    Script::SetEngine( target_engine );

    // Bind vars and functions
    if( !Script::BindDummy::RegisterAll( target_engine, app ) )
    {
        WriteLog( "Bind fail\n" );
        ReloadExternalScriptsCleanup( server_engine, target_engine, "" );

        return false;
    }

    // Load script modules

    Script::Undef( "__SERVER" );
    Script::Define( app_define.c_str() );

    StrVec empty;
    Script::SetWrongGlobalObjects( empty );
    Script::SetLoadLibraryCompiler( true );

    int    num = STR_INTERNAL_SCRIPT_MODULES;
    StrVec modules, pragmas;
    ConfigFile->GetSectionKeys( section_modules, modules, true );
    success = true;
    for( auto it = modules.begin(), end = modules.end(); it != end; ++it )
    {
        const string& module_name = *it;

        if( ConfigFile->GetBool( SECTION_SERVER, "VerboseInit", false ) )
            WriteLog( "Load %s module<%s>\n", app_name_lower.c_str(), module_name.c_str() );

        if( !Script::LoadScript( module_name.c_str(), NULL, false, app_prefix.c_str() ) )
        {
            WriteLogF( _FUNC_, " - Unable to load %s script<%s>.\n", app_name_lower.c_str(), module_name.c_str() );
            success = false;
            break;
        }

        asIScriptModule* module = target_engine->GetModule( module_name.c_str(), asGM_ONLY_IF_EXISTS );
        CBytecodeStream  binary;
        if( !module || module->SaveByteCode( &binary ) < 0 )
        {
            WriteLogF( _FUNC_, " - Unable to save bytecode of %s script<%s>.\n", app_name_lower.c_str(), module_name.c_str() );
            success = false;
            break;
        }
        std::vector<asBYTE>& buf = binary.GetBuf();

        // #pragma

        const StrVec& pr = ScriptPreprocessor->GetParsedPragmas();
        for( size_t i = 0, j = pr.size(); i < j; i += 2 )
        {
            bool found = false;
            for( size_t k = 0, l = pragmas.size(); k < l; k += 2 )
            {
                if( pragmas[k] == pr[i] && pragmas[k + 1] == pr[i + 1] )
                {
                    found = true;
                    break;
                }
            }
            if( !found )
            {
                pragmas.push_back( pr[i] );
                pragmas.push_back( pr[i + 1] );
            }
        }

        if( app == APP_TYPE_CLIENT )
        {
            // Add module name and bytecode

            for( auto entryIt = LangPacks.begin(), entryEnd = LangPacks.end(); entryIt != entryEnd; ++entryIt )
            {
                LanguagePack& lang = *entryIt;
                FOMsg&        msg_script = lang.Msg[TEXTMSG_INTERNAL];

                for( int i = 0; i < 10; i++ )
                    msg_script.EraseStr( num + i );
                msg_script.AddStr( num, module_name.c_str() );
                msg_script.AddBinary( num + 1, (uint8*)&buf[0], (uint)buf.size() );
            }
        }
        num += 2;
    }

    if( !success )
    {
        WriteLog( "Load %s modules fail\n", app_name_lower.c_str() );
        ReloadExternalScriptsCleanup( server_engine, target_engine, app_define );
        return false;
    }

    // Imported functions
    if( Script::BindImportedFunctions() )            // returns number of errors
    {
        ReloadExternalScriptsCleanup( server_engine, target_engine, app_define );
        return false;
    }

    if( app == APP_TYPE_CLIENT )
    {
        // Add native dlls to MSG
        int         dll_num = STR_INTERNAL_SCRIPT_DLLS;
        EngineData* ed = (EngineData*)target_engine->GetUserData();
        for( auto it = ed->LoadedDlls.begin(), end = ed->LoadedDlls.end(); it != end; ++it )
        {
            const string& dll_name = (*it).first;
            const string& dll_path = (*it).second.first;

            // Load libraries for all platforms
            // Windows, Linux
            for( int d = 0; d < 2; d++ )
            {
                // Make file name
                const char* extensions[] = { ".dll", ".so" };
                char        fname[MAX_FOPATH];
                Str::Copy( fname, dll_path.c_str() );
                FileManager::EraseExtension( fname );
                Str::Append( fname, extensions[d] );

                // Erase first './'
                if( Str::CompareCount( fname, DIR_SLASH_SD, Str::Length( DIR_SLASH_SD ) ) )
                    Str::EraseInterval( fname, Str::Length( DIR_SLASH_SD ) );

                // Load dll
                FileManager dll;
                if( !dll.LoadFile( fname, -1 ) )
                {
                    if( !d )
                    {
                        WriteLogF( _FUNC_, " - Can't load dll<%s>.\n", dll_name.c_str() );
                        success = false;
                        // break?
                    }
                    continue;
                }

                // Add dll name and binary
                for( auto entryIt = LangPacks.begin(), entryEnd = LangPacks.end(); entryIt != entryEnd; ++entryIt )
                {
                    LanguagePack& lang = *entryIt;
                    FOMsg&        msg_script = lang.Msg[TEXTMSG_INTERNAL];

                    for( int i = 0; i < 10; i++ )
                        msg_script.EraseStr( dll_num + i );
                    msg_script.AddStr( dll_num, fname );
                    msg_script.AddBinary( dll_num + 1, dll.GetBuf(), dll.GetFsize() );
                }
                dll_num += 2;
            }
        }

        if( !success )
        {
            WriteLog( "Load %s extensions fail\n", app_name_lower.c_str() );
            ReloadExternalScriptsCleanup( server_engine, target_engine, app_define );
            return false;
        }
    }

    success = Script::BindReservedFunctions( section_binds, app_name_lower.c_str(), reserved_functions, true );

    // Finish
    ReloadExternalScriptsCleanup( server_engine, target_engine, app_define );

    if( !success )
    {
        WriteLog( "Bind %s functions fail.\n", app_name_lower.c_str() );

        return false;
    }

    if( app == APP_TYPE_CLIENT )
    {
        string bind_config = "[Client binds]\n";
        for( auto it = reserved_functions.begin(), end = reserved_functions.end(); it != end; ++it )
        {
            bind_config += it->first + string( "=" ) + it->second.Target;

            if( it->second.Type == RESERVED_FUNCTION_EXTENSION )
                bind_config += " extension";

            bind_config += "\n";
        }

        // Add config text and pragmas, calculate hash
        for( auto it = LangPacks.begin(), end = LangPacks.end(); it != end; ++it )
        {
            LanguagePack& lang = *it;
            FOMsg&        msg_script = lang.Msg[TEXTMSG_INTERNAL];

            msg_script.EraseStr( STR_INTERNAL_SCRIPT_CONFIG );
            msg_script.AddStr( STR_INTERNAL_SCRIPT_CONFIG, bind_config.c_str() );

            msg_script.EraseStr( STR_INTERNAL_GAME_ENGINE_STAGE );
            msg_script.AddStr( STR_INTERNAL_GAME_ENGINE_STAGE, Str::FormatBuf( "%d", FOCLASSIC_STAGE ) );
            msg_script.EraseStr( STR_INTERNAL_GAME_ENGINE_VERSION );
            msg_script.AddStr( STR_INTERNAL_GAME_ENGINE_VERSION, Str::FormatBuf( "%d", FOCLASSIC_VERSION ) );
            msg_script.EraseStr( STR_INTERNAL_GAME_ENGINE_VERSION_CUSTOM );
            msg_script.AddStr( STR_INTERNAL_GAME_ENGINE_VERSION_CUSTOM, Str::FormatBuf( "%d", FOCLASSIC_VERSION_CUSTOM ) );
            msg_script.EraseStr( STR_INTERNAL_SCRIPT_ENGINE_VERSION );
            msg_script.AddStr( STR_INTERNAL_SCRIPT_ENGINE_VERSION, Str::FormatBuf( "%d", ANGELSCRIPT_VERSION ) );

            for( uint i = 0, j = (uint)pragmas.size(); i < j; i++ )
            {
                msg_script.EraseStr( STR_INTERNAL_SCRIPT_PRAGMAS + i );
                msg_script.AddStr( STR_INTERNAL_SCRIPT_PRAGMAS + i, pragmas[i].c_str() );
            }
            for( uint i = 0, j = 10; i < j; i++ )
                msg_script.EraseStr( STR_INTERNAL_SCRIPT_PRAGMAS + (uint)pragmas.size() + i );

            msg_script.CalculateHash();
        }

        // Disconnect all clients
        ConnectedClientsLocker.Lock();
        for( auto it = ConnectedClients.begin(), end = ConnectedClients.end(); it != end; ++it )
        {
            (*it)->Disconnect();
        }
        ConnectedClientsLocker.Unlock();
    }

    WriteLog( "Reload %s scripts complete.\n", app_name_lower.c_str() );

    return true;
}

void FOServer::ReloadExternalScriptsCleanup( void* server_engine, void* old_engine, const string& old_define )
{
    if( old_engine )
    {
        asIScriptEngine* engine = (asIScriptEngine*)old_engine;
        Script::FinishEngine( engine );
    }

    if( !old_define.empty() )
    {
        Script::Undef( old_define.c_str() );
        Script::Define( "__SERVER" );
    }

    Script::SetWrongGlobalObjects( FOServer::ServerWrongGlobalObjects );
    Script::SetLoadLibraryCompiler( false );

    if( server_engine )
        Script::SetEngine( (asIScriptEngine*)server_engine );
}
