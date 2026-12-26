#include "Core.h"

#include "Client.h"
#include "CraftManager.h"
#include "GameOptions.h"
#include "ItemManager.h"
#include "Log.h"
#include "MsgStr.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "Text.h"
#include "Timer.h"
#include "Utils.h"
#include "ClientNetBuffer.h"

using namespace std;

void FOClient::Net_OnSomeItem()
{
    uint           item_id;
    uint16         item_pid;
    uint8          slot;
    Item::ItemData data;
    Bin >> item_id;
    Bin >> item_pid;
    Bin >> slot;
    Bin.Pop( (char*)&data, sizeof(data) );

    ProtoItem* proto_item = ItemMngr.GetProtoItem( item_pid );
    if( !proto_item )
    {
        WriteLogF( _FUNC_, " - Proto item<%u> not found.\n", item_pid );
        return;
    }

    SomeItem.Id = item_id;
    SomeItem.AccCritter.Slot = slot;
    SomeItem.Init( proto_item );
    SomeItem.Data = data;
}

void FOClient::Net_OnChosenClearItems()
{
    if( Chosen )
    {
        if( Chosen->IsHaveLightSources() )
            HexMngr.RebuildLight();
        Chosen->EraseAllItems();
    }
    CollectContItems();
}

/**
*	AS item add/remove callbacks:
*	Here we have an issue when splitting items, AS will show same amount removed as added, it is bugged somehow.
*	This does not happen when buying with barter for example.
*/
void FOClient::Net_OnChosenAddItem()
{
    uint   item_id;
    uint16 pid;
    uint8  slot;
    Bin >> item_id;
    Bin >> pid;
    Bin >> slot;

	uint itemsRemoved = 0;
	uint itemsAdded = 0;

    Item* item = NULL;
    uint8 prev_slot = SLOT_INV;
    uint  prev_light_hash = 0;
    if( Chosen )
    {
        item = Chosen->GetItem( item_id );
        if( item )
        {
            prev_slot = item->AccCritter.Slot;
            prev_light_hash = item->LightGetHash();
			itemsRemoved = item->GetCount();
			Chosen->EraseItem( item, false );
            item = NULL;
        }

        ProtoItem* proto_item = ItemMngr.GetProtoItem( pid );
        if( proto_item )
        {
            item = new Item();
            item->Id = item_id;
            item->Init( proto_item );
        }
    }

    if( !item )
    {
        WriteLogF( _FUNC_, " - Can't create item, pid<%u>.\n", pid );
        Item::ItemData dummy;
        Bin.Pop( (char*)&dummy, sizeof(dummy) );
        return;
    }

    Bin.Pop( (char*)&item->Data, sizeof(item->Data) );
    item->Accessory = ITEM_ACCESSORY_CRITTER;
    item->AccCritter.Slot = slot;
    if( item != Chosen->ItemSlotMain || !item->IsWeapon() )
        item->SetMode( item->Data.Mode );

	itemsAdded = item->GetCount();
    Chosen->AddItem( item );

    if( slot == SLOT_HAND1 || prev_slot == SLOT_HAND1 )
        RebuildLookBorders = true;
    if( item->LightGetHash() != prev_light_hash && (slot != SLOT_INV || prev_slot != SLOT_INV) )
        HexMngr.RebuildLight();
	if (item->IsHidden()) {
		Chosen->EraseItem(item, true);
	} else {
		//	Need to do this shit in case of stackables
		const float netGain = static_cast<float>( static_cast<int64>( itemsAdded ) - itemsRemoved );
		if (itemsAdded > itemsRemoved) {
			//	Player received an item
			addItemASCallback(item, netGain, "Net_OnChosenAddItem() :: NET GAIN");
		}
		else {
			//	Player lost items, return their currnet item amount in case of stackables
			addItemASCallback(item, netGain, "Net_OnChosenAddItem() :: NET LOSS");
		}
	}
    CollectContItems();
}

