#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "CritterType.h"
#include "Map.h"
#include "MapManager.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"

using namespace std;

bool FOServer::SScriptFunc::Crit_SetEvent( Critter* cr, int event_type, ScriptString* func_name )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( event_type < 0 || event_type >= CRITTER_EVENT_MAX )
        SCRIPT_ERROR_R0( "Invalid event type arg." );
    if( !func_name || !func_name->length() )
        cr->FuncId[event_type] = 0;
    else
    {
        cr->FuncId[event_type] = Script::Bind( func_name->c_str(), CritterEventFuncName[event_type], false );
        if( cr->FuncId[event_type] <= 0 )
            SCRIPT_ERROR_R0( "Function not found." );
    }
    return true;
}

void FOServer::SScriptFunc::Crit_SetLexems( Critter* cr, ScriptString* lexems )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( lexems && lexems->length() >= LEXEMS_SIZE )
        SCRIPT_ERROR_R( "Lexems arg length is greater than maximum (127 digits)." );

    // Change data
    cr->SetLexems( lexems && lexems->length() ? lexems->c_str() : NULL );

    // Update
    if( cr->GetMap() )
    {
        cr->Send_CritterLexems( cr );
        for( auto it = cr->VisCr.begin(), end = cr->VisCr.end(); it != end; ++it )
        {
            Critter* cr_ = *it;
            cr_->Send_CritterLexems( cr );
        }
    }
    else if( cr->GroupMove )
    {
        for( auto it = cr->GroupMove->CritMove.begin(), end = cr->GroupMove->CritMove.end(); it != end; ++it )
        {
            Critter* cr_ = *it;
            cr_->Send_CritterLexems( cr );
        }
    }
}

Map* FOServer::SScriptFunc::Crit_GetMap( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return MapMngr.GetMap( cr->GetMap() );
}

uint FOServer::SScriptFunc::Crit_GetMapId( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->GetMap();
}

uint16 FOServer::SScriptFunc::Crit_GetMapProtoId( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->GetProtoMap();
}

void FOServer::SScriptFunc::Crit_SetHomePos( Critter* cr, uint16 hx, uint16 hy, uint8 dir )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    Map* map = MapMngr.GetMap( cr->GetMap() );
    if( !map || hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid hexes args." );
    if( dir >= DIRS_COUNT )
        SCRIPT_ERROR_R( "Invalid dir arg." );
    cr->SetHome( cr->GetMap(), hx, hy, dir );
}

void FOServer::SScriptFunc::Crit_GetHomePos( Critter* cr, uint& map_id, uint16& hx, uint16& hy, uint8& dir )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map_id = cr->Data.HomeMap;
    hx = cr->Data.HomeX;
    hy = cr->Data.HomeY;
    dir = cr->Data.HomeOri;
}

bool FOServer::SScriptFunc::Crit_ChangeCrType( Critter* cr, uint new_type )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !new_type )
        SCRIPT_ERROR_R0( "New type arg is zero." );
    if( !CritType::IsEnabled( new_type ) )
        SCRIPT_ERROR_R0( "New type arg is not enabled." );

    if( cr->Data.BaseType != new_type )
    {
        if( cr->Data.Multihex < 0 && cr->GetMap() && !cr->IsDead() )
        {
            uint old_mh = CritType::GetMultihex( cr->Data.BaseType );
            uint new_mh = CritType::GetMultihex( new_type );
            if( new_mh != old_mh )
            {
                Map* map = MapMngr.GetMap( cr->GetMap() );
                if( map )
                {
                    map->UnsetFlagCritter( cr->GetHexX(), cr->GetHexY(), old_mh, false );
                    map->SetFlagCritter( cr->GetHexX(), cr->GetHexY(), new_mh, false );
                }
            }
        }

        cr->Data.BaseType = new_type;
        cr->Send_ParamOther( OTHER_BASE_TYPE, new_type );
        cr->SendA_ParamOther( OTHER_BASE_TYPE, new_type );
    }
    return true;
}

