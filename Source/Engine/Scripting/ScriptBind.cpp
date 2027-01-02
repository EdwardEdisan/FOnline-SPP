#include "Core.h"
#include "WorldCombat.h"
#include "WorldClock.h"

#include <angelscript.h>

#include "App.h"
#include "DynamicLibrary.h"
#include "GameOptions.h"
#include "Log.h"
#include "Random.h"
#include "ScriptBind.h"
#include "ScriptUtils.h"

using namespace std;

// "copy" macros related to registration
// redefined during dummy registration

#define focFUNCTION( func )                        asFUNCTION( func )
#define focMETHOD( clas, member )                  asMETHOD( clas, member )
#define focMETHODPR( clas, member, decl, ret )     asMETHODPR( clas, member, decl, ret )
#define focSIZEOF( obj )                           sizeof(obj)
#define focOFFSET( clas, member )                  asOFFSET( clas, member )

#if defined (FOCLASSIC_CLIENT)
# include "Client.h"
# define BIND_CLIENT
# define BIND_CLASS                                FOClient::SScriptFunc::
#elif defined (FOCLASSIC_MAPPER)
# include "Mapper.h"
# define BIND_MAPPER
# define BIND_CLASS                                FOMapper::SScriptFunc::
#elif defined (FOCLASSIC_SERVER)
# include "Map.h"
# include "Server.h"
# define BIND_SERVER
# define BIND_CLASS                                FOServer::SScriptFunc::
#elif defined (FOCLASSIC_SCRIPT_COMPILER)
# define BIND_DUMMY

// change the meaning of selected AS macros
// allows dummy registration without preparing dummy structures

static const asSFuncPtr DummyFunction = asFUNCTION( 0 );
# undef focFUNCTION
# undef focMETHOD
# undef focMETHODPR
# define focFUNCTION( func )                       DummyFunction
# define focMETHOD( clas, method )                 DummyFunction
# define focMETHODPR( clas, method, decl, ret )    DummyFunction

struct DummyClass
{
    uint DummyMember;
};
static const size_t DummyClassSize = sizeof(DummyClass);
static DummyClass   DummyObject;
# undef focSIZEOF
# undef focOFFSET
# define focSIZEOF( obj )                          DummyClassSize
# define focOFFSET( clas, method )                 ++ DummyObject.DummyMember
#endif

// keep dummy registration in own namespace
// allows real and dummy registration to co-exists within same application using "same" functions

#if !defined (BIND_DUMMY)
# define BIND_NAMESPACE_BEGIN                      namespace Script
# define BIND_NAMESPACE_END
namespace ScriptBind = Script;
#else
# define BIND_NAMESPACE_BEGIN                      namespace Script { namespace BindDummy
# define BIND_NAMESPACE_END                        }
namespace ScriptBind = Script::BindDummy;
#endif

BIND_NAMESPACE_BEGIN
{
    bool BindSuccess = true;

    bool BindChecks( asIScriptEngine* engine )
    {
        if( BindSuccess && !engine )
        {
            BindSuccess = false;
            WriteLog( "BIND ERROR : no engine\n" );
        }

        return BindSuccess;
    }
}
BIND_NAMESPACE_END

bool ScriptBind::SetEngineProperty( asIScriptEngine* engine, asEEngineProp property, asPWORD value )
{
    if( !BindChecks( engine ) )
        return false;

    int result = engine->SetEngineProperty( property, value );
    if( result >= 0 )
    {
        // TODO ScriptBind postprocess
    }
    else
    {
        WriteLog( "BIND ERROR : %s : %u : %s\n", _FUNC_, property, Script::GetASReturnCode( result ) );
        BindSuccess = false;
    }

    return BindSuccess;
}

bool ScriptBind::RegisterGlobalProperty( asIScriptEngine* engine, const string& declaration, void* pointer )
{
    if( !BindChecks( engine ) )
        return false;

    int result = engine->RegisterGlobalProperty( declaration.c_str(), pointer );
    if( result >= 0 )
    {
        // TODO ScriptBind postprocess
    }
    else
    {
        WriteLog( "BIND ERROR : %s : %s : %s\n", _FUNC_, declaration.c_str(), Script::GetASReturnCode( result ) );
        BindSuccess = false;
    }

    return BindSuccess;
}

