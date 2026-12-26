#include "Core.h"

#include "Client.h"
#include "ClientScriptError.h"
#include "ItemManager.h"
#include "Utils.h"

using namespace std;

bool FOClient::SScriptFunc::Item_IsStackable( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return item->IsStackable();
}

bool FOClient::SScriptFunc::Item_IsDeteriorable( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return item->IsDeteriorable();
}

uint FOClient::SScriptFunc::Item_GetScriptId( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return item->Data.ScriptId;
}

uint8 FOClient::SScriptFunc::Item_GetType( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    const int type = item->GetType();
    if( type < 0 || type > UINT8_MAX )
        SCRIPT_ERROR_R0( "Item type out of range." );
    return static_cast<uint8>( type );
}

uint16 FOClient::SScriptFunc::Item_GetProtoId( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return item->GetProtoId();
}

uint FOClient::SScriptFunc::Item_GetCount( Item* item )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return item->GetCount();
}

bool FOClient::SScriptFunc::Item_GetMapPosition( Item* item, uint16& hx, uint16& hy )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !Self->HexMngr.IsMapLoaded() )
        SCRIPT_ERROR_R0( "Map is not loaded." );
    switch( item->Accessory )
    {
        case ITEM_ACCESSORY_CRITTER:
        {
            CritterCl* cr = Self->GetCritter( item->AccCritter.Id );
            if( !cr )
                SCRIPT_ERROR_R0( "CritterCl accessory, CritterCl not found." );
            hx = cr->GetHexX();
            hy = cr->GetHexY();
            break;
        }
        case ITEM_ACCESSORY_HEX:
        {
            hx = item->AccHex.HexX;
            hy = item->AccHex.HexY;
            break;
        }
        case ITEM_ACCESSORY_CONTAINER:
        {

            if( item->GetId() == item->AccContainer.ContainerId )
                SCRIPT_ERROR_R0( "Container accessory, Crosslinks." );
            Item* cont = Self->GetItem( item->AccContainer.ContainerId );
            if( !cont )
                SCRIPT_ERROR_R0( "Container accessory, Container not found." );
            return Item_GetMapPosition( cont, hx, hy );         // Recursion
        }
        default:
            SCRIPT_ERROR_R0( "Unknown accessory." );
    }
    return true;
}

void FOClient::SScriptFunc::Item_Animate( Item* item, uint8 from_frame [[maybe_unused]], uint8 to_frame [[maybe_unused]] )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    #pragma MESSAGE("Implement Item_Animate.")
}

Item* FOClient::SScriptFunc::Item_GetChild( Item* item, uint childIndex [[maybe_unused]] )
{
    if( item->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    // Need implement
    #pragma MESSAGE("Implement Item_GetChild.")
    return NULL;
}

ProtoItem* FOClient::SScriptFunc::Global_GetProtoItem( uint16 proto_id )
{
    ProtoItem* proto_item = ItemMngr.GetProtoItem( proto_id );
    // if(!proto_item) SCRIPT_ERROR_R0("Proto item not found.");
    return proto_item;
}
