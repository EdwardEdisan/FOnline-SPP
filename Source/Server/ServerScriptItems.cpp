#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "Ini.h"
#include "ItemManager.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"

using namespace std;

ScriptString* FOServer::SScriptFunc::ProtoItem_GetScriptName( ProtoItem* proto )
{
    if( !ItemMngr.IsInitProto( proto->ProtoId ) )
        return NULL;
    return new ScriptString( ItemMngr.GetProtoScript( proto->ProtoId ) );
}

Item* FOServer::SScriptFunc::Container_AddItem( Item* cont, uint16 pid, uint count, uint stack_id )
{
    if( cont->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cont->IsContainer() )
        SCRIPT_ERROR_R0( "Container item is not container type." );
    if( !ItemMngr.GetProtoItem( pid ) )
        SCRIPT_ERROR_R0( "Invalid proto id arg." );
    if( !count )
        count = 1;
    return ItemMngr.AddItemContainer( cont, pid, count, stack_id );
}

uint FOServer::SScriptFunc::Container_GetItems( Item* cont, uint stack_id, ScriptArray* items )
{
    if( !items )
        SCRIPT_ERROR_R0( "Items array arg nullptr." );
    if( cont->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cont->IsContainer() )
        SCRIPT_ERROR_R0( "Container item is not container type." );

    ItemPtrVec items_;
    cont->ContGetItems( items_, stack_id, items != NULL );
    if( items )
        Script::AppendVectorToArrayRef<Item*>( items_, items );
    return (uint)items_.size();
}

Item* FOServer::SScriptFunc::Container_GetItem( Item* cont, uint16 pid, uint stack_id )
{
    if( cont->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cont->IsContainer() )
        SCRIPT_ERROR_R0( "Container item is not container type." );
    return cont->ContGetItemByPid( pid, stack_id );
}

bool FOServer::SScriptFunc::Item_IsStackable( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return item->IsStackable();
}

bool FOServer::SScriptFunc::Item_IsDeteriorable( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return item->IsDeteriorable();
}

bool FOServer::SScriptFunc::Item_SetScript( Item* item, ScriptString* script )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !script || !script->length() )
    {
        item->Data.ScriptId = 0;
    }
    else
    {
        if( !item->ParseScript( script->c_str(), true ) )
            SCRIPT_ERROR_R0( "Script function not found." );
    }
    return true;
}

uint FOServer::SScriptFunc::Item_GetScriptId( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return item->Data.ScriptId;
}

bool FOServer::SScriptFunc::Item_SetEvent( Item* item, int event_type, ScriptString* func_name )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( event_type < 0 || event_type >= ITEM_EVENT_MAX )
        SCRIPT_ERROR_R0( "Invalid event type arg." );
    if( !func_name || !func_name->length() )
        item->FuncId[event_type] = 0;
    else
    {
        item->FuncId[event_type] = Script::Bind( func_name->c_str(), ItemEventFuncName[event_type], false );
        if( item->FuncId[event_type] <= 0 )
            SCRIPT_ERROR_R0( "Function not found." );

        if( event_type == ITEM_EVENT_WALK && item->Accessory == ITEM_ACCESSORY_HEX )
        {
            Map* map = MapMngr.GetMap( item->AccHex.MapId );
            if( map )
                map->SetHexFlag( item->AccHex.HexX, item->AccHex.HexY, HEX_FLAG_WALK_ITEM );
        }
    }
    return true;
}

uint8 FOServer::SScriptFunc::Item_GetType( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    const int type = item->GetType();
    if( type < 0 || type > UINT8_MAX )
        SCRIPT_ERROR_R0( "Item type out of range." );
    return static_cast<uint8>( type );
}

uint16 FOServer::SScriptFunc::Item_GetProtoId( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return item->GetProtoId();
}

uint FOServer::SScriptFunc::Item_GetCount( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return item->GetCount();
}

void FOServer::SScriptFunc::Item_SetCount( Item* item, uint count )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( !item->IsStackable() )
        SCRIPT_ERROR_R( "Item is not grouped." );
    if( count == 0 )
        SCRIPT_ERROR_R( "Count arg is zero." );
    if( item->GetCount() == count )
        return;
    item->Count_Set( count );
    ItemMngr.NotifyChangeItem( item );
}

uint FOServer::SScriptFunc::Item_GetCost( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return item->GetCost();
}