bool FOServer::SScriptFunc::Crit_AddTimeEvent( Critter* cr, ScriptString& func_name, uint duration, int identifier )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !func_name.length() )
        SCRIPT_ERROR_R0( "Script name is empty." );
    uint func_num = Script::GetScriptFuncNum( func_name.c_str(), "uint %s(Critter&,int,uint&)" );
    if( !func_num )
        SCRIPT_ERROR_R0( "Function not found." );
    cr->AddCrTimeEvent( func_num, 0, duration, identifier );
    return true;
}

bool FOServer::SScriptFunc::Crit_AddTimeEventRate( Critter* cr, ScriptString& func_name, uint duration, int identifier, uint rate )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !func_name.length() )
        SCRIPT_ERROR_R0( "Script name is empty." );
    uint func_num = Script::GetScriptFuncNum( func_name.c_str(), "uint %s(Critter&,int,uint&)" );
    if( !func_num )
        SCRIPT_ERROR_R0( "Function not found." );
    cr->AddCrTimeEvent( func_num, rate, duration, identifier );
    return true;
}

uint FOServer::SScriptFunc::Crit_GetTimeEvents( Critter* cr, int identifier, ScriptArray* indexes, ScriptArray* durations, ScriptArray* rates )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    uint    index = 0;
    UIntVec te_vec;
    for( auto it = cr->CrTimeEvents.begin(), end = cr->CrTimeEvents.end(); it != end; ++it )
    {
        Critter::CrTimeEvent& cte = *it;
        if( cte.Identifier == identifier )
            te_vec.push_back( index );
        index++;
    }

    uint size = (uint)te_vec.size();
    if( !size || (!indexes && !durations && !rates) )
        return size;

    uint indexes_size = 0, durations_size = 0, rates_size = 0;
    if( indexes )
    {
        indexes_size = indexes->GetSize();
        indexes->Resize( indexes_size + size );
    }
    if( durations )
    {
        durations_size = durations->GetSize();
        durations->Resize( durations_size + size );
    }
    if( rates )
    {
        rates_size = rates->GetSize();
        rates->Resize( rates_size + size );
    }

    for( uint i = 0; i < size; i++ )
    {
        Critter::CrTimeEvent& cte = cr->CrTimeEvents[te_vec[i]];
        if( indexes )
            *(uint*)indexes->At( indexes_size + i ) = te_vec[i];
        if( durations )
            *(uint*)durations->At( durations_size + i ) = (cte.NextTime > GameOpt.FullSecond ? cte.NextTime - GameOpt.FullSecond : 0);
        if( rates )
            *(uint*)rates->At( rates_size + i ) = cte.Rate;
    }
    return size;
}

uint FOServer::SScriptFunc::Crit_GetTimeEventsArr( Critter* cr, ScriptArray& find_identifiers, ScriptArray* identifiers, ScriptArray* indexes, ScriptArray* durations, ScriptArray* rates )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );

    IntVec find_vec;
    Script::AssignScriptArrayInVector( find_vec, &find_identifiers );

    uint    index = 0;
    UIntVec te_vec;
    for( auto it = cr->CrTimeEvents.begin(), end = cr->CrTimeEvents.end(); it != end; ++it )
    {
        Critter::CrTimeEvent& cte = *it;
        if( std::find( find_vec.begin(), find_vec.end(), cte.Identifier ) != find_vec.end() )
            te_vec.push_back( index );
        index++;
    }

    uint size = (uint)te_vec.size();
    if( !size || (!identifiers && !indexes && !durations && !rates) )
        return size;

    uint identifiers_size = 0, indexes_size = 0, durations_size = 0, rates_size = 0;
    if( identifiers )
    {
        identifiers_size = identifiers->GetSize();
        identifiers->Resize( identifiers_size + size );
    }
    if( indexes )
    {
        indexes_size = indexes->GetSize();
        indexes->Resize( indexes_size + size );
    }
    if( durations )
    {
        durations_size = durations->GetSize();
        durations->Resize( durations_size + size );
    }
    if( rates )
    {
        rates_size = rates->GetSize();
        rates->Resize( rates_size + size );
    }

    for( uint i = 0; i < size; i++ )
    {
        Critter::CrTimeEvent& cte = cr->CrTimeEvents[te_vec[i]];
        if( identifiers )
            *(int*)identifiers->At( identifiers_size + i ) = cte.Identifier;
        if( indexes )
            *(uint*)indexes->At( indexes_size + i ) = te_vec[i];
        if( durations )
            *(uint*)durations->At( durations_size + i ) = (cte.NextTime > GameOpt.FullSecond ? cte.NextTime - GameOpt.FullSecond : 0);
        if( rates )
            *(uint*)rates->At( rates_size + i ) = cte.Rate;
    }
    return size;
}

