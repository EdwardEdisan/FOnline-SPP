#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "Ini.h"
#include "ItemManager.h"
#include "Map.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "Text.h"

using namespace std;

uint FOServer::SScriptFunc::Map_GetId( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->GetId();
}

uint16 FOServer::SScriptFunc::Map_GetProtoId( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->GetPid();
}

Location* FOServer::SScriptFunc::Map_GetLocation( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->GetLocation( true );
}

bool FOServer::SScriptFunc::Map_SetScript( Map* map, ScriptString* script )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !script || !script->length() )
    {
        map->Data.ScriptId = 0;
    }
    else
    {
        if( !map->ParseScript( script->c_str(), true ) )
            SCRIPT_ERROR_R0( "Script function not found." );
    }
    return true;
}

uint FOServer::SScriptFunc::Map_GetScriptId( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->Data.ScriptId;
}

bool FOServer::SScriptFunc::Map_SetEvent( Map* map, int event_type, ScriptString* func_name )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( event_type < 0 || event_type >= MAP_EVENT_MAX )
        SCRIPT_ERROR_R0( "Invalid event type arg." );
    if( !func_name || !func_name->length() )
        map->FuncId[event_type] = 0;
    else
        map->FuncId[event_type] = Script::Bind( func_name->c_str(), MapEventFuncName[event_type], false );

    if( event_type >= MAP_EVENT_LOOP_0 && event_type <= MAP_EVENT_LOOP_4 )
    {
        map->NeedProcess = false;
        for( int i = 0; i < MAP_LOOP_FUNC_MAX; i++ )
        {
            if( map->FuncId[MAP_EVENT_LOOP_0 + i] <= 0 )
            {
                map->LoopEnabled[i] = false;
            }
            else
            {
                if( event_type == MAP_EVENT_LOOP_0 + i )
                    map->LoopLastTick[i] = Timer::GameTick();
                map->LoopEnabled[i] = true;
                map->NeedProcess = true;
            }
        }
    }

    if( func_name && func_name->length() && map->FuncId[event_type] <= 0 )
        SCRIPT_ERROR_R0( "Function not found." );
    return true;
}

void FOServer::SScriptFunc::Map_SetLoopTime( Map* map, uint loop_num, uint ms )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( loop_num >= MAP_LOOP_FUNC_MAX )
        SCRIPT_ERROR_R( "Invalid loop number arg." );
    map->SetLoopTime( loop_num, ms );
}

uint8 FOServer::SScriptFunc::Map_GetRain( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->GetRain();
}

void FOServer::SScriptFunc::Map_SetRain( Map* map, uint8 capacity )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map->SetRain( capacity );
}

int FOServer::SScriptFunc::Map_GetTime( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->GetTime();
}

void FOServer::SScriptFunc::Map_SetTime( Map* map, int time )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map->SetTime( time );
}

uint FOServer::SScriptFunc::Map_GetDayTime( Map* map, uint day_part )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( day_part >= 4 )
        SCRIPT_ERROR_R0( "Invalid day part arg." );
    return map->GetDayTime( day_part );
}

void FOServer::SScriptFunc::Map_SetDayTime( Map* map, uint day_part, uint time )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( day_part >= 4 )
        SCRIPT_ERROR_R( "Invalid day part arg." );
    if( time >= 1440 )
        SCRIPT_ERROR_R( "Invalid time arg." );
    map->SetDayTime( day_part, time );
}

void FOServer::SScriptFunc::Map_GetDayColor( Map* map, uint day_part, uint8& r, uint8& g, uint8& b )
{
    r = g = b = 0;
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( day_part >= 4 )
        SCRIPT_ERROR_R( "Invalid day part arg." );
    map->GetDayColor( day_part, r, g, b );
}

void FOServer::SScriptFunc::Map_SetDayColor( Map* map, uint day_part, uint8 r, uint8 g, uint8 b )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( day_part >= 4 )
        SCRIPT_ERROR_R( "Invalid day part arg." );
    map->SetDayColor( day_part, r, g, b );
}

void FOServer::SScriptFunc::Map_FollowWorldMode( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map->FollowWorldMode();
}

void FOServer::SScriptFunc::Map_SetTurnBasedAvailability( Map* map, bool value )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( map->Data.Reserved[0] == Map::WorldModeTag ) map->Data.Reserved[0] = 0;
    map->Data.IsTurnBasedAviable = value;
}

bool FOServer::SScriptFunc::Map_IsTurnBasedAvailability( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->Data.IsTurnBasedAviable;
}

void FOServer::SScriptFunc::Map_BeginTurnBased( Map* map, Critter* first_turn_crit )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( first_turn_crit && first_turn_crit->IsNotValid )
        SCRIPT_ERROR_R( "Critter arg is not valid." );
    map->BeginTurnBased( first_turn_crit );
}

