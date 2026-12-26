#include "Core.h"
#include "App.h"

#include <preprocessor.h>

#include "ConfigFile.h"
#include "Critter.h"
#include "Debugger.h"
#include "FileSystem.h"
#include "Ini.h"
#include "Log.h"
#include "Map.h"
#include "Server.h"
#include "Script.h"
#include "ScriptBind.h"
#include "ScriptMemoryAudit.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "Text.h"
#include "Vars.h"
#include "Version.h"

using namespace std;


// Keep the returned pointer aligned to 16 bytes on Win64.
static const size_t ASHeaderWords = sizeof(size_t) == 8 ? 2 : 1;

void* ASDebugMalloc( size_t size )
{
    if( size > SIZE_MAX - ASHeaderWords * sizeof(size_t) )
        return NULL;
    size += ASHeaderWords * sizeof(size_t);
    size_t* ptr = (size_t*)malloc( size );
    if( !ptr )
        return NULL;
    *ptr = size;
    MEMORY_PROCESS( MEMORY_ANGEL_SCRIPT, (int)size );
    return ptr + ASHeaderWords;
}

void ASDebugFree( void* ptr )
{
    if( !ptr )
        return;
    size_t* ptr_ = (size_t*)ptr - ASHeaderWords;
    size_t  size = *ptr_;
    MEMORY_PROCESS( MEMORY_ANGEL_SCRIPT, -(int)size );
    free( ptr_ );
}

static bool               ASDbgMemoryCanWork = false;
static THREAD bool        ASDbgMemoryInUse = false;
static map<void*, string> ASDbgMemoryPtr;
static char               ASDbgMemoryBuf[1024];
static Mutex              ASDbgMemoryLocker;

void* ASDeepDebugMalloc( size_t size )
{
    if( size > SIZE_MAX - ASHeaderWords * sizeof(size_t) )
        return NULL;
    size += ASHeaderWords * sizeof(size_t);
    size_t* ptr = (size_t*)malloc( size );
    if( !ptr )
        return NULL;
    *ptr = size;

    if( ASDbgMemoryCanWork && !ASDbgMemoryInUse )
    {
        SCOPE_LOCK( ASDbgMemoryLocker );
        ASDbgMemoryInUse = true;
        const char* module = Script::GetActiveModuleName();
        const char* func = Script::GetActiveFuncName();
        Str::Format( ASDbgMemoryBuf, "AS : %s : %s", module ? module : "<nullptr>", func ? func : "<nullptr>" );
        MEMORY_PROCESS_STR( ASDbgMemoryBuf, (int)size );
        ASDbgMemoryPtr.insert( PAIR( ptr, string( ASDbgMemoryBuf ) ) );
        ASDbgMemoryInUse = false;
    }
    MEMORY_PROCESS( MEMORY_ANGEL_SCRIPT, (int)size );

    return ptr + ASHeaderWords;
}

void ASDeepDebugFree( void* ptr )
{
    if( !ptr )
        return;
    size_t* ptr_ = (size_t*)ptr - ASHeaderWords;
    size_t  size = *ptr_;

    if( ASDbgMemoryCanWork )
    {
        SCOPE_LOCK( ASDbgMemoryLocker );
        auto it = ASDbgMemoryPtr.find( ptr_ );
        if( it != ASDbgMemoryPtr.end() )
        {
            MEMORY_PROCESS_STR( (*it).second.c_str(), -(int)size );
            ASDbgMemoryPtr.erase( it );
        }
    }
    MEMORY_PROCESS( MEMORY_ANGEL_SCRIPT, -(int)size );

    free( ptr_ );
}

static bool auditScriptMemory = false;