/* asCALL_CDECL */
bool ScriptBind::RegisterGlobalFunction( asIScriptEngine* engine, const string& declaration, const asSFuncPtr& function, asDWORD callConv, void* auxiliary /* = 0 */ )
{
    if( !BindChecks( engine ) )
        return false;

    int result = engine->RegisterGlobalFunction( declaration.c_str(), function, callConv, auxiliary );
    if( result >= 0 ) // function id
    {
        // TODO ScriptBind postprocess
    }
    else
    {
        WriteLog( "BIND ERROR : %s : %s : %s\n", _FUNC_, declaration.c_str(), Script::GetASReturnCode( result ) );
        BindSuccess = false;
    }

    return BindSuccess;
}

bool ScriptBind::RegisterObjectType( asIScriptEngine* engine, const string& object, int byteSize, asDWORD flags )
{
    if( !BindChecks( engine ) )
        return false;

    int result = engine->RegisterObjectType( object.c_str(), byteSize, flags );
    if( result >= 0 ) // type id
    {
        // TODO ScriptBind postprocess
    }
    else
    {
        WriteLog( "BIND ERROR : %s : %s : %s\n", _FUNC_, object.c_str(), Script::GetASReturnCode( result ) );
        BindSuccess = false;
    }

    return BindSuccess;
}

bool ScriptBind::RegisterObjectBehaviour( asIScriptEngine* engine, const string& object, asEBehaviours behaviour, const string& declaration, const asSFuncPtr& function, asDWORD callConv, void* objForThisCall /* = 0 */  )
{
    if( !BindChecks( engine ) )
        return false;

    int result = engine->RegisterObjectBehaviour( object.c_str(), behaviour, declaration.c_str(), function, callConv, objForThisCall );
    if( result >= 0 ) // function id
    {
        // TODO ScriptBind postprocess
    }
    else
    {
        WriteLog( "BIND ERROR : %s : %s %s : %s\n", _FUNC_, object.c_str(), declaration.c_str(), Script::GetASReturnCode( result ) );
        BindSuccess = false;
    }

    return BindSuccess;
}

bool ScriptBind::RegisterObjectProperty( asIScriptEngine* engine, const string& object, const string& declaration, size_t byteOffset )
{
    if( !BindChecks( engine ) )
        return false;

    // AngelScript 2.27 stores property offsets in a signed 16-bit bytecode operand.
    if( byteOffset > INT16_MAX )
    {
        WriteLog( "BIND ERROR : %s : %s %s : property offset out of range\n", _FUNC_, object.c_str(), declaration.c_str() );
        BindSuccess = false;
        return false;
    }

    int result = engine->RegisterObjectProperty( object.c_str(), declaration.c_str(), static_cast<int>( byteOffset ) );
    if( result >= 0 )
    {
        // TODO ScriptBind postprocess
    }
    else
    {
        WriteLog( "BIND ERROR : %s : %s %s : %s\n", _FUNC_, object.c_str(), declaration.c_str(), Script::GetASReturnCode( result ) );
        BindSuccess = false;
    }

    return BindSuccess;
}

/* asCALL_CDECL_OBJFIRST */
bool ScriptBind::RegisterObjectMethod( asIScriptEngine* engine, const string& object, const string& declaration, const asSFuncPtr& function, asDWORD callConv )
{
    if( !BindChecks( engine ) )
        return false;

    int result = engine->RegisterObjectMethod( object.c_str(), declaration.c_str(), function, callConv );
    if( result >= 0 ) // function id
    {
        // TODO ScriptBind postprocess
    }
    else
    {
        WriteLog( "BIND ERROR : %s : %s %s : %s\n", _FUNC_, object.c_str(), declaration.c_str(), Script::GetASReturnCode( result ) );
        BindSuccess = false;
    }

    return BindSuccess;
}