void FOClient::addItemASCallback(Item* item, float netGain, string debugMessage) {
	if (Script::PrepareContext(ClientFunctions.ItemInvIn, _FUNC_, "Game"))
	{
		Script::SetArgObject(item);
		Script::SetArgFloat(netGain);
		Script::SetArgObject(new ScriptString(debugMessage));
		Script::RunPrepared();
	}
}

void FOClient::removeItemASCallback(Item* item, float netGain, string debugMessage) {
	if (Script::PrepareContext(ClientFunctions.ItemInvOut, _FUNC_, "Game"))
	{
		Script::SetArgObject(item);
		Script::SetArgFloat(netGain);
		Script::SetArgObject(new ScriptString(debugMessage));
		Script::RunPrepared();
	}
}


void FOClient::Net_OnChosenEraseItem()
{
    uint item_id;
    Bin >> item_id;

    if( !Chosen )
    {
        WriteLogF( _FUNC_, " - Chosen is not created.\n" );
        return;
    }

    Item* item = Chosen->GetItem( item_id );
    if( !item )
    {
        WriteLogF( _FUNC_, " - Item not found, id<%u>.\n", item_id );
        return;
    }

	removeItemASCallback(item, -(float)(item->GetCount()), "Net_OnChosenEraseItem()");

	if( item->IsLight() && item->AccCritter.Slot != SLOT_INV )
        HexMngr.RebuildLight();
    Chosen->EraseItem( item, true );
    CollectContItems();
}

void FOClient::Net_OnAddItemOnMap()
{
    uint           item_id;
    uint16         item_pid;
    uint16         item_x;
    uint16         item_y;
    uint8          is_added;
    Item::ItemData data;
    Bin >> item_id;
    Bin >> item_pid;
    Bin >> item_x;
    Bin >> item_y;
    Bin >> is_added;
    Bin.Pop( (char*)&data, sizeof(data) );

    if( HexMngr.IsMapLoaded() )
    {
        HexMngr.AddItem( item_id, item_pid, item_x, item_y, is_added != 0, &data );
    }
    else     // Global map car
    {
        ProtoItem* proto_item = ItemMngr.GetProtoItem( item_pid );
        if( proto_item && proto_item->IsCar() )
        {
            SAFEREL( GmapCar.Car );
            GmapCar.Car = new Item();
            GmapCar.Car->Id = item_id;
            GmapCar.Car->Init( proto_item );
            GmapCar.Car->Data = data;
        }
    }

    Item* item = HexMngr.GetItemById( item_id );
    if( item && Script::PrepareContext( ClientFunctions.ItemMapIn, _FUNC_, "Game" ) )
    {
        Script::SetArgObject( item );
        Script::RunPrepared();
    }

    // Refresh borders
    if( item && !item->IsRaked() )
        RebuildLookBorders = true;
}

void FOClient::Net_OnChangeItemOnMap()
{
    uint           item_id;
    Item::ItemData data;
    Bin >> item_id;
    Bin.Pop( (char*)&data, sizeof(data) );

    Item* item = HexMngr.GetItemById( item_id );
    bool  is_raked = (item && item->IsRaked() );

    HexMngr.ChangeItem( item_id, data );

    if( item && Script::PrepareContext( ClientFunctions.ItemMapChanged, _FUNC_, "Game" ) )
    {
        Item* prev_state = new Item( *item );
        prev_state->IsHexAllocation = false;
        prev_state->RefCounter = 1;
        prev_state->Data = data;
        Script::SetArgObject( item );
        Script::SetArgObject( prev_state );
        Script::RunPrepared();
        prev_state->Release();
    }

    // Refresh borders
    if( item && is_raked != item->IsRaked() )
        RebuildLookBorders = true;
}

void FOClient::Net_OnEraseItemFromMap()
{
    uint item_id;
    bool is_deleted;
    Bin >> item_id;
    Bin >> is_deleted;

    HexMngr.FinishItem( item_id, is_deleted );

    Item* item = HexMngr.GetItemById( item_id );
    if( item && Script::PrepareContext( ClientFunctions.ItemMapOut, _FUNC_, "Game" ) )
    {
        Script::SetArgObject( item );
        Script::RunPrepared();
    }

    // Refresh borders
    if( item && !item->IsRaked() )
        RebuildLookBorders = true;
}

