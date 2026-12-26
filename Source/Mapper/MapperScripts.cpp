#include "Core.h"

#include "App.h"
#include "ConfigFile.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "Ini.h"
#include "Log.h"
#include "Mapper.h"
#include "Script.h"
#include "ScriptBind.h"
#include "ScriptPragmas.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"

using namespace std;

void FOMapper::InitScriptSystem()
{
    WriteLog( "Script system initialization...\n" );

    // Init
    if( !Script::Init( false, APP_TYPE_MAPPER ) )
    {
        WriteLog( "Script system initialization fail.\n" );
        return;
    }

    // Bind vars and functions, see ScriptBind.cpp
    asIScriptEngine* engine = Script::GetEngine();
    Script::RegisterAll( engine, APP_TYPE_MAPPER );

    // Load scripts
    FileManager::SetDataPath( GameOpt.ServerPath.c_str() );
    Script::SetScriptsPath( PATH_SERVER_SCRIPTS );

    Ini* scripts_cfg = new Ini();
    scripts_cfg->KeepKeysOrder = true;

    if( scripts_cfg->LoadFile( FileManager::GetFullPath( FILENAME_SCRIPTS_CONFIG, PATH_SERVER_SCRIPTS ) ) &&
        Script::LoadConfigFile( scripts_cfg, ConfigFile, SECTION_MAPPER_SCRIPTS_MODULES, SECTION_MAPPER_SCRIPTS_BINDS ) )
    {
        // Load script modules
        Script::Undef( NULL );
        Script::DefineVersion();
        Script::Define( "__MAPPER" );
        Script::ReloadScripts( SECTION_MAPPER_SCRIPTS_MODULES, "mapper", false, "MAPPER_" );

        // Bind game functions
        ReservedFunctionsMap reserved_functions = GetMapperFunctionsMap();
        Script::BindReservedFunctions( SECTION_MAPPER_SCRIPTS_BINDS, "mapper", reserved_functions );

        WriteLog( "Script system initialization complete.\n" );
    }
    delete scripts_cfg;
    FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );
}

void FOMapper::FinishScriptSystem()
{
    Script::Finish();
    memzero( &MapperFunctions, sizeof(MapperFunctions) );
}

void FOMapper::RunStartScript()
{
    if( MapperFunctions.Start && Script::PrepareContext( MapperFunctions.Start, _FUNC_, "Mapper" ) )
        Script::RunPrepared();
}

void FOMapper::DrawIfaceLayer( uint layer )
{
    if( MapperFunctions.RenderIface && Script::PrepareContext( MapperFunctions.RenderIface, _FUNC_, "Mapper" ) )
    {
        SpritesCanDraw = true;
        Script::SetArgUInt( layer );
        Script::RunPrepared();
        SpritesCanDraw = false;
    }
}