Map* FOServer::SScriptFunc::Item_GetMapPosition( Item* item, uint16& hx, uint16& hy )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    Map* map = NULL;
    switch( item->Accessory )
    {
        case ITEM_ACCESSORY_CRITTER:
        {
            Critter* cr = CrMngr.GetCritter( item->AccCritter.Id, true );
            if( !cr )
                SCRIPT_ERROR_R0( "Critter accessory, critter not found." );
            if( !cr->GetMap() )
            {
                hx = cr->Data.WorldX;
                hy = cr->Data.WorldY;
                return NULL;
            }
            map = MapMngr.GetMap( cr->GetMap(), true );
            if( !map )
                SCRIPT_ERROR_R0( "Critter accessory, map not found." );
            hx = cr->GetHexX();
            hy = cr->GetHexY();
            break;
        }
        case ITEM_ACCESSORY_HEX:
        {
            map = MapMngr.GetMap( item->AccHex.MapId, true );
            if( !map )
                SCRIPT_ERROR_R0( "Hex accessory, map not found." );
            hx = item->AccHex.HexX;
            hy = item->AccHex.HexY;
            break;
        }
        case ITEM_ACCESSORY_CONTAINER:
        {
            if( item->GetId() == item->AccContainer.ContainerId )
                SCRIPT_ERROR_R0( "Container accessory, crosslink." );
            Item* cont = ItemMngr.GetItem( item->AccContainer.ContainerId, false );
            if( !cont )
                SCRIPT_ERROR_R0( "Container accessory, container not found." );
            return Item_GetMapPosition( cont, hx, hy );         // Recursion
            break;
        }
        default:
            SCRIPT_ERROR_R0( "Unknown accessory." );
            break;
    }
    return map;
}

bool FOServer::SScriptFunc::Item_ChangeProto( Item* item, uint16 pid )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    ProtoItem* proto_item = ItemMngr.GetProtoItem( pid );
    if( !pid )
        SCRIPT_ERROR_R0( "Proto item not found." );
    if( item->GetType() != proto_item->Type )
        SCRIPT_ERROR_R0( "Different types." );

    ProtoItem* old_proto_item = item->Proto;
    item->Proto = proto_item;

    if( item->Accessory == ITEM_ACCESSORY_CRITTER )
    {
        Critter* cr = CrMngr.GetCritter( item->AccCritter.Id, false );
        if( !cr )
            return true;
        item->Proto = old_proto_item;
        cr->Send_EraseItem( item );
        item->Proto = proto_item;
        cr->Send_AddItem( item );
        cr->SendAA_MoveItem( item, CRITTER_ACTION_REFRESH, 0 );
    }
    else if( item->Accessory == ITEM_ACCESSORY_HEX )
    {
        Map* map = MapMngr.GetMap( item->AccHex.MapId, true );
        if( !map )
            return true;
        uint16 hx = item->AccHex.HexX;
        uint16 hy = item->AccHex.HexY;
        item->Proto = old_proto_item;
        map->EraseItem( item->GetId() );
        item->Proto = proto_item;
        map->AddItem( item, hx, hy );
    }
    return true;
}

void FOServer::SScriptFunc::Item_Update( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    ItemMngr.NotifyChangeItem( item );
}

void FOServer::SScriptFunc::Item_Animate( Item* item, uint8 from_frm, uint8 to_frm )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    switch( item->Accessory )
    {
        case ITEM_ACCESSORY_CRITTER:
        {
            //	Critter* cr=CrMngr.GetCrit(item->ACC_CRITTER.Id);
            //	if(cr) cr->Send_AnimateItem(item,from_frm,to_frm);
            //	else SCRIPT_ERROR("Critter not found, maybe client in offline.");
            break;
        }
        case ITEM_ACCESSORY_HEX:
        {
            Map* map = MapMngr.GetMap( item->AccHex.MapId );
            if( !map )
            {
                SCRIPT_ERROR( "Map not found." );
                break;
            }
            map->AnimateItem( item, from_frm, to_frm );
            break;
        }
        case ITEM_ACCESSORY_CONTAINER:
            break;
        default:
            WriteLogF( _FUNC_, " - Unknown accessory<%u>!", item->Accessory );
            SCRIPT_ERROR( "Unknown accessory." );
            return;
    }
}