bool FOServer::SScriptFunc::Map_IsTurnBased( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->IsTurnBasedOn;
}

void FOServer::SScriptFunc::Map_EndTurnBased( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map->NeedEndTurnBased = true;
}

int FOServer::SScriptFunc::Map_GetTurnBasedSequence( Map* map, ScriptArray& critters_ids )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_RX( "This nullptr.", -1 );
    if( !map->IsTurnBasedOn )
        SCRIPT_ERROR_RX( "Map is not in turn based state.", -1 );
    Script::AppendVectorToArray( map->TurnSequence, &critters_ids );
    return (map->TurnSequenceCur >= 0 && map->TurnSequenceCur < (int)map->TurnSequence.size() ) ? map->TurnSequenceCur : -1;
}

void FOServer::SScriptFunc::Map_SetData( Map* map, uint index, int value )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( index >= MAP_MAX_DATA )
        SCRIPT_ERROR_R( "Index arg invalid value." );
    map->SetData( index, value );
}

int FOServer::SScriptFunc::Map_GetData( Map* map, uint index )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( index >= MAP_MAX_DATA )
        SCRIPT_ERROR_R0( "Index arg invalid value." );
    return map->GetData( index );
}

Critter* FOServer::SScriptFunc::Map_AddNpc( Map* map, uint16 proto_id, uint16 hx, uint16 hy, uint8 dir, ScriptArray* params, ScriptArray* items, ScriptString* script )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( params && params->GetSize() & 1 )
        SCRIPT_ERROR_R0( "Invalid params array size." );
    if( items && items->GetSize() % 3 )
        SCRIPT_ERROR_R0( "Invalid items array size." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    if( !CrMngr.GetProto( proto_id ) )
        SCRIPT_ERROR_R0( "Proto not found." );

    IntVec params_;
    if( params )
    {
        Script::AssignScriptArrayInVector( params_, params );
        for( uint i = 0, j = (uint)params_.size(); i < j; i += 2 )
        {
            int index = params_[i];
            if( index < 0 || index >= MAX_PARAMS )
                SCRIPT_ERROR_R0( "Invalid params value." );
        }
    }

    IntVec items_;
    if( items )
    {
        Script::AssignScriptArrayInVector( items_, items );
        for( uint i = 0, j = (uint)items_.size(); i < j; i += 3 )
        {
            int pid = items_[i];
            int count = items_[i + 1];
            int slot = items_[i + 2];
            if( pid < 0 || pid >= MAX_PROTO_ITEMS || (pid && !ItemMngr.IsInitProto( static_cast<uint16>( pid ) )) )
                SCRIPT_ERROR_R0( "Invalid item pid value." );
            if( count < 0 )
                SCRIPT_ERROR_R0( "Invalid items count value." );
            if( slot < 0 || slot >= 0xFF || !Critter::SlotEnabled[slot] )
                SCRIPT_ERROR_R0( "Invalid items slot value." );
        }
    }

    Critter* npc = CrMngr.CreateNpc( proto_id,
                                     (uint)params_.size() / 2, params_.size() ? &params_[0] : NULL, (uint)items_.size() / 3, items_.size() ? &items_[0] : NULL,
                                     script && script->length() ? script->c_str() : NULL, map, hx, hy, dir, false );
    if( !npc )
        SCRIPT_ERROR_R0( "Create npc fail." );
    return npc;
}

uint FOServer::SScriptFunc::Map_GetNpcCount( Map* map, int npc_role, int find_type )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->GetNpcCount( npc_role, find_type );
}

Critter* FOServer::SScriptFunc::Map_GetNpc( Map* map, int npc_role, int find_type, uint skip_count )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->GetNpc( npc_role, find_type, skip_count, true );
}

uint FOServer::SScriptFunc::Map_CountEntire( Map* map, int entire )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->Proto->CountEntire( entire );
}

uint FOServer::SScriptFunc::Map_GetEntires( Map* map, int entire, ScriptArray* entires, ScriptArray* hx, ScriptArray* hy )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    ProtoMap::EntiresVec entires_;
    map->Proto->GetEntires( entire, entires_ );
    if( entires_.empty() )
        return 0;
    if( entires )
    {
        uint size = entires->GetSize();
        entires->Resize( size + (uint)entires_.size() );
        for( uint i = 0, j = (uint)entires_.size(); i < j; i++ )
            *(int*)entires->At( size + i ) = entires_[i].Number;
    }
    if( hx )
    {
        uint size = hx->GetSize();
        hx->Resize( size + (uint)entires_.size() );
        for( uint i = 0, j = (uint)entires_.size(); i < j; i++ )
            *(uint16*)hx->At( size + i ) = entires_[i].HexX;
    }
    if( hy )
    {
        uint size = hy->GetSize();
        hy->Resize( size + (uint)entires_.size() );
        for( uint i = 0, j = (uint)entires_.size(); i < j; i++ )
            *(uint16*)hy->At( size + i ) = entires_[i].HexY;
    }
    return (uint)entires_.size();
}