void FOServer::SScriptFunc::Crit_ChangeTimeEvent( Critter* cr, uint index, uint new_duration, uint new_rate )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( index >= cr->CrTimeEvents.size() )
        SCRIPT_ERROR_R( "Index arg is greater than maximum time events." );
    Critter::CrTimeEvent cte = cr->CrTimeEvents[index];
    cr->EraseCrTimeEvent( index );
    cr->AddCrTimeEvent( cte.FuncNum, new_rate, new_duration, cte.Identifier );
}

void FOServer::SScriptFunc::Crit_EraseTimeEvent( Critter* cr, uint index )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( index >= cr->CrTimeEvents.size() )
        SCRIPT_ERROR_R( "Index arg is greater than maximum time events." );
    cr->EraseCrTimeEvent( index );
}

uint FOServer::SScriptFunc::Crit_EraseTimeEvents( Critter* cr, int identifier )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    uint result = 0;
    for( auto it = cr->CrTimeEvents.begin(); it != cr->CrTimeEvents.end();)
    {
        Critter::CrTimeEvent& cte = *it;
        if( cte.Identifier == identifier )
        {
            it = cr->CrTimeEvents.erase( it );
            result++;
        }
        else
            ++it;
    }
    return result;
}

uint FOServer::SScriptFunc::Crit_EraseTimeEventsArr( Critter* cr, ScriptArray& identifiers )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    uint result = 0;
    for( int i = 0, j = identifiers.GetSize(); i < j; i++ )
    {
        int identifier = *(int*)identifiers.At( i );
        for( auto it = cr->CrTimeEvents.begin(); it != cr->CrTimeEvents.end();)
        {
            Critter::CrTimeEvent& cte = *it;
            if( cte.Identifier == identifier )
            {
                it = cr->CrTimeEvents.erase( it );
                result++;
            }
            else
                ++it;
        }
    }
    return result;
}

void FOServer::SScriptFunc::Crit_EventIdle( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    cr->EventIdle();
}

void FOServer::SScriptFunc::Crit_EventFinish( Critter* cr, bool deleted )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    cr->EventFinish( deleted );
}

void FOServer::SScriptFunc::Crit_EventDead( Critter* cr, Critter* killer )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( killer && killer->IsNotValid )
        SCRIPT_ERROR_R( "Killer critter arg nullptr." );
    cr->EventDead( killer );
}

void FOServer::SScriptFunc::Crit_EventRespawn( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    cr->EventRespawn();
}

void FOServer::SScriptFunc::Crit_EventShowCritter( Critter* cr, Critter* show_cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( show_cr->IsNotValid )
        SCRIPT_ERROR_R( "Show critter arg nullptr." );
    cr->EventShowCritter( show_cr );
}

void FOServer::SScriptFunc::Crit_EventShowCritter1( Critter* cr, Critter* show_cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( show_cr->IsNotValid )
        SCRIPT_ERROR_R( "Show critter arg nullptr." );
    cr->EventShowCritter1( show_cr );
}

void FOServer::SScriptFunc::Crit_EventShowCritter2( Critter* cr, Critter* show_cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( show_cr->IsNotValid )
        SCRIPT_ERROR_R( "Show critter arg nullptr." );
    cr->EventShowCritter2( show_cr );
}

void FOServer::SScriptFunc::Crit_EventShowCritter3( Critter* cr, Critter* show_cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( show_cr->IsNotValid )
        SCRIPT_ERROR_R( "Show critter arg nullptr." );
    cr->EventShowCritter3( show_cr );
}