void FOServer::SScriptFunc::Item_SetLexems( Item* item, ScriptString* lexems )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( lexems && lexems->length() >= LEXEMS_SIZE )
        SCRIPT_ERROR_R( "Lexems arg length is greater than maximum (127 digits)." );

    // Change data
    item->SetLexems( lexems && lexems->length() ? lexems->c_str() : NULL );

    // Update
    switch( item->Accessory )
    {
        case ITEM_ACCESSORY_CRITTER:
        {
            Client* cl = CrMngr.GetPlayer( item->AccCritter.Id, false );
            if( cl && cl->IsOnline() )
            {
                if( item->PLexems )
                    cl->Send_ItemLexems( item );
                else
                    cl->Send_ItemLexemsNull( item );
            }
            break;
        }
        case ITEM_ACCESSORY_HEX:
        {
            Map* map = MapMngr.GetMap( item->AccHex.MapId, false );
            if( !map )
            {
                SCRIPT_ERROR( "Map not found." );
                break;
            }

            ClVec players;
            map->GetPlayers( players, false );
            for( auto it = players.begin(), end = players.end(); it != end; ++it )
            {
                Client* cl = *it;
                if( cl->IsOnline() && cl->CountIdVisItem( item->GetId() ) )
                {
                    if( item->PLexems )
                        cl->Send_ItemLexems( item );
                    else
                        cl->Send_ItemLexemsNull( item );
                }
            }
            break;
        }
        case ITEM_ACCESSORY_CONTAINER:
            break;
        default:
            WriteLogF( _FUNC_, " - Unknown accessory<%u>!", item->Accessory );
            SCRIPT_ERROR( "Unknown accessory." );
            return;
    }
}

Item* FOServer::SScriptFunc::Item_GetChild( Item* item, uint child_index )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( child_index >= ITEM_MAX_CHILDS )
        SCRIPT_ERROR_R0( "Wrong child index." );
    return item->GetChild( child_index );
}

bool FOServer::SScriptFunc::Item_LockerOpen( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "Door arg nullptr." );
    if( !item->IsHasLocker() )
        SCRIPT_ERROR_R0( "Door item is no have locker." );
    if( !item->LockerIsChangeble() )
        SCRIPT_ERROR_R0( "Door is not changeble." );
    if( item->LockerIsOpen() )
        return true;
    SETFLAG( item->Data.LockerCondition, LOCKER_ISOPEN );
    if( item->IsDoor() )
    {
        bool recache_block = false;
        bool recache_shoot = false;
        if( !item->Proto->Door_NoBlockMove )
        {
            SETFLAG( item->Data.Flags, ITEM_FLAG_NO_BLOCK );
            recache_block = true;
        }
        if( !item->Proto->Door_NoBlockShoot )
        {
            SETFLAG( item->Data.Flags, ITEM_FLAG_SHOOT_THRU );
            recache_shoot = true;
        }
        if( !item->Proto->Door_NoBlockLight )
            SETFLAG( item->Data.Flags, ITEM_FLAG_LIGHT_THRU );

        if( item->Accessory == ITEM_ACCESSORY_HEX && (recache_block || recache_shoot) )
        {
            Map* map = MapMngr.GetMap( item->AccHex.MapId );
            if( map )
            {
                if( recache_block && recache_shoot )
                    map->RecacheHexBlockShoot( item->AccHex.HexX, item->AccHex.HexY );
                else if( recache_block )
                    map->RecacheHexBlock( item->AccHex.HexX, item->AccHex.HexY );
                else if( recache_shoot )
                    map->RecacheHexShoot( item->AccHex.HexX, item->AccHex.HexY );
            }
        }
    }
    ItemMngr.NotifyChangeItem( item );
    return true;
}

bool FOServer::SScriptFunc::Item_LockerClose( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "Door arg nullptr." );
    if( !item->IsHasLocker() )
        SCRIPT_ERROR_R0( "Door item is no have locker." );
    if( !item->LockerIsChangeble() )
        SCRIPT_ERROR_R0( "Door is not changeble." );
    if( item->LockerIsClose() )
        return true;
    UNSETFLAG( item->Data.LockerCondition, LOCKER_ISOPEN );
    if( item->IsDoor() )
    {
        bool recache_block = false;
        bool recache_shoot = false;
        if( !item->Proto->Door_NoBlockMove )
        {
            UNSETFLAG( item->Data.Flags, ITEM_FLAG_NO_BLOCK );
            recache_block = true;
        }
        if( !item->Proto->Door_NoBlockShoot )
        {
            UNSETFLAG( item->Data.Flags, ITEM_FLAG_SHOOT_THRU );
            recache_shoot = true;
        }
        if( !item->Proto->Door_NoBlockLight )
            UNSETFLAG( item->Data.Flags, ITEM_FLAG_LIGHT_THRU );

        if( item->Accessory == ITEM_ACCESSORY_HEX && (recache_block || recache_shoot) )
        {
            Map* map = MapMngr.GetMap( item->AccHex.MapId );
            if( map )
            {
                if( recache_block )
                    map->SetHexFlag( item->AccHex.HexX, item->AccHex.HexY, HEX_FLAG_BLOCK_ITEM );
                if( recache_shoot )
                    map->SetHexFlag( item->AccHex.HexX, item->AccHex.HexY, HEX_FLAG_NRAKE_ITEM );
            }
        }
    }
    ItemMngr.NotifyChangeItem( item );
    return true;
}

