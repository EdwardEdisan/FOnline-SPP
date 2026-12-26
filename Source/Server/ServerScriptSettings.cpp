#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "Ini.h"
#include "Map.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"

using namespace std;

void FOServer::SScriptFunc::Global_SetChosenSendParameter( int index, bool enabled )
{
    if( index < 0 || index >= MAX_PARAMS )
        SCRIPT_ERROR_R( "Invalid index arg." );

    Critter::ParamsChosenSendMask[index] = (enabled ? uint( -1 ) : 0);
}

void FOServer::SScriptFunc::Global_SetSendParameter( int index, bool enabled )
{
    Global_SetSendParameterFunc( index, enabled, NULL );
}

void FOServer::SScriptFunc::Global_SetSendParameterFunc( int index, bool enabled, ScriptString* allow_func )
{
    if( index < 0 )
    {
        index = -index;
        if( index >= SLOT_GROUND )
            SCRIPT_ERROR_R( "Invalid index arg." );

        if( allow_func && allow_func->length() )
        {
            int bind_id = Script::Bind( allow_func->c_str(), "bool %s(uint8,Item&,Critter&,Critter&)", false );
            if( bind_id <= 0 )
                SCRIPT_ERROR_R( "Function not found." );
            Critter::SlotDataSendScript[index] = bind_id;
        }
        else
        {
            Critter::SlotDataSendScript[index] = 0;
        }

        Critter::SlotDataSendEnabled[index] = enabled;
        return;
    }

    if( index >= MAX_PARAMS )
        SCRIPT_ERROR_R( "Invalid index arg." );

    if( allow_func && allow_func->length() )
    {
        int bind_id = Script::Bind( allow_func->c_str(), "int %s(uint,Critter&,Critter&)", false );
        if( bind_id <= 0 )
            SCRIPT_ERROR_R( "Function not found." );
        Critter::ParamsSendScript[index] = bind_id;
    }
    else
    {
        Critter::ParamsSendScript[index] = 0;
    }

    UInt16Vec& vec = Critter::ParamsSend;
    uint16&    count = Critter::ParamsSendCount;
    auto       it = std::find( vec.begin(), vec.end(), index );

    if( enabled )
    {
        if( it != vec.end() )
            SCRIPT_ERROR_R( "Index already enabled." );
        static_assert( MAX_PARAMS <= UINT16_MAX );
        vec.push_back( static_cast<uint16>( index ) );
        std::sort( vec.begin(), vec.end() );
        Critter::ParamsSendMsgLen += sizeof(uint16) + sizeof(int);
    }
    else
    {
        if( it == vec.end() )
            SCRIPT_ERROR_R( "Index already disabled." );
        vec.erase( it );
        Critter::ParamsSendMsgLen -= sizeof(uint16) + sizeof(int);
    }

    count = static_cast<uint16>( vec.size() );
    Critter::ParamsSendEnabled[index] = enabled;
}

bool FOServer::SScriptFunc::Global_SetParameterGetBehaviour( uint index, ScriptString& func_name )
{
    if( index >= MAX_PARAMS )
        SCRIPT_ERROR_R0( "Invalid index arg." );
    Critter::ParamsGetScript[index] = 0;
    if( func_name.length() > 0 )
    {
        int bind_id = Script::Bind( func_name.c_str(), "int %s(Critter&,uint)", false );
        if( bind_id <= 0 )
            SCRIPT_ERROR_R0( "Function not found." );
        Critter::ParamsGetScript[index] = bind_id;
    }
    return true;
}

bool FOServer::SScriptFunc::Global_SetParameterChangeBehaviour( uint index, ScriptString& func_name )
{
    if( index >= MAX_PARAMS )
        SCRIPT_ERROR_R0( "Invalid index arg." );
    Critter::ParamsChangeScript[index] = 0;
    if( func_name.length() > 0 )
    {
        int bind_id = Script::Bind( func_name.c_str(), "void %s(Critter&,uint,int)", false );
        if( bind_id <= 0 )
            SCRIPT_ERROR_R0( "Function not found." );
        Critter::ParamsChangeScript[index] = bind_id;
    }
    return true;
}

bool FOServer::SScriptFunc::Global_SetParameterDialogGetBehaviour( uint index, ScriptString& func_name )
{
    if( index >= MAX_PARAMS )
        SCRIPT_ERROR_R0( "Invalid index arg." );
    Critter::ParamsDialogGetScript[index] = 0;
    if( func_name.length() > 0 )
    {
        int bind_id = Script::Bind( func_name.c_str(), "int %s(Critter@,Critter@,uint)", false );
        if( bind_id <= 0 )
            SCRIPT_ERROR_R0( "Function not found." );
        Critter::ParamsDialogGetScript[index] = bind_id;
    }
    return true;
}

void FOServer::SScriptFunc::Global_AllowSlot( uint8 index, ScriptString& ini_option )
{
    if( index <= SLOT_ARMOR || index == SLOT_GROUND )
        SCRIPT_ERROR_R( "Invalid index arg." );
    if( !ini_option.length() )
        SCRIPT_ERROR_R( "Ini string is empty." );
    Critter::SlotEnabled[index] = true;
}

void FOServer::SScriptFunc::Global_SetRegistrationParam( uint index, bool enabled )
{
    if( index >= MAX_PARAMS )
        SCRIPT_ERROR_R( "Invalid index arg." );
    Critter::ParamsRegEnabled[index] = enabled;
}

uint FOServer::SScriptFunc::Global_GetAngelScriptProperty( int property )
{
    asIScriptEngine* engine = Script::GetEngine();
    if( !engine )
        SCRIPT_ERROR_R0( "Can't get engine." );
    return (uint)engine->GetEngineProperty( (asEEngineProp)property );
}

bool FOServer::SScriptFunc::Global_SetAngelScriptProperty( int property, uint value )
{
    asIScriptEngine* engine = Script::GetEngine();
    if( !engine )
        SCRIPT_ERROR_R0( "Can't get engine." );
    int result = engine->SetEngineProperty( (asEEngineProp)property, value );
    if( result < 0 )
        SCRIPT_ERROR_R0( "Invalid data. Property not setted." );
    return true;
}