bool FOServer::InitScriptSystem()
{
    bool success = true;

    WriteLog( "Script system initialization...\n" );

    // Memory debugging
    #ifdef MEMORY_DEBUG
    auditScriptMemory = ConfigFile->GetBool( SECTION_SERVER, "ScriptMemoryAudit", false );
    if( auditScriptMemory )
    {
        if( asSetGlobalMemoryFunctions( ScriptMemoryAudit::Allocate, ScriptMemoryAudit::Free ) < 0 )
            return false;
    }
    else if( MemoryDebugLevel >= 2 )
        asSetGlobalMemoryFunctions( ASDeepDebugMalloc, ASDeepDebugFree );
    else if( MemoryDebugLevel >= 1 )
        asSetGlobalMemoryFunctions( ASDebugMalloc, ASDebugFree );
    else
        asSetGlobalMemoryFunctions( malloc, free );
    #endif

    // Init
    if( !Script::Init( false, APP_TYPE_SERVER ) )
    {
        WriteLog( "Script system initialization... failed\n" );
        return false;
    }
    Script::SetScriptsPath( PATH_SERVER_SCRIPTS );

    // Wrong global objects
    ServerWrongGlobalObjects.push_back( "Critter@" );
    ServerWrongGlobalObjects.push_back( "Critter@[]" );
    ServerWrongGlobalObjects.push_back( "Item@" );
    ServerWrongGlobalObjects.push_back( "Item@[]" );
    ServerWrongGlobalObjects.push_back( "Map@" );
    ServerWrongGlobalObjects.push_back( "Map@[]" );
    ServerWrongGlobalObjects.push_back( "Location@" );
    ServerWrongGlobalObjects.push_back( "Location@[]" );
    ServerWrongGlobalObjects.push_back( "GameVar@" );
    ServerWrongGlobalObjects.push_back( "GameVar@[]" );
    ServerWrongGlobalObjects.push_back( "CraftItem@" );
    ServerWrongGlobalObjects.push_back( "CraftItem@[]" );
    Script::SetWrongGlobalObjects( ServerWrongGlobalObjects );

    // Bind vars and functions, see ScriptBind.cpp
    asIScriptEngine* engine = Script::GetEngine();
    if( !Script::RegisterAll( engine, APP_TYPE_SERVER ) )
    {
        WriteLog( "Script system initialization... failed\n" );
        return false;
    }

    // Load scripts configuration
    Ini* scripts_cfg = new Ini();
    scripts_cfg->KeepKeysOrder = true;

    success = true;

    if( success && !scripts_cfg->LoadFile( FileManager::GetFullPath( FILENAME_SCRIPTS_CONFIG, PATH_SERVER_SCRIPTS ) ) )
    {
        WriteLog( "Scripts config file<%s> cannot be loaded\n", FileManager::GetFullPath( FILENAME_SCRIPTS_CONFIG, PATH_SERVER_SCRIPTS ) );
        success = false;
    }

    if( success && !Script::LoadConfigFile( scripts_cfg, ConfigFile, SECTION_SERVER_SCRIPTS_MODULES, SECTION_SERVER_SCRIPTS_BINDS ) )
    {
        WriteLog( "Script system initialization... failed\n" );
        success = false;
    }

    delete scripts_cfg;
    if( !success )
        return false;

    Script::Undef( NULL );     // undef all
    Script::DefineVersion();
    Script::Define( "__SERVER" );

    // Load script modules
    if( !Script::ReloadScripts( SECTION_SERVER_SCRIPTS_MODULES, "server", false ) )
    {
        Script::Finish();
        WriteLog( "Reload scripts fail.\n" );
        return false;
    }

    // Bind game functions
    ReservedFunctionsMap reserved_functions = GetServerFunctionsMap();
    if( !Script::BindReservedFunctions( SECTION_SERVER_SCRIPTS_BINDS, "server", reserved_functions ) )
    {
        Script::Finish();
        WriteLog( "Bind game functions fail.\n" );
        return false;
    }

    // Verify critical variables
    if( GameOpt.ApRegeneration == 0 )
    {
        Script::Finish();
        WriteLog( "Script system initialization... failed\n" );
        WriteLog( "Game option 'ApRegeneration' cannot be 0\n" );       // division by zero

        return false;
    }
    ASDbgMemoryCanWork = true;
    if( auditScriptMemory )
        ScriptMemoryAudit::Report( "ready" );
    WriteLog( "Script system initialization... complete.\n" );
    return true;
}

void FOServer::FinishScriptSystem()
{
    WriteLog( "Script system finish...\n" );
    if( auditScriptMemory )
        ScriptMemoryAudit::Report( "beforeFinish" );
    Script::Finish();
    if( auditScriptMemory )
        ScriptMemoryAudit::Report( "afterFinish", true );
    WriteLog( "Script system finish... complete\n" );
}

void FOServer::ScriptSystemUpdate()
{
    Script::SetRunTimeout( GameOpt.ScriptRunSuspendTimeout, GameOpt.ScriptRunMessageTimeout );
}

bool FOServer::DialogScriptDemand( DemandResult& demand, Critter* master, Critter* slave )
{
    if( !Script::PrepareContext( demand.ParamId, _FUNC_, master->GetInfo() ) )
        return 0;
    Script::SetArgObject( master );
    Script::SetArgObject( slave );
    for( int i = 0; i < demand.ValuesCount; i++ )
        Script::SetArgUInt( demand.ValueExt[i] );
    if( Script::RunPrepared() )
        return Script::GetReturnedBool();
    return false;
}

uint FOServer::DialogScriptResult( DemandResult& result, Critter* master, Critter* slave )
{
    if( !Script::PrepareContext( result.ParamId, _FUNC_, Str::FormatBuf( "Critter<%s>, func<%s>", master->GetInfo(), Script::GetBindFuncName( result.ParamId ).c_str() ) ) )
        return 0;
    Script::SetArgObject( master );
    Script::SetArgObject( slave );
    for( int i = 0; i < result.ValuesCount; i++ )
        Script::SetArgUInt( result.ValueExt[i] );
    if( Script::RunPrepared() && result.RetValue )
        return Script::GetReturnedUInt();
    return 0;
}

int FOServer::DialogGetParam( Critter* master, Critter* slave, uint index )
{
    if( Critter::ParamsDialogGetScript[index] && Script::PrepareContext( Critter::ParamsDialogGetScript[index], _FUNC_, "" ) )
    {
        Script::SetArgObject( master );
        Script::SetArgObject( slave );
        Script::SetArgUInt( index );
        if( Script::RunPrepared() )
            return Script::GetReturnedUInt();
    }
    return master->GetParam( index );
}

/************************************************************************/
/* Wrapper functions                                                    */
/************************************************************************/

string FOServer::SScriptFunc::ScriptLastError = "No errors.";
ScriptString* FOServer::SScriptFunc::Global_GetLastError()
{
    return new ScriptString( ScriptLastError );
}