void FOServer::SScriptFunc::Item_EventFinish( Item* item, bool deleted )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    item->EventFinish( deleted );
}

bool FOServer::SScriptFunc::Item_EventAttack( Item* item, Critter* attacker, Critter* target )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( attacker->IsNotValid )
        SCRIPT_ERROR_R0( "Attacker critter arg nullptr." );
    if( target->IsNotValid )
        SCRIPT_ERROR_R0( "Target critter arg nullptr." );
    return item->EventAttack( attacker, target );
}

bool FOServer::SScriptFunc::Item_EventUse( Item* item, Critter* cr, Critter* on_critter, Item* on_item, MapObject* on_scenery )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "Critter arg nullptr." );
    if( on_critter && on_critter->IsNotValid )
        SCRIPT_ERROR_R0( "On critter arg nullptr." );
    if( on_item && on_item->IsNotValid )
        SCRIPT_ERROR_R0( "On item arg nullptr." );
    return item->EventUse( cr, on_critter, on_item, on_scenery );
}

bool FOServer::SScriptFunc::Item_EventUseOnMe( Item* item, Critter* cr, Item* used_item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "Critter arg nullptr." );
    if( used_item && used_item->IsNotValid )
        SCRIPT_ERROR_R0( "Used item arg nullptr." );
    return item->EventUseOnMe( cr, used_item );
}

bool FOServer::SScriptFunc::Item_EventSkill( Item* item, Critter* cr, int skill )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "Critter arg nullptr." );
    return item->EventSkill( cr, skill );
}

void FOServer::SScriptFunc::Item_EventDrop( Item* item, Critter* cr )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "Critter arg nullptr." );
    item->EventDrop( cr );
}

void FOServer::SScriptFunc::Item_EventMove( Item* item, Critter* cr, uint8 from_slot )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "Critter arg nullptr." );
    item->EventMove( cr, from_slot );
}

void FOServer::SScriptFunc::Item_EventWalk( Item* item, Critter* cr, bool entered, uint8 dir )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "Critter arg nullptr." );
    item->EventWalk( cr, entered, dir );
}

void FOServer::SScriptFunc::Item_set_Flags( Item* item, uint value )
{
    if( item->IsNotValid )
        return;

    uint old = item->Data.Flags;
    item->Data.Flags = value;
    Map* map = NULL;

    // Recalculate view for this item
    if( (old & (ITEM_FLAG_HIDDEN | ITEM_FLAG_ALWAYS_VIEW | ITEM_FLAG_TRAP) ) != (value & (ITEM_FLAG_HIDDEN | ITEM_FLAG_ALWAYS_VIEW | ITEM_FLAG_TRAP) ) )
    {
        if( item->Accessory == ITEM_ACCESSORY_HEX )
        {
            if( !map )
                map = MapMngr.GetMap( item->AccHex.MapId );
            if( map )
                map->ChangeViewItem( item );
        }
        else if( item->Accessory == ITEM_ACCESSORY_CRITTER && (old & ITEM_FLAG_HIDDEN) != (value & ITEM_FLAG_HIDDEN) )
        {
            Critter* cr = CrMngr.GetCritter( item->AccCritter.Id, false );
            if( cr )
            {
                if( FLAG( value, ITEM_FLAG_HIDDEN ) )
                    cr->Send_EraseItem( item );
                else
                    cr->Send_AddItem( item );
                cr->SendAA_MoveItem( item, CRITTER_ACTION_REFRESH, 0 );
            }
        }
    }

    // Recache move and shoot blockers
    if( (old & (ITEM_FLAG_NO_BLOCK | ITEM_FLAG_SHOOT_THRU | ITEM_FLAG_GAG) ) != (value & (ITEM_FLAG_NO_BLOCK | ITEM_FLAG_SHOOT_THRU | ITEM_FLAG_GAG) ) && item->Accessory == ITEM_ACCESSORY_HEX )
    {
        if( !map )
            map = MapMngr.GetMap( item->AccHex.MapId );
        if( map )
        {
            bool recache_block = false;
            bool recache_shoot = false;

            if( FLAG( value, ITEM_FLAG_NO_BLOCK ) )
                recache_block = true;
            else
                map->SetHexFlag( item->AccHex.HexX, item->AccHex.HexY, HEX_FLAG_BLOCK_ITEM );
            if( FLAG( value, ITEM_FLAG_SHOOT_THRU ) )
                recache_shoot = true;
            else
                map->SetHexFlag( item->AccHex.HexX, item->AccHex.HexY, HEX_FLAG_NRAKE_ITEM );
            if( !FLAG( value, ITEM_FLAG_GAG ) )
                recache_block = true;
            else
                map->SetHexFlag( item->AccHex.HexX, item->AccHex.HexY, HEX_FLAG_GAG_ITEM );

            if( recache_block && recache_shoot )
                map->RecacheHexBlockShoot( item->AccHex.HexX, item->AccHex.HexY );
            else if( recache_block )
                map->RecacheHexBlock( item->AccHex.HexX, item->AccHex.HexY );
            else if( recache_shoot )
                map->RecacheHexShoot( item->AccHex.HexX, item->AccHex.HexY );
        }
    }

    // Recache geck value
    if( (old & ITEM_FLAG_GECK) != (value & ITEM_FLAG_GECK) && item->Accessory == ITEM_ACCESSORY_HEX )
    {
        if( !map )
            map = MapMngr.GetMap( item->AccHex.MapId );
        if( map )
            map->GetLocation( false )->GeckCount += (FLAG( value, ITEM_FLAG_GECK ) ? 1 : -1);
    }

    // Process radio flag
    if( (old & ITEM_FLAG_RADIO) != (value & ITEM_FLAG_RADIO) )
    {
        ItemMngr.RadioRegister( item, FLAG( value, ITEM_FLAG_RADIO ) );
    }

    // Update data
    if( old != value )
        ItemMngr.NotifyChangeItem( item );
}