void FOServer::SScriptFunc::Crit_EventHideCritter( Critter* cr, Critter* hide_cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( hide_cr->IsNotValid )
        SCRIPT_ERROR_R( "Hide critter arg nullptr." );
    cr->EventHideCritter( hide_cr );
}

void FOServer::SScriptFunc::Crit_EventHideCritter1( Critter* cr, Critter* hide_cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( hide_cr->IsNotValid )
        SCRIPT_ERROR_R( "Hide critter arg nullptr." );
    cr->EventHideCritter1( hide_cr );
}

void FOServer::SScriptFunc::Crit_EventHideCritter2( Critter* cr, Critter* hide_cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( hide_cr->IsNotValid )
        SCRIPT_ERROR_R( "Hide critter arg nullptr." );
    cr->EventHideCritter2( hide_cr );
}

void FOServer::SScriptFunc::Crit_EventHideCritter3( Critter* cr, Critter* hide_cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( hide_cr->IsNotValid )
        SCRIPT_ERROR_R( "Hide critter arg nullptr." );
    cr->EventHideCritter3( hide_cr );
}

void FOServer::SScriptFunc::Crit_EventShowItemOnMap( Critter* cr, Item* show_item, bool added, Critter* dropper )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( show_item->IsNotValid )
        SCRIPT_ERROR_R( "Show item arg nullptr." );
    if( dropper && dropper->IsNotValid )
        SCRIPT_ERROR_R( "Dropper critter arg nullptr." );
    cr->EventShowItemOnMap( show_item, added, dropper );
}

void FOServer::SScriptFunc::Crit_EventChangeItemOnMap( Critter* cr, Item* item )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "Item arg nullptr." );
    cr->EventChangeItemOnMap( item );
}

void FOServer::SScriptFunc::Crit_EventHideItemOnMap( Critter* cr, Item* hide_item, bool removed, Critter* picker )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( hide_item->IsNotValid )
        SCRIPT_ERROR_R( "Hide item arg nullptr." );
    if( picker && picker->IsNotValid )
        SCRIPT_ERROR_R( "Picker critter arg nullptr." );
    cr->EventHideItemOnMap( hide_item, removed, picker );
}

bool FOServer::SScriptFunc::Crit_EventAttack( Critter* cr, Critter* target )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( target->IsNotValid )
        SCRIPT_ERROR_R0( "Target critter arg nullptr." );
    return cr->EventAttack( target );
}

bool FOServer::SScriptFunc::Crit_EventAttacked( Critter* cr, Critter* attacker )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( attacker->IsNotValid )
        SCRIPT_ERROR_R0( "Attacker critter arg nullptr." );
    return cr->EventAttacked( attacker );
}

bool FOServer::SScriptFunc::Crit_EventStealing( Critter* cr, Critter* thief, Item* item, uint count )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( thief->IsNotValid )
        SCRIPT_ERROR_R0( "Thief critter arg nullptr." );
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "Item arg nullptr." );
    return cr->EventStealing( thief, item, count );
}

void FOServer::SScriptFunc::Crit_EventMessage( Critter* cr, Critter* from_cr, int message, int value )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( from_cr->IsNotValid )
        SCRIPT_ERROR_R( "From critter arg nullptr." );
    cr->EventMessage( from_cr, message, value );
}

bool FOServer::SScriptFunc::Crit_EventUseItem( Critter* cr, Item* item, Critter* on_critter, Item* on_item, MapObject* on_scenery )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "Item arg nullptr." );
    if( on_critter && on_critter->IsNotValid )
        SCRIPT_ERROR_R0( "On critter arg nullptr." );
    if( on_item && on_item->IsNotValid )
        SCRIPT_ERROR_R0( "On item arg nullptr." );
    return cr->EventUseItem( item, on_critter, on_item, on_scenery );
}

bool FOServer::SScriptFunc::Crit_EventUseItemOnMe( Critter* cr, Critter* who_use, Item* item )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( who_use->IsNotValid )
        SCRIPT_ERROR_R0( "Who use critter arg nullptr." );
    return cr->EventUseItemOnMe( who_use, item );
}