// Compile every group with the same role macros and registration state.
BIND_NAMESPACE_BEGIN
{
#include "Bindings/Types.inl"
#include "Bindings/GlobalProperties.inl"
#include "Bindings/GlobalFunctions.inl"
#include "Bindings/CraftItem.inl"
#include "Bindings/Critters.inl"
#include "Bindings/Data.inl"
#include "Bindings/Items.inl"
#include "Bindings/World.inl"
#include "Bindings/Mapper.inl"
#include "Bindings/NpcPlanes.inl"
#include "Bindings/ProtoItems.inl"
#include "Bindings/Scenery.inl"
#include "Bindings/Synchronization.inl"
}
BIND_NAMESPACE_END

bool ScriptBind::RegisterAll( asIScriptEngine* engine, const uint8& app )
{
    if( !BindChecks( engine ) )
        return false;

    //
    // - both checks must pass before using any registration function:
    //   #ifdef - filters real registration
    //   if()   - filters dummy registration
    //
    // - for real registration, 'app' argument is always related to current application
    //   for dummy registration, it defines which application is being simulated
    //
    // - keep each type inside its own #ifdef+if() block
    //
    // - registration order
    //   forward registration of all types, alphabetically
    //   global properties, available for all applications
    //   global properties, available for selected applications
    //   global functions, available for all applications (including ASCompiler)
    //   global functions, available for all applications (excluding ASCompiler)
    //   global functions, available for selected applications
    //   types, alphabetically
    //     global functions related to type
    //     type properties
    //     type methods
    //
    // - registration macros
    //   if type/function/property/method will be available in ASCompiler: use asFUNCTION, asOFFSET, etc.
    //   in other case: use focFUNCTION, focOFFSET, etc.
    //

    //
    // Configuration
    //

    SetEngineProperty( engine, asEP_ALLOW_UNSAFE_REFERENCES, true );
    SetEngineProperty( engine, asEP_OPTIMIZE_BYTECODE, true );
    SetEngineProperty( engine, asEP_USE_CHARACTER_LITERALS, true );
    SetEngineProperty( engine, asEP_SCRIPT_SCANNER, 1 );    // 0 = ASCII, 1 = UTF8
    SetEngineProperty( engine, asEP_AUTO_GARBAGE_COLLECT, false );
    SetEngineProperty( engine, asEP_ALWAYS_IMPL_DEFAULT_CONSTRUCT, true  );
    SetEngineProperty( engine, asEP_COMPILER_WARNINGS, 1 ); // 0 = dismiss, 1 = emit, 2 = treat as error

    SetEngineProperty( engine, asEP_MEMBER_INIT_MODE, 0 );
    SetEngineProperty( engine, asEP_PROPERTY_ACCESSOR_MODE, 2 );
    #if ANGELSCRIPT_VERSION >= 22900
    # pragma TODO("asCALL_THISCALL_OBJFIRST")
    #endif

    #if ANGELSCRIPT_VERSION >= 23000
    # pragma TODO("asEP_DISALLOW_EMPTY_LIST_ELEMENTS")
    #endif

    #if ANGELSCRIPT_VERSION >= 23200
    # pragma TODO("asEP_MAX_NESTED_CALLS")
    #endif

    #if defined (BIND_DUMMY)
    DummyObject.DummyMember = 0;
    // AS docs recommends to skip global vars initialization after script is built
    SetEngineProperty( engine, asEP_INIT_GLOBAL_VARS_AFTER_BUILD, false );
    #endif

    BindTypes( engine, app );
    BindGlobalProperties( engine, app );
    BindGlobalFunctions( engine, app );
    BindCraftItem( engine, app );
    BindCritters( engine, app );
    BindData( engine, app );
    BindItems( engine, app );
    BindWorld( engine, app );
    BindMapper( engine, app );
    BindNpcPlanes( engine, app );
    BindProtoItems( engine, app );
    BindScenery( engine, app );
    BindSynchronization( engine, app );

    return BindSuccess;
}