uint FOServer::SScriptFunc::Item_get_Flags( Item* item )
{
    return item->Data.Flags;
}

void FOServer::SScriptFunc::Item_set_TrapValue( Item* item, short value )
{
    if( item->IsNotValid )
        return;
    item->Data.TrapValue = value;
    if( item->Accessory == ITEM_ACCESSORY_HEX )
    {
        Map* map = MapMngr.GetMap( item->AccHex.MapId );
        if( map )
            map->ChangeViewItem( item );
    }
}

short FOServer::SScriptFunc::Item_get_TrapValue( Item* item )
{
    return item->Data.TrapValue;
}

uint FOServer::SScriptFunc::CraftItem_GetShowParams( CraftItem* craft, ScriptArray* nums, ScriptArray* vals, ScriptArray* ors )
{
    if( nums )
        Script::AppendVectorToArray( craft->ShowPNum, nums );
    if( vals )
        Script::AppendVectorToArray( craft->ShowPVal, vals );
    if( ors )
        Script::AppendVectorToArray( craft->ShowPOr, ors );
    return (uint)craft->ShowPNum.size();
}

uint FOServer::SScriptFunc::CraftItem_GetNeedParams( CraftItem* craft, ScriptArray* nums, ScriptArray* vals, ScriptArray* ors )
{
    if( nums )
        Script::AppendVectorToArray( craft->NeedPNum, nums );
    if( vals )
        Script::AppendVectorToArray( craft->NeedPVal, vals );
    if( ors )
        Script::AppendVectorToArray( craft->NeedPOr, ors );
    return (uint)craft->NeedPNum.size();
}

uint FOServer::SScriptFunc::CraftItem_GetNeedTools( CraftItem* craft, ScriptArray* pids, ScriptArray* vals, ScriptArray* ors )
{
    if( pids )
        Script::AppendVectorToArray( craft->NeedTools, pids );
    if( vals )
        Script::AppendVectorToArray( craft->NeedToolsVal, vals );
    if( ors )
        Script::AppendVectorToArray( craft->NeedToolsOr, ors );
    return (uint)craft->NeedTools.size();
}

uint FOServer::SScriptFunc::CraftItem_GetNeedItems( CraftItem* craft, ScriptArray* pids, ScriptArray* vals, ScriptArray* ors )
{
    if( pids )
        Script::AppendVectorToArray( craft->NeedItems, pids );
    if( vals )
        Script::AppendVectorToArray( craft->NeedItemsVal, vals );
    if( ors )
        Script::AppendVectorToArray( craft->NeedItemsOr, ors );
    return (uint)craft->NeedItems.size();
}

