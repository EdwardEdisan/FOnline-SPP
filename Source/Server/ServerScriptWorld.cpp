#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "CritterType.h"
#include "Log.h"
#include "Map.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "Text.h"

using namespace std;

void FOServer::SScriptFunc::Global_DeleteNpc( Critter* npc )
{
    if( npc->IsNotValid )
        SCRIPT_ERROR_R( "Npc arg nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R( "Critter is not npc." );
    CrMngr.CritterToGarbage( npc );
}

void FOServer::SScriptFunc::Global_GetProtoCritter( uint16 proto_id, ScriptArray& data )
{
    CritData* data_ = CrMngr.GetProto( proto_id );
    if( !data_ )
        SCRIPT_ERROR_R( "Proto critter not found." );
    IntVec data__;
    data__.resize( MAX_PARAMS );
    memcpy( &data__[0], data_->Params, sizeof(data_->Params) );
    Script::AppendVectorToArray( data__, &data );
}

CraftItem* FOServer::SScriptFunc::Global_GetCraftItem( uint num )
{
    return MrFixit.GetCraft( num );
}

Critter* FOServer::SScriptFunc::Global_GetCritter( uint crid )
{
    if( !crid )
        return NULL;          // SCRIPT_ERROR_R0("Critter id arg is zero.");
    return CrMngr.GetCritter( crid, true );
}

Critter* FOServer::SScriptFunc::Global_GetPlayer( ScriptString& name )
{
    uint len_utf8 = Str::LengthUTF8( name.c_str() );
    if( len_utf8 < MIN_NAME || len_utf8 < GameOpt.MinNameLength )
        return NULL;
    if( len_utf8 > MAX_NAME || len_utf8 > GameOpt.MaxNameLength )
        return NULL;

    return CrMngr.GetPlayer( name.c_str(), true );
}

uint FOServer::SScriptFunc::Global_GetPlayerId( ScriptString& name )
{
    uint len_utf8 = Str::LengthUTF8( name.c_str() );
    if( len_utf8 < MIN_NAME || len_utf8 < GameOpt.MinNameLength )
        return 0;                                               // SCRIPT_ERROR_R0("Name length is less than minimum.");
    if( len_utf8 > MAX_NAME || len_utf8 > GameOpt.MaxNameLength )
        return 0;                                               // SCRIPT_ERROR_R0("Name length is greater than maximum.");

    SCOPE_LOCK( ClientsDataLocker );
    ClientData* data = GetClientData( name.c_str() );
    if( !data )
        return 0;           // SCRIPT_ERROR_R0("Player not found.");
    return data->ClientId;
}

ScriptString* FOServer::SScriptFunc::Global_GetPlayerName( uint id )
{
    if( !id )
        return NULL;         // SCRIPT_ERROR_RX("Id arg is zero.",new CScriptString(""));

    SCOPE_LOCK( ClientsDataLocker );
    ClientData* data = GetClientData( id );
    if( !data )
        return NULL;           // SCRIPT_ERROR_RX("Player not found.",new CScriptString(""));
    return new ScriptString( data->ClientName );
}

uint FOServer::SScriptFunc::Global_GetGlobalMapCritters( uint16 wx, uint16 wy, uint radius, int find_type, ScriptArray* critters )
{
    CrVec critters_;
    CrMngr.GetGlobalMapCritters( wx, wy, radius, find_type, critters_, true );
    if( critters )
        Script::AppendVectorToArrayRef( critters_, critters );
    return (uint)critters_.size();
}

uint FOServer::SScriptFunc::Global_GetAllPlayers( ScriptArray* players )
{
    ClVec players_;
    CrVec players__;
    CrMngr.GetCopyPlayers( players_, true );
    players__.reserve( players_.size() );
    for( auto it = players_.begin(), end = players_.end(); it != end; ++it )
    {
        Critter* player_ = *it;
        if( !player_->IsNotValid && player_->IsPlayer() )
            players__.push_back( player_ );
    }
    if( !players__.size() )
        return 0;
    if( players )
        Script::AppendVectorToArrayRef<Critter*>( players__, players );
    return (uint)players__.size();
}

uint FOServer::SScriptFunc::Global_GetRegisteredPlayers( ScriptArray* ids, ScriptArray* names )
{
    if( ClientsData.size() > UINT32_MAX )
    {
        WriteLogF( _FUNC_, " - Player count exceeds the script API limit.\n" );
        return 0;
    }
    if( ids || names )
    {
        UIntVec               ids_;
        vector<ScriptString*> names_;
        for( auto it = ClientsData.begin(), end = ClientsData.end(); it != end; ++it )
        {
            ClientData data = *it;
            ids_.push_back( data.ClientId );
            names_.push_back( new ScriptString( data.ClientName ) );
        }

        if( !ids_.size() )
            return 0;

        if( ids )
            Script::AppendVectorToArray<uint>( ids_, ids );
        if( names )
            Script::AppendVectorToArrayRef<ScriptString*>( names_, names );

        return static_cast<uint>( ids_.size() );
    }

    return static_cast<uint>( ClientsData.size() );
}

uint FOServer::SScriptFunc::Global_GetAllNpc( uint16 pid, ScriptArray* npc )
{
    PcVec npcs;
    CrVec npcs_;
    CrMngr.GetCopyNpcs( npcs, true );
    npcs_.reserve( npcs.size() );
    for( auto it = npcs.begin(), end = npcs.end(); it != end; ++it )
    {
        Npc* npc_ = *it;
        if( !npc_->IsNotValid && (!pid || pid == npc_->GetProtoId() ) )
            npcs_.push_back( npc_ );
    }
    if( !npcs_.size() )
        return 0;
    if( npc )
        Script::AppendVectorToArrayRef<Critter*>( npcs_, npc );
    return (uint)npcs_.size();
}

bool FOServer::SScriptFunc::Global_IsCritterCanWalk( uint cr_type )
{
    if( !CritType::IsEnabled( cr_type ) )
        SCRIPT_ERROR_R0( "Invalid critter type arg." );
    return CritType::IsCanWalk( cr_type );
}

bool FOServer::SScriptFunc::Global_IsCritterCanRun( uint cr_type )
{
    if( !CritType::IsEnabled( cr_type ) )
        SCRIPT_ERROR_R0( "Invalid critter type arg." );
    return CritType::IsCanRun( cr_type );
}

bool FOServer::SScriptFunc::Global_IsCritterCanRotate( uint cr_type )
{
    if( !CritType::IsEnabled( cr_type ) )
        SCRIPT_ERROR_R0( "Invalid critter type arg." );
    return CritType::IsCanRotate( cr_type );
}

bool FOServer::SScriptFunc::Global_IsCritterCanAim( uint cr_type )
{
    if( !CritType::IsEnabled( cr_type ) )
        SCRIPT_ERROR_R0( "Invalid critter type arg." );
    return CritType::IsCanAim( cr_type );
}

bool FOServer::SScriptFunc::Global_IsCritterCanArmor( uint cr_type )
{
    if( !CritType::IsEnabled( cr_type ) )
        SCRIPT_ERROR_R0( "Invalid critter type arg." );
    return CritType::IsCanArmor( cr_type );
}

bool FOServer::SScriptFunc::Global_IsCritterAnim1( uint cr_type, uint index )
{
    if( !CritType::IsEnabled( cr_type ) )
        SCRIPT_ERROR_R0( "Invalid critter type arg." );
    return CritType::IsAnim1( cr_type, index );
}

int FOServer::SScriptFunc::Global_GetCritterAnimType( uint cr_type )
{
    if( !CritType::IsEnabled( cr_type ) )
        SCRIPT_ERROR_R0( "Invalid critter type arg." );
    return CritType::GetAnimType( cr_type );
}

uint FOServer::SScriptFunc::Global_GetCritterAlias( uint cr_type )
{
    if( !CritType::IsEnabled( cr_type ) )
        SCRIPT_ERROR_R0( "Invalid critter type arg." );
    return CritType::GetAlias( cr_type );
}

ScriptString* FOServer::SScriptFunc::Global_GetCritterTypeName( uint cr_type )
{
    if( !CritType::IsEnabled( cr_type ) )
        SCRIPT_ERROR_RX( "Invalid critter type arg.", new ScriptString( "" ) );
    return new ScriptString( CritType::GetCritType( cr_type ).Name );
}

ScriptString* FOServer::SScriptFunc::Global_GetCritterSoundName( uint cr_type )
{
    if( !CritType::IsEnabled( cr_type ) )
        SCRIPT_ERROR_RX( "Invalid critter type arg.", new ScriptString( "" ) );
    return new ScriptString( CritType::GetSoundName( cr_type ) );
}
