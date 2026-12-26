#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "Map.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "Vars.h"

using namespace std;

int* FOServer::SScriptFunc::DataRef_Index( CritterPtr& cr, uint index )
{
    static int dummy = 0;
    if( cr->IsNotValid )
        SCRIPT_ERROR_RX( "This nulltptr.", &dummy );
    if( index >= MAX_PARAMS )
        SCRIPT_ERROR_RX( "Invalid index arg.", &dummy );
    uint data_index = static_cast<uint>( &cr - cr->ThisPtr );
    if( Critter::ParametersOffset[data_index] )
        index += Critter::ParametersMin[data_index];
    if( index < Critter::ParametersMin[data_index] )
        SCRIPT_ERROR_RX( "Index is less than minimum.", &dummy );
    if( index > Critter::ParametersMax[data_index] )
        SCRIPT_ERROR_RX( "Index is greater than maximum.", &dummy );
    cr->ChangeParam( index );
    return &cr->Data.Params[index];
}

int FOServer::SScriptFunc::DataVal_Index( CritterPtr& cr, uint index )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nulltptr." );
    if( index >= MAX_PARAMS )
        SCRIPT_ERROR_R0( "Invalid index arg." );
    uint data_index = static_cast<uint>( &cr - cr->ThisPtr );
    if( Critter::ParametersOffset[data_index] )
        index += Critter::ParametersMin[data_index];
    if( index < Critter::ParametersMin[data_index] )
        SCRIPT_ERROR_R0( "Index is less than minimum." );
    if( index > Critter::ParametersMax[data_index] )
        SCRIPT_ERROR_R0( "Index is greater than maximum." );
    return cr->GetParam( index );
}

GameVar* FOServer::SScriptFunc::Global_GetGlobalVar( uint16 tvar_id )
{
    GameVar* gvar = VarMngr.GetVar( tvar_id, 0, 0, true );
    if( !gvar )
        SCRIPT_ERROR_R0( "Global var not found." );
    return gvar;
}

GameVar* FOServer::SScriptFunc::Global_GetLocalVar( uint16 tvar_id, uint master_id )
{
    if( !master_id )
        SCRIPT_ERROR_R0( "Master id is zero." );
    GameVar* lvar = VarMngr.GetVar( tvar_id, master_id, 0, true );
    if( !lvar )
        SCRIPT_ERROR_R0( "Local var not found." );
    return lvar;
}

GameVar* FOServer::SScriptFunc::Global_GetUnicumVar( uint16 tvar_id, uint master_id, uint slave_id )
{
    if( !master_id )
        SCRIPT_ERROR_R0( "Master id is zero." );
    if( !slave_id )
        SCRIPT_ERROR_R0( "Slave id is zero." );
    GameVar* uvar = VarMngr.GetVar( tvar_id, master_id, slave_id, true );
    if( !uvar )
        SCRIPT_ERROR_R0( "Unicum var not found." );
    return uvar;
}

bool FOServer::SScriptFunc::Global_SetAnyData( ScriptString& name, ScriptArray& data )
{
    if( !name.length() )
        SCRIPT_ERROR_R0( "Name arg length is zero." );
    uint data_size_bytes = data.GetSize() * data.GetElementSize();
    return SetAnyData( name.c_std_str(), data_size_bytes ? (uint8*)data.At( 0 ) : NULL, data_size_bytes );
}

bool FOServer::SScriptFunc::Global_SetAnyDataSize( ScriptString& name, ScriptArray& data, uint data_size )
{
    if( !name.length() )
        SCRIPT_ERROR_R0( "Name arg length is zero." );
    uint element_size = data.GetElementSize();
    uint data_size_bytes = data_size * element_size;
    uint real_data_size_bytes = data.GetSize() * element_size;
    if( real_data_size_bytes < data_size_bytes )
        SCRIPT_ERROR_R0( "Array length is less than data size in bytes arg." );
    return SetAnyData( name.c_std_str(), data_size_bytes ? (uint8*)data.At( 0 ) : NULL, data_size_bytes );
}

bool FOServer::SScriptFunc::Global_GetAnyData( ScriptString& name, ScriptArray& data )
{
    if( !name.length() )
        SCRIPT_ERROR_R0( "Name arg length is zero." );
    return GetAnyData( name.c_std_str(), data );
}

bool FOServer::SScriptFunc::Global_IsAnyData( ScriptString& name )
{
    if( !name.length() )
        SCRIPT_ERROR_R0( "Name arg length is zero." );
    return IsAnyData( name.c_std_str() );
}

void FOServer::SScriptFunc::Global_EraseAnyData( ScriptString& name )
{
    if( !name.length() )
        SCRIPT_ERROR_R( "Name arg length is zero." );
    EraseAnyData( name.c_std_str() );
}