bool FOServer::SScriptFunc::Map_GetEntireCoords( Map* map, int entire, uint skip, uint16& hx, uint16& hy )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    ProtoMap::MapEntire* e = map->Proto->GetEntire( entire, skip );
    if( !e )
        return false;        // SCRIPT_ERROR_R0("Entire not found.");
    hx = e->HexX;
    hy = e->HexY;
    return true;
}

bool FOServer::SScriptFunc::Map_GetEntireCoordsDir( Map* map, int entire, uint skip, uint16& hx, uint16& hy, uint8& dir )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    ProtoMap::MapEntire* e = map->Proto->GetEntire( entire, skip );
    if( !e )
        return false;        // SCRIPT_ERROR_R0("Entire not found.");
    hx = e->HexX;
    hy = e->HexY;
    dir = e->Dir;
    return true;
}

bool FOServer::SScriptFunc::Map_GetNearEntireCoords( Map* map, int& entire, uint16& hx, uint16& hy )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    ProtoMap::MapEntire* near_entire = map->Proto->GetEntireNear( entire, hx, hy );
    if( near_entire )
    {
        entire = near_entire->Number;
        hx = near_entire->HexX;
        hy = near_entire->HexY;
        return true;
    }
    return false;
}

bool FOServer::SScriptFunc::Map_GetNearEntireCoordsDir( Map* map, int& entire, uint16& hx, uint16& hy, uint8& dir )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    ProtoMap::MapEntire* near_entire = map->Proto->GetEntireNear( entire, hx, hy );
    if( near_entire )
    {
        entire = near_entire->Number;
        hx = near_entire->HexX;
        hy = near_entire->HexY;
        dir = near_entire->Dir;
        return true;
    }
    return false;
}

bool FOServer::SScriptFunc::Map_IsHexPassed( Map* map, uint16 hex_x, uint16 hex_y )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hex_x >= map->GetMaxHexX() || hex_y >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    return map->IsHexPassed( hex_x, hex_y );
}

bool FOServer::SScriptFunc::Map_IsHexRaked( Map* map, uint16 hex_x, uint16 hex_y )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hex_x >= map->GetMaxHexX() || hex_y >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    return map->IsHexRaked( hex_x, hex_y );
}

void FOServer::SScriptFunc::Map_SetText( Map* map, uint16 hex_x, uint16 hex_y, uint color, ScriptString& text )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( hex_x >= map->GetMaxHexX() || hex_y >= map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid hexes args." );
    if( text.c_std_str().size() > UINT16_MAX )
        SCRIPT_ERROR_R( "Map text too long." );
    map->SetText( hex_x, hex_y, color, text.c_str(), static_cast<uint16>( text.c_std_str().size() ), 0, false );
}

void FOServer::SScriptFunc::Map_SetTextMsg( Map* map, uint16 hex_x, uint16 hex_y, uint color, uint16 text_msg, uint str_num )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( hex_x >= map->GetMaxHexX() || hex_y >= map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid hexes args." );
    map->SetTextMsg( hex_x, hex_y, color, text_msg, str_num );
}

void FOServer::SScriptFunc::Map_SetTextMsgLex( Map* map, uint16 hex_x, uint16 hex_y, uint color, uint16 text_msg, uint str_num, ScriptString& lexems )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( hex_x >= map->GetMaxHexX() || hex_y >= map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid hexes args." );
    if( lexems.c_std_str().size() > UINT16_MAX )
        SCRIPT_ERROR_R( "Map lexemes too long." );
    map->SetTextMsgLex( hex_x, hex_y, color, text_msg, str_num, lexems.c_str(), static_cast<uint16>( lexems.c_std_str().size() ) );
}

void FOServer::SScriptFunc::Map_RunEffect( Map* map, uint16 eff_pid, uint16 hx, uint16 hy, uint radius )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( !eff_pid || eff_pid >= MAX_PROTO_ITEMS )
        SCRIPT_ERROR_R( "Effect pid invalid arg." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid hexes args." );
    if( radius > UINT16_MAX )
        SCRIPT_ERROR_R( "Effect radius out of range." );
    map->SendEffect( eff_pid, hx, hy, static_cast<uint16>( radius ) );
}