bool FOServer::SScriptFunc::Crit_EventUseSkill( Critter* cr, int skill, Critter* on_critter, Item* on_item, MapObject* on_scenery )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( on_critter && on_critter->IsNotValid )
        SCRIPT_ERROR_R0( "On critter arg nullptr." );
    if( on_item && on_item->IsNotValid )
        SCRIPT_ERROR_R0( "On item arg nullptr." );
    return cr->EventUseSkill( skill, on_critter, on_item, on_scenery );
}

bool FOServer::SScriptFunc::Crit_EventUseSkillOnMe( Critter* cr, Critter* who_use, int skill )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( who_use->IsNotValid )
        SCRIPT_ERROR_R0( "Who use critter arg nullptr." );
    return cr->EventUseSkillOnMe( who_use, skill );
}

void FOServer::SScriptFunc::Crit_EventDropItem( Critter* cr, Item* item )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "Item arg nullptr." );
    cr->EventDropItem( item );
}

void FOServer::SScriptFunc::Crit_EventMoveItem( Critter* cr, Item* item, uint8 from_slot )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "Item arg nullptr." );
    cr->EventMoveItem( item, from_slot );
}

void FOServer::SScriptFunc::Crit_EventKnockout( Critter* cr, uint anim2begin, uint anim2idle, uint anim2end, uint lost_ap, uint knock_dist )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    cr->EventKnockout( anim2begin, anim2idle, anim2end, lost_ap, knock_dist );
}

void FOServer::SScriptFunc::Crit_EventSmthDead( Critter* cr, Critter* from_cr, Critter* killer )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( from_cr->IsNotValid )
        SCRIPT_ERROR_R( "From critter arg nullptr." );
    if( killer && killer->IsNotValid )
        SCRIPT_ERROR_R( "Killer critter arg nullptr." );
    cr->EventSmthDead( from_cr, killer );
}

void FOServer::SScriptFunc::Crit_EventSmthStealing( Critter* cr, Critter* from_cr, Critter* thief, bool success, Item* item, uint count )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( from_cr->IsNotValid )
        SCRIPT_ERROR_R( "From critter arg nullptr." );
    if( thief->IsNotValid )
        SCRIPT_ERROR_R( "Thief critter arg nullptr." );
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "Item arg nullptr." );
    cr->EventSmthStealing( from_cr, thief, success, item, count );
}

void FOServer::SScriptFunc::Crit_EventSmthAttack( Critter* cr, Critter* from_cr, Critter* target )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( from_cr->IsNotValid )
        SCRIPT_ERROR_R( "From critter arg nullptr." );
    if( target->IsNotValid )
        SCRIPT_ERROR_R( "Target critter arg nullptr." );
    cr->EventSmthAttack( from_cr, target );
}

void FOServer::SScriptFunc::Crit_EventSmthAttacked( Critter* cr, Critter* from_cr, Critter* attacker )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( from_cr->IsNotValid )
        SCRIPT_ERROR_R( "From critter arg nullptr." );
    if( attacker->IsNotValid )
        SCRIPT_ERROR_R( "Attacker critter arg nullptr." );
    cr->EventSmthAttacked( from_cr, attacker );
}

void FOServer::SScriptFunc::Crit_EventSmthUseItem( Critter* cr, Critter* from_cr, Item* item, Critter* on_critter, Item* on_item, MapObject* on_scenery )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( from_cr->IsNotValid )
        SCRIPT_ERROR_R( "From critter arg nullptr." );
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "Item arg nullptr." );
    if( on_critter && on_critter->IsNotValid )
        SCRIPT_ERROR_R( "On critter arg nullptr." );
    if( on_item && on_item->IsNotValid )
        SCRIPT_ERROR_R( "On item arg nullptr." );
    cr->EventSmthUseItem( from_cr, item, on_critter, on_item, on_scenery );
}