uint FOServer::SScriptFunc::CraftItem_GetOutItems( CraftItem* craft, ScriptArray* pids, ScriptArray* vals )
{
    if( pids )
        Script::AppendVectorToArray( craft->OutItems, pids );
    if( vals )
        Script::AppendVectorToArray( craft->OutItemsVal, vals );
    return (uint)craft->OutItems.size();
}

bool FOServer::SScriptFunc::Scen_CallSceneryFunction( MapObject* scenery, Critter* cr, int skill, Item* item )
{
    if( !scenery->RunTime.BindScriptId )
        return false;
    if( !Script::PrepareContext( scenery->RunTime.BindScriptId, _FUNC_, cr->GetInfo() ) )
        return false;

    Script::SetArgObject( cr );
    Script::SetArgObject( scenery );
    Script::SetArgUInt( item ? SKILL_PICK_ON_GROUND : skill );
    Script::SetArgObject( item );
    for( int i = 0, j = MIN( scenery->MScenery.ParamsCount, 5 ); i < j; i++ )
        Script::SetArgUInt( scenery->MScenery.Param[i] );
    return Script::RunPrepared() && Script::GetReturnedBool();
}

Item* FOServer::SScriptFunc::Crit_AddItem( Critter* cr, uint16 pid, uint count )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !pid )
        SCRIPT_ERROR_R0( "Proto id arg is zero." );
    if( !ItemMngr.GetProtoItem( pid ) )
        SCRIPT_ERROR_R0( "Invalid pid." );
    if( !count )
        count = 1;
    return ItemMngr.AddItemCritter( cr, pid, count );
}

bool FOServer::SScriptFunc::Crit_DeleteItem( Critter* cr, uint16 pid, uint count )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !pid )
        SCRIPT_ERROR_R0( "Proto id arg is zero." );
    if( !count )
        count = cr->CountItemPid( pid );
    return ItemMngr.SubItemCritter( cr, pid, count );
}

uint FOServer::SScriptFunc::Crit_ItemsCount( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->CountItems();
}

uint FOServer::SScriptFunc::Crit_ItemsWeight( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->GetItemsWeight();
}

uint FOServer::SScriptFunc::Crit_ItemsVolume( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->GetItemsVolume();
}

uint FOServer::SScriptFunc::Crit_CountItem( Critter* cr, uint16 proto_id )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->CountItemPid( proto_id );
}

Item* FOServer::SScriptFunc::Crit_GetItem( Critter* cr, uint16 proto_id, int slot )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( proto_id && slot >= 0 && slot < SLOT_GROUND )
        cr->GetItemByPidSlot( proto_id, slot );
    else if( proto_id )
        return cr->GetItemByPidInvPriority( proto_id );
    else if( slot >= 0 && slot < SLOT_GROUND )
        return cr->GetItemSlot( slot );
    return NULL;
}

Item* FOServer::SScriptFunc::Crit_GetItemById( Critter* cr, uint item_id )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->GetItem( item_id, false );
}

uint FOServer::SScriptFunc::Crit_GetItems( Critter* cr, int slot, ScriptArray* items )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    ItemPtrVec items_;
    cr->GetItemsSlot( slot, items_, items != NULL );
    if( items )
        Script::AppendVectorToArrayRef<Item*>( items_, items );
    return (uint)items_.size();
}

uint FOServer::SScriptFunc::Crit_GetItemsByType( Critter* cr, int type, ScriptArray* items )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    ItemPtrVec items_;
    cr->GetItemsType( type, items_, items != NULL );
    if( items )
        Script::AppendVectorToArrayRef<Item*>( items_, items );
    return (uint)items_.size();
}

ProtoItem* FOServer::SScriptFunc::Crit_GetSlotProto( Critter* cr, int slot, uint8& mode )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );

    Item* item = NULL;
    switch( slot )
    {
        case SLOT_HAND1:
            item = cr->ItemSlotMain;
            break;
        case SLOT_HAND2:
            item = (cr->ItemSlotExt->GetId() ? cr->ItemSlotExt : cr->GetDefaultItemSlotMain() );
            break;
        case SLOT_ARMOR:
            item = cr->ItemSlotArmor;
            break;
        default:
            item = cr->GetItemSlot( slot );
            break;
    }
    if( !item )
        return NULL;

    mode = item->Data.Mode;
    if( !item->GetId() && (item == cr->ItemSlotMain || item == cr->ItemSlotExt) )
        mode = cr->Data.Params[ST_HANDS_ITEM_AND_MODE] & 0xFF;
    return item->Proto;
}