void FOServer::SScriptFunc::Map_RunFlyEffect( Map* map, uint16 eff_pid, Critter* from_cr, Critter* to_cr, uint16 from_hx, uint16 from_hy, uint16 to_hx, uint16 to_hy )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( !eff_pid || eff_pid >= MAX_PROTO_ITEMS )
        SCRIPT_ERROR_R( "Effect pid invalid arg." );
    if( from_hx >= map->GetMaxHexX() || from_hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid from hexes args." );
    if( to_hx >= map->GetMaxHexX() || to_hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid to hexes args." );
    if( from_cr && from_cr->IsNotValid )
        SCRIPT_ERROR_R( "From critter nullptr." );
    if( to_cr && to_cr->IsNotValid )
        SCRIPT_ERROR_R( "To critter nullptr." );
    uint from_crid = (from_cr ? from_cr->GetId() : 0);
    uint to_crid = (to_cr ? to_cr->GetId() : 0);
    map->SendFlyEffect( eff_pid, from_crid, to_crid, from_hx, from_hy, to_hx, to_hy );
}

bool FOServer::SScriptFunc::Map_CheckPlaceForItem( Map* map, uint16 hx, uint16 hy, uint16 pid )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    ProtoItem* proto_item = ItemMngr.GetProtoItem( pid );
    if( !proto_item )
        SCRIPT_ERROR_R0( "Proto item not found." );
    return map->IsPlaceForItem( hx, hy, proto_item );
}

void FOServer::SScriptFunc::Map_BlockHex( Map* map, uint16 hx, uint16 hy, bool full )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid hexes args." );
    map->SetHexFlag( hx, hy, HEX_FLAG_BLOCK_ITEM );
    if( full )
        map->SetHexFlag( hx, hy, HEX_FLAG_NRAKE_ITEM );
}

void FOServer::SScriptFunc::Map_UnblockHex( Map* map, uint16 hx, uint16 hy )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid hexes args." );
    map->UnsetHexFlag( hx, hy, HEX_FLAG_BLOCK_ITEM );
    map->UnsetHexFlag( hx, hy, HEX_FLAG_NRAKE_ITEM );
}

void FOServer::SScriptFunc::Map_PlaySound( Map* map, ScriptString& sound_name )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );

    char sound_name_[100];
    Str::Copy( sound_name_, sound_name.c_str() );

    ClVec players;
    map->GetPlayers( players, false );
    for( auto it = players.begin(), end = players.end(); it != end; ++it )
    {
        Critter* cr = *it;
        cr->Send_PlaySound( 0, sound_name_ );
    }
}

void FOServer::SScriptFunc::Map_PlaySoundRadius( Map* map, ScriptString& sound_name, uint16 hx, uint16 hy, uint radius )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid hexes args." );

    char sound_name_[100];
    Str::Copy( sound_name_, sound_name.c_str() );

    ClVec players;
    map->GetPlayers( players, false );
    for( auto it = players.begin(), end = players.end(); it != end; ++it )
    {
        Critter* cr = *it;
        if( CheckDist( hx, hy, cr->GetHexX(), cr->GetHexY(), radius == 0 ? cr->LookCacheValue : radius ) )
            cr->Send_PlaySound( 0, sound_name_ );
    }
}

bool FOServer::SScriptFunc::Map_Reload( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !RegenerateMap( map ) )
        SCRIPT_ERROR_R0( "Reload map fail." );
    return true;
}

uint16 FOServer::SScriptFunc::Map_GetWidth( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->GetMaxHexX();
}

uint16 FOServer::SScriptFunc::Map_GetHeight( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return map->GetMaxHexY();
}

void FOServer::SScriptFunc::Map_MoveHexByDir( Map* map, uint16& hx, uint16& hy, uint8 dir, uint steps )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( dir >= DIRS_COUNT )
        SCRIPT_ERROR_R( "Invalid dir arg." );
    if( !steps )
        SCRIPT_ERROR_R( "Steps arg is zero." );
    uint16 maxhx = map->GetMaxHexX();
    uint16 maxhy = map->GetMaxHexY();
    if( steps > 1 )
    {
        for( uint i = 0; i < steps; i++ )
            MoveHexByDir( hx, hy, dir, maxhx, maxhy );
    }
    else
    {
        MoveHexByDir( hx, hy, dir, maxhx, maxhy );
    }
}

bool FOServer::SScriptFunc::Map_VerifyTrigger( Map* map, Critter* cr, uint16 hx, uint16 hy, uint8 dir )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "Critter arg nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    if( dir >= DIRS_COUNT )
        SCRIPT_ERROR_R0( "Invalid dir arg." );
    uint16 from_hx = hx, from_hy = hy;
    MoveHexByDir( from_hx, from_hy, static_cast<uint8>( ReverseDir( dir ) ), map->GetMaxHexX(), map->GetMaxHexY() );
    return VerifyTrigger( map, cr, from_hx, from_hy, hx, hy, dir );
}