void FOClient::Net_OnAnimateItem()
{
    uint  item_id;
    uint8 from_frm;
    uint8 to_frm;
    Bin >> item_id;
    Bin >> from_frm;
    Bin >> to_frm;

    ItemHex* item = HexMngr.GetItemById( item_id );
    if( item )
        item->SetAnim( from_frm, to_frm );
}

void FOClient::Net_OnContainerInfo()
{
    uint   msg_len;
    uint8  transfer_type;
    uint   talk_time;
    uint   cont_id;
    uint16 cont_pid;     // Or Barter K
    uint   items_count;
    Bin >> msg_len;
    Bin >> transfer_type;

    bool open_screen = (FLAG( transfer_type, 0x80 ) ? true : false);
    UNSETFLAG( transfer_type, 0x80 );

    if( transfer_type == TRANSFER_CLOSE )
    {
        if( IsScreenPresent( CLIENT_SCREEN_BARTER ) )
            HideScreen( CLIENT_SCREEN_BARTER );
        if( IsScreenPresent( CLIENT_SCREEN_PICKUP ) )
            HideScreen( CLIENT_SCREEN_PICKUP );
        return;
    }

    Bin >> talk_time;
    Bin >> cont_id;
    Bin >> cont_pid;
    Bin >> items_count;

    ItemVec item_container;
    for( uint i = 0; i < items_count; i++ )
    {
        uint           item_id;
        uint16         item_pid;
        Item::ItemData data;
        Bin >> item_id;
        Bin >> item_pid;
        Bin.Pop( (char*)&data, sizeof(data) );

        ProtoItem* proto_item = ItemMngr.GetProtoItem( item_pid );
        if( item_id && proto_item )
        {
            Item item;
            item.Init( proto_item );
            item.Id = item_id;
            item.Data = data;
            item_container.push_back( item );
        }
    }

    CHECK_IN_BUFF_ERROR;

    if( !Chosen )
        return;

    Item::SortItems( item_container );
    if( talk_time )
        DlgEndTick = Timer::GameTick() + talk_time;
    else
        DlgEndTick = 0;
    PupContId = cont_id;
    PupContPid = 0;

    if( transfer_type == TRANSFER_CRIT_BARTER )
    {
        PupTransferType = transfer_type;
        BarterK = cont_pid;
        BarterCount = items_count;
        BarterCont2Init.clear();
        BarterCont2Init = item_container;
        BarterScroll1o = 0;
        BarterScroll2o = 0;
        BarterCont1oInit.clear();
        BarterCont2oInit.clear();

        if( open_screen )
        {
            if( IsScreenPresent( CLIENT_SCREEN_DIALOG ) )
                HideScreen( CLIENT_SCREEN_DIALOG );
            if( !IsScreenPresent( CLIENT_SCREEN_BARTER ) )
                ShowScreen( CLIENT_SCREEN_BARTER );
            BarterScroll1 = 0;
            BarterScroll2 = 0;
            BarterText = "";
            DlgMainTextCur = 0;
            DlgMainTextLinesReal = SprMngr.GetLinesCount( DlgWText.W(), 0, BarterText.c_str(), dialogFont);
        }
    }
    else
    {
        PupTransferType = transfer_type;
        PupContPid = (transfer_type == TRANSFER_HEX_CONT_UP || transfer_type == TRANSFER_HEX_CONT_DOWN || transfer_type == TRANSFER_FAR_CONT ? cont_pid : 0);
        PupCount = items_count;
        PupCont2Init.clear();
        PupCont2Init = item_container;
        PupScrollCrit = 0;
        PupLastPutId = 0;

        if( open_screen )
        {
            if( !IsScreenPresent( CLIENT_SCREEN_PICKUP ) )
                ShowScreen( CLIENT_SCREEN_PICKUP );
            PupScroll1 = 0;
            PupScroll2 = 0;
        }

        if( PupTransferType == TRANSFER_CRIT_LOOT )
        {
            CritVec& loot = PupGetLootCrits();
            for( uint i = 0, j = (uint)loot.size(); i < j; i++ )
            {
                if( loot[i]->GetId() == PupContId )
                {
                    PupScrollCrit = i;
                    break;
                }
            }
        }
    }

    CollectContItems();
}