bool FOServer::SScriptFunc::Crit_MoveItemSilently(Critter* cr, uint item_id, uint count, uint8 to_slot) {
	if (cr->IsNotValid)
		SCRIPT_ERROR_R0("This nullptr.");
	if (!item_id)
		SCRIPT_ERROR_R0("Item id arg is zero.");
	Item* item = cr->GetItem(item_id, cr->IsPlayer());
	if (!item)
		SCRIPT_ERROR_R0("Item not found.");
	if (!count)
		count = item->GetCount();
	if (item->AccCritter.Slot == to_slot)
		return true;                                    // SCRIPT_ERROR_R0("To slot arg is equal of current item slot.");
	if (count > item->GetCount())
		SCRIPT_ERROR_R0("Item count arg is greater than items count.");
	bool result = cr->MoveItem(item->AccCritter.Slot, to_slot, item_id, count, true);
	if (!result)
		return false;             // SCRIPT_ERROR_R0("Fail to move item.");
	cr->Send_AddItem(item);
	return true;
}


bool FOServer::SScriptFunc::Crit_MoveItem( Critter* cr, uint item_id, uint count, uint8 to_slot)
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !item_id )
        SCRIPT_ERROR_R0( "Item id arg is zero." );
    Item* item = cr->GetItem( item_id, cr->IsPlayer() );
    if( !item )
        SCRIPT_ERROR_R0( "Item not found." );
    if( !count )
        count = item->GetCount();
    if( item->AccCritter.Slot == to_slot )
        return true;                                    // SCRIPT_ERROR_R0("To slot arg is equal of current item slot.");
    if( count > item->GetCount() )
        SCRIPT_ERROR_R0( "Item count arg is greater than items count." );
    bool result = cr->MoveItem( item->AccCritter.Slot, to_slot, item_id, count );
    if( !result )
        return false;             // SCRIPT_ERROR_R0("Fail to move item.");
    cr->Send_AddItem( item );
    return true;
}

ProtoItem* FOServer::SScriptFunc::Global_GetProtoItem( uint16 pid )
{
    ProtoItem* proto_item = ItemMngr.GetProtoItem( pid );
    // if(!proto_item) SCRIPT_ERROR_R0("Proto item not found.");
    return proto_item;
}

Item* FOServer::SScriptFunc::Global_GetItem( uint item_id )
{
    if( !item_id )
        SCRIPT_ERROR_R0( "Item id arg is zero." );
    Item* item = ItemMngr.GetItem( item_id, true );
    if( !item || item->IsNotValid )
        return NULL;
    return item;
}

void FOServer::SScriptFunc::Global_MoveItemCr( Item* item, uint count, Critter* to_cr )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "Item arg nullptr." );
    if( to_cr->IsNotValid )
        SCRIPT_ERROR_R( "Critter arg nullptr." );
    if( !count )
        count = item->GetCount();
    if( count > item->GetCount() )
        SCRIPT_ERROR_R( "Count arg is greater than maximum." );
    ItemMngr.MoveItem( item, count, to_cr );
}

void FOServer::SScriptFunc::Global_MoveItemMap( Item* item, uint count, Map* to_map, uint16 to_hx, uint16 to_hy )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "Item arg nullptr." );
    if( to_map->IsNotValid )
        SCRIPT_ERROR_R( "Container arg nullptr." );
    if( to_hx >= to_map->GetMaxHexX() || to_hy >= to_map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid hexex args." );
    if( !count )
        count = item->GetCount();
    if( count > item->GetCount() )
        SCRIPT_ERROR_R( "Count arg is greater than maximum." );
    ItemMngr.MoveItem( item, count, to_map, to_hx, to_hy );
}

void FOServer::SScriptFunc::Global_MoveItemCont( Item* item, uint count, Item* to_cont, uint stack_id )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "Item arg nullptr." );
    if( to_cont->IsNotValid )
        SCRIPT_ERROR_R( "Container arg nullptr." );
    if( !to_cont->IsContainer() )
        SCRIPT_ERROR_R( "Container arg is not container type." );
    if( !count )
        count = item->GetCount();
    if( count > item->GetCount() )
        SCRIPT_ERROR_R( "Count arg is greater than maximum." );
    ItemMngr.MoveItem( item, count, to_cont, stack_id );
}