void FOServer::SScriptFunc::Crit_EventSmthUseSkill( Critter* cr, Critter* from_cr, int skill, Critter* on_critter, Item* on_item, MapObject* on_scenery )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( from_cr->IsNotValid )
        SCRIPT_ERROR_R( "From critter arg nullptr." );
    if( on_critter && on_critter->IsNotValid )
        SCRIPT_ERROR_R( "On critter arg nullptr." );
    if( on_item && on_item->IsNotValid )
        SCRIPT_ERROR_R( "On item arg nullptr." );
    cr->EventSmthUseSkill( from_cr, skill, on_critter, on_item, on_scenery );
}

void FOServer::SScriptFunc::Crit_EventSmthDropItem( Critter* cr, Critter* from_cr, Item* item )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( from_cr->IsNotValid )
        SCRIPT_ERROR_R( "From critter arg nullptr." );
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "Item arg nullptr." );
    cr->EventSmthDropItem( from_cr, item );
}

void FOServer::SScriptFunc::Crit_EventSmthMoveItem( Critter* cr, Critter* from_cr, Item* item, uint8 from_slot )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( from_cr->IsNotValid )
        SCRIPT_ERROR_R( "From critter arg nullptr." );
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "Item arg nullptr." );
    cr->EventSmthMoveItem( from_cr, item, from_slot );
}

void FOServer::SScriptFunc::Crit_EventSmthKnockout( Critter* cr, Critter* from_cr, uint anim2begin, uint anim2idle, uint anim2end, uint lost_ap, uint knock_dist )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( from_cr->IsNotValid )
        SCRIPT_ERROR_R( "From critter arg nullptr." );
    cr->EventSmthKnockout( from_cr, anim2begin, anim2idle, anim2end, lost_ap, knock_dist );
}

int FOServer::SScriptFunc::Crit_EventPlaneBegin( Critter* cr, AIDataPlane* plane, int reason, Critter* some_cr, Item* some_item )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->EventPlaneBegin( plane, reason, some_cr, some_item );
}

int FOServer::SScriptFunc::Crit_EventPlaneEnd( Critter* cr, AIDataPlane* plane, int reason, Critter* some_cr, Item* some_item )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->EventPlaneEnd( plane, reason, some_cr, some_item );
}

int FOServer::SScriptFunc::Crit_EventPlaneRun( Critter* cr, AIDataPlane* plane, int reason, uint& p0, uint& p1, uint& p2 )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->EventPlaneRun( plane, reason, p0, p1, p2 );
}

bool FOServer::SScriptFunc::Crit_EventBarter( Critter* cr, Critter* cr_barter, bool attach, uint barter_count )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr_barter->IsNotValid )
        SCRIPT_ERROR_R0( "Barter critter nullptr." );
    return cr->EventBarter( cr_barter, attach, barter_count );
}

bool FOServer::SScriptFunc::Crit_EventTalk( Critter* cr, Critter* cr_talk, bool attach, uint talk_count )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr_talk->IsNotValid )
        SCRIPT_ERROR_R0( "Barter critter nullptr." );
    return cr->EventTalk( cr_talk, attach, talk_count );
}

bool FOServer::SScriptFunc::Crit_EventGlobalProcess( Critter* cr, int type, Item* car, float& x, float& y, float& to_x, float& to_y, float& speed, uint& encounter_descriptor, bool& wait_for_answer )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->EventGlobalProcess( type, car, x, y, to_x, to_y, speed, encounter_descriptor, wait_for_answer );
}

bool FOServer::SScriptFunc::Crit_EventGlobalInvite( Critter* cr, Item* car, uint encounter_descriptor, int combat_mode, uint& map_id, uint16& hx, uint16& hy, uint8& dir )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->EventGlobalInvite( car, encounter_descriptor, combat_mode, map_id, hx, hy, dir );
}

void FOServer::SScriptFunc::Crit_EventTurnBasedProcess( Critter* cr, Map* map, bool begin_turn )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "Map nullptr." );
    cr->EventTurnBasedProcess( map, begin_turn );
}

void FOServer::SScriptFunc::Crit_EventSmthTurnBasedProcess( Critter* cr, Critter* from_cr, Map* map, bool begin_turn )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( from_cr->IsNotValid )
        SCRIPT_ERROR_R( "From critter nullptr." );
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "Map nullptr." );
    cr->EventSmthTurnBasedProcess( from_cr, map, begin_turn );
}