void FOClient::Net_OnPlayersBarter()
{
    uint8 barter;
    uint  param;
    uint  param_ext;
    Bin >> barter;
    Bin >> param;
    Bin >> param_ext;

    switch( barter )
    {
        case BARTER_BEGIN:
        {
            CritterCl* cr = GetCritter( param );
            if( !cr )
                break;
            BarterText = FmtGameText( STR_BARTER_BEGIN, cr->GetName(),
                                      !FLAG( param_ext, 1 ) ? MsgGame->GetStr( STR_BARTER_OPEN_MODE ) : MsgGame->GetStr( STR_BARTER_HIDE_MODE ),
                                      !FLAG( param_ext, 2 ) ? MsgGame->GetStr( STR_BARTER_OPEN_MODE ) : MsgGame->GetStr( STR_BARTER_HIDE_MODE ) );
            BarterText += "\n";
            DlgMainTextCur = 0;
            DlgMainTextLinesReal = SprMngr.GetLinesCount( DlgWText.W(), 0, BarterText.c_str(), dialogFont);
            param_ext = (FLAG( param_ext, 2 ) ? true : false);
        }
        case BARTER_REFRESH:
        {
            CritterCl* cr = GetCritter( param );
            if( !cr )
                break;

            if( IsScreenPresent( CLIENT_SCREEN_DIALOG ) )
                HideScreen( CLIENT_SCREEN_DIALOG );
            if( !IsScreenPresent( CLIENT_SCREEN_BARTER ) )
                ShowScreen( CLIENT_SCREEN_BARTER );

            BarterIsPlayers = true;
            BarterOpponentId = param;
            BarterOpponentHide = (param_ext != 0);
            BarterOffer = false;
            BarterOpponentOffer = false;
            BarterCont2Init.clear();
            BarterCont1oInit.clear();
            BarterCont2oInit.clear();
            CollectContItems();
            break;
        }
        case BARTER_END:
        {
            if( IsScreenPlayersBarter() )
                ShowScreen( 0 );
            break;
        }
        case BARTER_TRY:
        {
            CritterCl* cr = GetCritter( param );
            if( !cr )
                break;
            ShowScreen( CLIENT_SCREEN_DIALOGBOX );
            DlgboxType = DIALOGBOX_BARTER;
            PBarterPlayerId = param;
            BarterOpponentHide = (param_ext != 0);
            PBarterHide = BarterOpponentHide;
            Str::Copy( DlgboxText, FmtGameText( STR_BARTER_DIALOGBOX, cr->GetName(), !BarterOpponentHide ? MsgGame->GetStr( STR_BARTER_OPEN_MODE ) : MsgGame->GetStr( STR_BARTER_HIDE_MODE ) ) );
            DlgboxWait = Timer::GameTick() + 20000;
            DlgboxButtonText[0] = MsgGame->GetStr( STR_DIALOGBOX_BARTER_OPEN );
            DlgboxButtonText[1] = MsgGame->GetStr( STR_DIALOGBOX_BARTER_HIDE );
            DlgboxButtonText[2] = MsgGame->GetStr( STR_DIALOGBOX_CANCEL );
            DlgboxButtonsCount = 3;
            break;
        }
        case BARTER_SET_SELF:
        case BARTER_SET_OPPONENT:
        {
            if( !IsScreenPlayersBarter() )
            {
                Net_SendPlayersBarter( BARTER_END, 0, 0 );
                break;
            }

            BarterOffer = false;
            BarterOpponentOffer = false;
            bool     is_hide = (barter == BARTER_SET_OPPONENT && BarterOpponentHide);
            ItemVec& cont = (barter == BARTER_SET_SELF ? InvContInit : BarterCont2Init);
            ItemVec& cont_o = (barter == BARTER_SET_SELF ? BarterCont1oInit : BarterCont2oInit);

            if( !is_hide )
            {
                auto it = std::find( cont.begin(), cont.end(), param );
                if( it == cont.end() || param_ext > (*it).GetCount() )
                {
                    Net_SendPlayersBarter( BARTER_REFRESH, 0, 0 );
                    break;
                }
                Item& citem = *it;
                auto  it_ = std::find( cont_o.begin(), cont_o.end(), param );
                if( it_ == cont_o.end() )
                {
                    cont_o.push_back( citem );
                    it_ = cont_o.begin() + cont_o.size() - 1;
                    (*it_).Count_Set( 0 );
                }
                (*it_).Count_Add( param_ext );
                citem.Count_Sub( param_ext );
                if( !citem.GetCount() || !citem.IsStackable() )
                    cont.erase( it );
            }
            else             // Hide
            {
                WriteLogF( _FUNC_, " - Invalid argument.\n" );
                Net_SendPlayersBarter( BARTER_END, 0, 0 );
                // See void FOClient::Net_OnPlayersBarterSetHide()
            }
            CollectContItems();
            break;
        }
        case BARTER_UNSET_SELF:
        case BARTER_UNSET_OPPONENT:
        {
            if( !IsScreenPlayersBarter() )
            {
                Net_SendPlayersBarter( BARTER_END, 0, 0 );
                break;
            }

            BarterOffer = false;
            BarterOpponentOffer = false;
            bool     is_hide = (barter == BARTER_UNSET_OPPONENT && BarterOpponentHide);
            ItemVec& cont = (barter == BARTER_UNSET_SELF ? InvContInit : BarterCont2Init);
            ItemVec& cont_o = (barter == BARTER_UNSET_SELF ? BarterCont1oInit : BarterCont2oInit);

            if( !is_hide )
            {
                auto it = std::find( cont_o.begin(), cont_o.end(), param );
                if( it == cont_o.end() || param_ext > (*it).GetCount() )
                {
                    Net_SendPlayersBarter( BARTER_REFRESH, 0, 0 );
                    break;
                }
                Item& citem = *it;
                auto  it_ = std::find( cont.begin(), cont.end(), param );
                if( it_ == cont.end() )
                {
                    cont.push_back( citem );
                    it_ = cont.begin() + cont.size() - 1;
                    (*it_).Count_Set( 0 );
                }
                (*it_).Count_Add( param_ext );
                citem.Count_Sub( param_ext );
                if( !citem.GetCount() || !citem.IsStackable() )
                    cont_o.erase( it );
            }
            else             // Hide
            {
                Item* citem = GetContainerItem( cont_o, param );
                if( !citem || param_ext > citem->GetCount() )
                {
                    Net_SendPlayersBarter( BARTER_REFRESH, 0, 0 );
                    break;
                }
                citem->Count_Sub( param_ext );
                if( !citem->GetCount() || !citem->IsStackable() )
                {
                    auto it = std::find( cont_o.begin(), cont_o.end(), param );
                    cont_o.erase( it );
                }
            }
            CollectContItems();
            break;
        }
        case BARTER_OFFER:
        {
            if( !IsScreenPlayersBarter() )
            {
                Net_SendPlayersBarter( BARTER_END, 0, 0 );
                break;
            }

            if( !param_ext )
                BarterOffer = (param != 0);
            else
                BarterOpponentOffer = (param != 0);

            if( BarterOpponentOffer && !BarterOffer )
            {
                CritterCl* cr = GetCritter( BarterOpponentId );
                if( !cr )
                    break;
                BarterText += FmtGameText( STR_BARTER_READY_OFFER, cr->GetName() );
                BarterText += "\n";
                DlgMainTextLinesReal = SprMngr.GetLinesCount( DlgWText.W(), 0, BarterText.c_str(), dialogFont);
            }
            break;
        }
        default:
            Net_SendPlayersBarter( BARTER_END, 0, 0 );
            break;
    }
}