void FOServer::SScriptFunc::Global_MoveItemsCr( ScriptArray& items, Critter* to_cr )
{
    if( to_cr->IsNotValid )
        SCRIPT_ERROR_R( "Critter arg nullptr." );
    for( int i = 0, j = items.GetSize(); i < j; i++ )
    {
        Item* item = *(Item**)items.At( i );
        if( !item || item->IsNotValid )
            continue;
        ItemMngr.MoveItem( item, item->GetCount(), to_cr );
    }
}

void FOServer::SScriptFunc::Global_MoveItemsMap( ScriptArray& items, Map* to_map, uint16 to_hx, uint16 to_hy )
{
    if( to_map->IsNotValid )
        SCRIPT_ERROR_R( "Container arg nullptr." );
    if( to_hx >= to_map->GetMaxHexX() || to_hy >= to_map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid hexex args." );
    for( int i = 0, j = items.GetSize(); i < j; i++ )
    {
        Item* item = *(Item**)items.At( i );
        if( !item || item->IsNotValid )
            continue;
        ItemMngr.MoveItem( item, item->GetCount(), to_map, to_hx, to_hy );
    }
}

void FOServer::SScriptFunc::Global_MoveItemsCont( ScriptArray& items, Item* to_cont, uint stack_id )
{
    if( to_cont->IsNotValid )
        SCRIPT_ERROR_R( "Container arg nullptr." );
    if( !to_cont->IsContainer() )
        SCRIPT_ERROR_R( "Container arg is not container type." );
    for( int i = 0, j = items.GetSize(); i < j; i++ )
    {
        Item* item = *(Item**)items.At( i );
        if( !item || item->IsNotValid )
            continue;
        ItemMngr.MoveItem( item, item->GetCount(), to_cont, stack_id );
    }
}

void FOServer::SScriptFunc::Global_DeleteItem( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "Item arg nullptr." );

    // Delete childs
    for( int i = 0; i < ITEM_MAX_CHILDS; i++ )
    {
        Item* child = item->GetChild( i );
        if( child && !child->IsNotValid )
            ItemMngr.ItemToGarbage( child );
    }

    // Delete item
    ItemMngr.ItemToGarbage( item );
}

void FOServer::SScriptFunc::Global_DeleteItems( ScriptArray& items )
{
    for( int i = 0, j = items.GetSize(); i < j; i++ )
    {
        Item* item = *(Item**)items.At( i );
        if( item && !item->IsNotValid )
            ItemMngr.ItemToGarbage( item );
    }
}

int64 FOServer::SScriptFunc::Global_WorldItemCount( uint16 pid )
{
    if( !ItemMngr.IsInitProto( pid ) )
        SCRIPT_ERROR_R0( "Invalid protoId arg." );
    return ItemMngr.GetItemStatistics( pid );
}

uint FOServer::SScriptFunc::Global_GetAllItems( uint16 pid, ScriptArray* items )
{
    ItemPtrVec game_items;
    ItemMngr.GetGameItems( game_items );
    ItemPtrVec game_items_;
    game_items_.reserve( game_items.size() );
    for( auto it = game_items.begin(), end = game_items.end(); it != end; ++it )
    {
        Item* item = *it;
        SYNC_LOCK( item );
        if( !item->IsNotValid && (!pid || pid == item->GetProtoId() ) )
            game_items_.push_back( item );
    }
    if( !game_items_.size() )
        return 0;
    if( items )
        Script::AppendVectorToArrayRef<Item*>( game_items_, items );
    return (uint)game_items_.size();
}

ScriptArray* FOServer::SScriptFunc::Global_GetItemDataMask( int mask_type )
{
    if( mask_type < 0 || mask_type >= ITEM_DATA_MASK_MAX )
        SCRIPT_ERROR_R0( "Invalid mask type arg." );
    ScriptArray* result = Script::CreateArray( "int8[]" );
    if( !result )
        return NULL;
    CharVec mask;
    for( uint i = 0; i < sizeof(Item::ItemData); i++ )
        mask.push_back( Item::ItemData::SendMask[mask_type][i] );
    Script::AppendVectorToArray( mask, result );
    return result;
}

bool FOServer::SScriptFunc::Global_SetItemDataMask( int mask_type, ScriptArray& mask )
{
    if( mask_type < 0 || mask_type >= ITEM_DATA_MASK_MAX )
        SCRIPT_ERROR_R0( "Invalid mask type arg." );
    if( mask.GetSize() != sizeof(Item::ItemData) )
        SCRIPT_ERROR_R0( "Invalid mask size." );
    for( uint i = 0; i < sizeof(Item::ItemData); i++ )
        Item::ItemData::SendMask[mask_type][i] = *(char*)mask.At( i );
    return true;
}