void FOClient::Net_OnPlayersBarterSetHide()
{
    uint           id;
    uint16         pid;
    uint           count;
    Item::ItemData data;
    Bin >> id;
    Bin >> pid;
    Bin >> count;
    Bin.Pop( (char*)&data, sizeof(data) );

    if( !IsScreenPlayersBarter() )
    {
        Net_SendPlayersBarter( BARTER_END, 0, 0 );
        return;
    }

    ProtoItem* proto_item = ItemMngr.GetProtoItem( pid );
    if( !proto_item )
    {
        WriteLogF( _FUNC_, " - Proto target_item<%u> not found.\n", pid );
        Net_SendPlayersBarter( BARTER_REFRESH, 0, 0 );
        return;
    }

    Item* citem = GetContainerItem( BarterCont2oInit, id );
    if( !citem )
    {
        Item item;

        // hidden trade crash fix
        // faulty code preserved for future generations
        // memzero( &item, sizeof(item) );

        item.Init( proto_item );
        item.Id = id;
        item.Count_Set( count );
        BarterCont2oInit.push_back( item );
    }
    else
    {
        citem->Count_Add( count );
        citem->Data = data;
    }
    CollectContItems();
}

void FOClient::Net_OnItemLexems()
{
    uint   msg_len;
    uint   item_id;
    uint16 lexems_len;
    char   messageLexems[LEXEMS_SIZE];
    Bin >> msg_len;
    Bin >> item_id;
    Bin >> lexems_len;

    if( lexems_len >= LEXEMS_SIZE )
    {
        WriteLogF( _FUNC_, " - Invalid lexems length<%u>, disconnect.\n", lexems_len );
        IsConnected = false;
        return;
    }

    if( lexems_len )
        Bin.Pop( messageLexems, lexems_len );
    messageLexems[lexems_len] = 0;

    CHECK_IN_BUFF_ERROR;

    // Find on map
    Item* item = GetItem( item_id );
    if( item )
        item->Lexems = messageLexems;
    // Find in inventory
    item = (Chosen ? Chosen->GetItem( item_id ) : NULL);
    if( item )
        item->Lexems = messageLexems;
    // Find in containers
    UpdateContLexems( InvContInit, item_id, messageLexems );
    UpdateContLexems( BarterCont1oInit, item_id, messageLexems );
    UpdateContLexems( BarterCont2Init, item_id, messageLexems );
    UpdateContLexems( BarterCont2oInit, item_id, messageLexems );
    UpdateContLexems( PupCont2Init, item_id, messageLexems );
    UpdateContLexems( InvCont, item_id, messageLexems );
    UpdateContLexems( BarterCont1, item_id, messageLexems );
    UpdateContLexems( PupCont1, item_id, messageLexems );
    UpdateContLexems( UseCont, item_id, messageLexems );
    UpdateContLexems( BarterCont1o, item_id, messageLexems );
    UpdateContLexems( BarterCont2, item_id, messageLexems );
    UpdateContLexems( BarterCont2o, item_id, messageLexems );
    UpdateContLexems( PupCont2, item_id, messageLexems );

    // Some item
    if( SomeItem.GetId() == item_id )
        SomeItem.Lexems = messageLexems;
}

void FOClient::Net_OnCraftAsk()
{
    uint   msg_len;
    uint16 count;
    Bin >> msg_len;
    Bin >> count;

    FixShowCraft.clear();
    for( int i = 0; i < count; i++ )
    {
        uint craft_num;
        Bin >> craft_num;
        FixShowCraft.insert( craft_num );
    }

    CHECK_IN_BUFF_ERROR;

    if( IsScreenPresent( CLIENT_SCREEN_FIXBOY ) && FixMode == FIX_MODE_LIST )
        FixGenerate( FIX_MODE_LIST );
}

void FOClient::Net_OnCraftResult()
{
    uint8 craft_result;
    Bin >> craft_result;

    if( craft_result != CRAFT_RESULT_NONE )
    {
        FixResult = craft_result;
        FixGenerate( FIX_MODE_RESULT );
    }
}
