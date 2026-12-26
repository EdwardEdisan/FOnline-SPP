#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "ItemManager.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Script.h"
#include "Text.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

uint FOClient::GetCurContainerItemId( const Rect& pos, int height, int scroll, ItemVec& cont )
{
    if( !IsCurInRect( pos ) )
        return 0;
    auto it = cont.begin();
    int  pos_cur = (GameOpt.MouseY - pos.T) / height;
    for( int i = 0; it != cont.end(); ++it, ++i )
    {
        if( i - scroll != pos_cur )
            continue;
        return (*it).GetId();
    }
    return 0;
}

void FOClient::ContainerDraw( const Rect& pos, int height, int scroll, ItemVec& cont, uint skip_id )
{
    int i = 0, i2 = 0;
    for( auto it = cont.begin(), end = cont.end(); it != end; ++it )
    {
        Item& item = *it;
        if( item.GetId() == skip_id )
            continue;
        if( i >= scroll && i < scroll + pos.H() / height )
        {
            AnyFrames* anim = ResMngr.GetInvAnim( item.GetPicInv() );
            if( anim )
                SprMngr.DrawSpriteSize( anim->GetCurSprId(), pos.L, pos.T + (i2 * height), (float)pos.W(), (float)height, false, true, item.GetInvColor() );
            i2++;
        }
        i++;
    }

    SprMngr.Flush();

    i = 0, i2 = 0;
    for( auto it = cont.begin(), end = cont.end(); it != end; ++it )
    {
        Item& item = *it;
        if( item.GetId() == skip_id )
            continue;
        if( i >= scroll && i < scroll + pos.H() / height )
        {
			if (item.GetCount() > 1)
				SprMngr.DrawStr(Rect(pos.L, pos.T + (i2 * height), pos.R, pos.T + (i2 * height) + height), Str::FormatBuf("x%u", item.GetCount()), 0, COLOR_TEXT_WHITE, inventoryFont);

			//	enable this to show deterioration in client inventory
			int brokenCount = 100 - item.Data.BrokenCount;
			int currentDura = 100 - item.Data.Deterioration / 100;
			int pixelCorrect = 0;
			if (currentDura < 10) {
				pixelCorrect = 7;
			}
			if (currentDura % 10 == 1 || currentDura / 10 == 1) {
				pixelCorrect += 2;
			}
			uint color = (currentDura > 66 ? COLOR_TEXT_DDGREEN : (currentDura > 33 ? COLOR_TEXT_SAND : (currentDura > 0 ? COLOR_TEXT_DDRED : COLOR_XRGB(90, 90, 90))));
			if (currentDura < 100 && HexMngr.ShowItemDurability)
				SprMngr.DrawStr(Rect(pos.L + 28 + pixelCorrect, pos.T + (i2 * height) + height - 8, pos.R, pos.T + (i2 * height) + height), (color != COLOR_XRGB(90, 90, 90) ? Str::FormatBuf("%u/%u", currentDura, brokenCount) : Str::FormatBuf("Broken")), FONT_FLAG_BORDERED, color, inventoryFont);
            i2++;
        }
        i++;
    }
}

Item* FOClient::GetContainerItem( ItemVec& cont, uint id )
{
    auto it = std::find( cont.begin(), cont.end(), id );
    return it != cont.end() ? &(*it) : NULL;
}

void FOClient::CollectContItems()
{
    InvContInit.clear();
    if( Chosen )
        Chosen->GetInvItems( InvContInit );

    if( IsScreenPresent( CLIENT_SCREEN_BARTER ) )
    {
        // Manage offered items
        for( auto it = BarterCont1oInit.begin(); it != BarterCont1oInit.end();)
        {
            Item& item = *it;
            auto  it_ = std::find( InvContInit.begin(), InvContInit.end(), item.GetId() );
            if( it_ == InvContInit.end() || (*it_).GetCount() < item.GetCount() )
                it = BarterCont1oInit.erase( it );
            else
                ++it;
        }
        for( auto it = InvContInit.begin(); it != InvContInit.end();)
        {
            Item& item = *it;
            auto  it_ = std::find( BarterCont1oInit.begin(), BarterCont1oInit.end(), item.GetId() );
            if( it_ != BarterCont1oInit.end() )
            {
                Item& item_ = *it_;

                uint  count = item_.GetCount();
                item_.Data = item.Data;
                item_.Count_Set( count );

                if( item.IsStackable() )
                    item.Count_Sub( item_.GetCount() );
                if( !item.IsStackable() || !item.GetCount() )
                {
                    it = InvContInit.erase( it );
                    continue;
                }
            }
            ++it;
        }
    }

    ProcessItemsCollection( ITEM_COLLECTION_INVENTORY, InvContInit, InvCont );
    ProcessItemsCollection( ITEM_COLLECTION_USE, InvContInit, UseCont );
    ProcessItemsCollection( ITEM_COLLECTION_BARTER, InvContInit, BarterCont1 );
    ProcessItemsCollection( ITEM_COLLECTION_BARTER_OFFER, BarterCont1oInit, BarterCont1o );
    ProcessItemsCollection( ITEM_COLLECTION_BARTER_OPPONENT, BarterCont2Init, BarterCont2 );
    ProcessItemsCollection( ITEM_COLLECTION_BARTER_OPPONENT_OFFER, BarterCont2oInit, BarterCont2o );
    ProcessItemsCollection( ITEM_COLLECTION_PICKUP, InvContInit, PupCont1 );
    ProcessItemsCollection( ITEM_COLLECTION_PICKUP_FROM, PupCont2Init, PupCont2 );
}

void FOClient::ProcessItemsCollection( int collection, ItemVec& init_items, ItemVec& result )
{
    // Default result
    result = init_items;
    if( result.empty() )
        return;

    // Prepare to call
    if( Script::PrepareContext( ClientFunctions.ItemsCollection, _FUNC_, "Game" ) )
    {
        // Create script array
        ScriptArray* arr = Script::CreateArray( "ItemCl@[]" );
        if( arr )
        {
            // Clone to script array
            ItemPtrVec items_ptr;
            items_ptr.reserve( init_items.size() );
            for( auto it = init_items.begin(), end = init_items.end(); it != end; ++it )
                items_ptr.push_back( (*it).Clone() );
            Script::AppendVectorToArrayRef( items_ptr, arr );

            // Call
            Script::SetArgUInt( collection );
            Script::SetArgObject( arr );
            if( Script::RunPrepared() )
            {
                // Copy from script to std array
                ItemPtrVec result_items_ptr;
                Script::AssignScriptArrayInVector( result_items_ptr, arr );

                // Copy to result array
                result.clear();
                for( auto it = result_items_ptr.begin(), end = result_items_ptr.end(); it != end; ++it )
                {
                    Item* item = *it;
                    if( item )
                        result.push_back( *item );
                }
            }

            // Release items
            for( auto it = items_ptr.begin(), end = items_ptr.end(); it != end; ++it )
                (*it)->Release();
            arr->Release();
        }
    }
}

void FOClient::UpdateContLexems( ItemVec& cont, uint item_id, const char* messageLexems )
{
    auto it = std::find( cont.begin(), cont.end(), item_id );
    if( it != cont.end() )
        (*it).Lexems = messageLexems;
}

void FOClient::PupDraw()
{
    SprMngr.DrawSprite( PupPMain, PupX, PupY );

    if( !Chosen )
        return;

    // Info window
    if( PupTransferType == TRANSFER_HEX_CONT_UP || PupTransferType == TRANSFER_HEX_CONT_DOWN || PupTransferType == TRANSFER_FAR_CONT )
    {
        ProtoItem* proto_item = ItemMngr.GetProtoItem( PupContPid );
        if( proto_item )
        {
            AnyFrames* anim = ResMngr.GetItemAnim( proto_item->PicMap, proto_item->Dir );
            if( anim )
                SprMngr.DrawSpriteSize( anim->GetSprId( anim->GetCnt() - 1 ), PupWInfo[0] + PupX, PupWInfo[1] + PupY, (float)PupWInfo.W(), (float)PupWInfo.H(), false, true );
        }
    }
    else if( PupTransferType == TRANSFER_CRIT_STEAL || PupTransferType == TRANSFER_CRIT_LOOT || PupTransferType == TRANSFER_FAR_CRIT )
    {
        CritterCl* cr = HexMngr.GetCritter( PupContId );
        if( cr )
            cr->DrawStay( Rect( PupWInfo, PupX, PupY ) );
    }

    // Button Ok
    if( IfaceHold == IFACE_PUP_OK )
        SprMngr.DrawSprite( PupPBOkOn, PupBOk[0] + PupX, PupBOk[1] + PupY );

    // Button Take All
    if( IfaceHold == IFACE_PUP_TAKEALL )
        SprMngr.DrawSprite( PupPTakeAllOn, PupBTakeAll[0] + PupX, PupBTakeAll[1] + PupY );

    // Scrolling Buttons Window 1
    if( PupScroll1 <= 0 )
        SprMngr.DrawSprite( PupPBScrUpOff1, PupBScrUp1[0] + PupX, PupBScrUp1[1] + PupY );
    else if( IfaceHold == IFACE_PUP_SCRUP1 )
        SprMngr.DrawSprite( PupPBScrUpOn1, PupBScrUp1[0] + PupX, PupBScrUp1[1] + PupY );

    int count_items = (int)Chosen->GetItemsCountInv();
    if( PupScroll1 >= count_items - (PupWCont1[3] - PupWCont1[1]) / PupHeightItem1 )
        SprMngr.DrawSprite( PupPBScrDwOff1, PupBScrDw1[0] + PupX, PupBScrDw1[1] + PupY );
    else if( IfaceHold == IFACE_PUP_SCRDOWN1 )
        SprMngr.DrawSprite( PupPBScrDwOn1, PupBScrDw1[0] + PupX, PupBScrDw1[1] + PupY );

    // Scrolling Buttons Window 2
    if( PupScroll2 <= 0 )
        SprMngr.DrawSprite( PupPBScrUpOff2, PupBScrUp2[0] + PupX, PupBScrUp2[1] + PupY );
    else if( IfaceHold == IFACE_PUP_SCRUP2 )
        SprMngr.DrawSprite( PupPBScrUpOn2, PupBScrUp2[0] + PupX, PupBScrUp2[1] + PupY );

    count_items = (int)PupCont2.size();
    if( PupScroll2 >= count_items - (PupWCont2[3] - PupWCont2[1]) / PupHeightItem2 )
        SprMngr.DrawSprite( PupPBScrDwOff2, PupBScrDw2[0] + PupX, PupBScrDw2[1] + PupY );
    else if( IfaceHold == IFACE_PUP_SCRDOWN2 )
        SprMngr.DrawSprite( PupPBScrDwOn2, PupBScrDw2[0] + PupX, PupBScrDw2[1] + PupY );

    // Scrolling critters
    if( PupGetLootCrits().size() > 1 )
    {
        if( IfaceHold == IFACE_PUP_SCRCR_L )
            SprMngr.DrawSprite( PupBNextCritLeftPicDown, PupBNextCritLeft[0] + PupX, PupBNextCritLeft[1] + PupY );
        else
            SprMngr.DrawSprite( PupBNextCritLeftPicUp, PupBNextCritLeft[0] + PupX, PupBNextCritLeft[1] + PupY );

        if( IfaceHold == IFACE_PUP_SCRCR_R )
            SprMngr.DrawSprite( PupBNextCritRightPicDown, PupBNextCritRight[0] + PupX, PupBNextCritRight[1] + PupY );
        else
            SprMngr.DrawSprite( PupBNextCritRightPicUp, PupBNextCritRight[0] + PupX, PupBNextCritRight[1] + PupY );
    }

    // Items
    ContainerDraw( Rect( PupWCont1, PupX, PupY ), PupHeightItem1, PupScroll1, PupCont1, IfaceHold == IFACE_PUP_CONT1 ? PupHoldId : 0 );
    ContainerDraw( Rect( PupWCont2, PupX, PupY ), PupHeightItem2, PupScroll2, PupCont2, IfaceHold == IFACE_PUP_CONT2 ? PupHoldId : 0 );
}

void FOClient::PupLMouseDown()
{
    PupHoldId = 0;
    IfaceHold = IFACE_NONE;
    if( !Chosen )
        return;

    if( IsCurInRect( PupWCont1, PupX, PupY ) )
    {
        PupHoldId = GetCurContainerItemId( Rect( PupWCont1, PupX, PupY ), PupHeightItem1, PupScroll1, PupCont1 );
        if( PupHoldId )
            IfaceHold = IFACE_PUP_CONT1;
    }
    else if( IsCurInRect( PupWCont2, PupX, PupY ) )
    {
        PupHoldId = GetCurContainerItemId( Rect( PupWCont2, PupX, PupY ), PupHeightItem2, PupScroll2, PupCont2 );
        if( PupHoldId )
            IfaceHold = IFACE_PUP_CONT2;
    }
    else if( IsCurInRect( PupBOk, PupX, PupY ) )
        IfaceHold = IFACE_PUP_OK;
    else if( IsCurInRect( PupBScrUp1, PupX, PupY ) )
    {
        Timer::StartAccelerator( ACCELERATE_PUP_SCRUP1 );
        IfaceHold = IFACE_PUP_SCRUP1;
    }
    else if( IsCurInRect( PupBScrDw1, PupX, PupY ) )
    {
        Timer::StartAccelerator( ACCELERATE_PUP_SCRDOWN1 );
        IfaceHold = IFACE_PUP_SCRDOWN1;
    }
    else if( IsCurInRect( PupBScrUp2, PupX, PupY ) )
    {
        Timer::StartAccelerator( ACCELERATE_PUP_SCRUP2 );
        IfaceHold = IFACE_PUP_SCRUP2;
    }
    else if( IsCurInRect( PupBScrDw2, PupX, PupY ) )
    {
        Timer::StartAccelerator( ACCELERATE_PUP_SCRDOWN2 );
        IfaceHold = IFACE_PUP_SCRDOWN2;
    }
    else if( IsCurInRect( PupBTakeAll, PupX, PupY ) )
        IfaceHold = IFACE_PUP_TAKEALL;
    else if( IsCurInRect( PupBNextCritLeft, PupX, PupY ) && PupGetLootCrits().size() > 1 )
    {
        if( Chosen->IsFree() && ChosenAction.empty() )
            IfaceHold = IFACE_PUP_SCRCR_L;
    }
    else if( IsCurInRect( PupBNextCritRight, PupX, PupY ) && PupGetLootCrits().size() > 1 )
    {
        if( Chosen->IsFree() && ChosenAction.empty() )
            IfaceHold = IFACE_PUP_SCRCR_R;
    }
    else if( IsCurInRect( PupWMain, PupX, PupY ) )
    {
        PupVectX = GameOpt.MouseX - PupX;
        PupVectY = GameOpt.MouseY - PupY;
        IfaceHold = IFACE_PUP_MAIN;
    }

    if( IsCurMode( CURSOR_DEFAULT ) && (IfaceHold == IFACE_PUP_CONT1 || IfaceHold == IFACE_PUP_CONT2) )
    {
        IfaceHold = IFACE_NONE;
        LMenuTryActivate();
    }
}

void FOClient::PupLMouseUp()
{
    if( !Chosen )
        IfaceHold = IFACE_NONE;

    switch( IfaceHold )
    {
        case IFACE_PUP_CONT2:
        {
            if( !IsCurInRect( PupWCont1, PupX, PupY ) )
                break;

            auto it = std::find( PupCont2.begin(), PupCont2.end(), PupHoldId );
            if( it != PupCont2.end() )
            {
                Item& item = *it;
                if( item.GetCount() > 1 )
                    SplitStart( &item, IFACE_PUP_CONT2 );
                else
                    SetAction( CHOSEN_MOVE_ITEM_CONTAINER, PupHoldId, IFACE_PUP_CONT2, 1 );
            }
            break;
        }
        case IFACE_PUP_CONT1:
        {
            if( !IsCurInRect( PupWCont2, PupX, PupY ) )
                break;

            auto it = std::find( PupCont1.begin(), PupCont1.end(), PupHoldId );
            if( it != PupCont1.end() )
            {
                Item& item = *it;
                if( item.GetCount() > 1 )
                    SplitStart( &item, IFACE_PUP_CONT1 );
                else
                    SetAction( CHOSEN_MOVE_ITEM_CONTAINER, PupHoldId, IFACE_PUP_CONT1, 1 );
            }
            break;
        }
        case IFACE_PUP_OK:
        {
            if( !IsCurInRect( PupBOk, PupX, PupY ) )
                break;
            ShowScreen( CLIENT_SCREEN_NONE );
            break;
        }
        case IFACE_PUP_SCRUP1:
        {
            if( !IsCurInRect( PupBScrUp1, PupX, PupY ) )
                break;
            if( PupScroll1 > 0 )
                PupScroll1--;
            break;
        }
        case IFACE_PUP_SCRDOWN1:
        {
            if( !IsCurInRect( PupBScrDw1, PupX, PupY ) )
                break;
            if( PupScroll1 < (int)Chosen->GetItemsCountInv() - (PupWCont2[3] - PupWCont2[1]) / PupHeightItem2 )
                PupScroll1++;
            break;
        }
        case IFACE_PUP_SCRUP2:
        {
            if( !IsCurInRect( PupBScrUp2, PupX, PupY ) )
                break;
            if( PupScroll2 > 0 )
                PupScroll2--;
            break;
        }
        case IFACE_PUP_SCRDOWN2:
        {
            if( !IsCurInRect( PupBScrDw2, PupX, PupY ) )
                break;
            if( PupScroll2 < (int)PupCont2.size() - (PupWCont1[3] - PupWCont1[1]) / PupHeightItem1 )
                PupScroll2++;
            break;
        }
        case IFACE_PUP_TAKEALL:
        {
            if( PupTransferType == TRANSFER_CRIT_STEAL )
                break;
            if( !IsCurInRect( PupBTakeAll, PupX, PupY ) )
                break;
            SetAction( CHOSEN_TAKE_ALL );
            break;
        }
        case IFACE_PUP_SCRCR_L:
        {
            if( !IsCurInRect( PupBNextCritLeft, PupX, PupY ) )
                break;
            if( !Chosen->IsFree() || !ChosenAction.empty() )
                break;
            uint cnt = (uint)PupGetLootCrits().size();
            if( cnt < 2 )
                break;
            if( !PupScrollCrit )
                PupScrollCrit = cnt - 1;
            else
                PupScrollCrit--;
            CritterCl* cr = PupGetLootCrit( PupScrollCrit );
            if( !cr )
                break;
            SetAction( CHOSEN_PICK_CRITTER, cr->GetId(), 0 );
            break;
        }
        case IFACE_PUP_SCRCR_R:
        {
            if( !IsCurInRect( PupBNextCritRight, PupX, PupY ) )
                break;
            if( !Chosen->IsFree() || !ChosenAction.empty() )
                break;
            uint cnt = (uint)PupGetLootCrits().size();
            if( cnt < 2 )
                break;
            if( PupScrollCrit + 1 >= (int)cnt )
                PupScrollCrit = 0;
            else
                PupScrollCrit++;
            CritterCl* cr = PupGetLootCrit( PupScrollCrit );
            if( !cr )
                break;
            SetAction( CHOSEN_PICK_CRITTER, cr->GetId(), 0 );
            break;
        }
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
    PupHoldId = 0;
}

void FOClient::PupMouseMove()
{
	bool foundItem = false;
	//	pickup (loot)
	if (IsCurInRect(PupWCont1, PupX, PupY)) {
		uint itemId = GetCurContainerItemId(Rect(PupWCont1, PupX, PupY), PupHeightItem1, PupScroll1, PupCont1);
		auto it = std::find(PupCont1.begin(), PupCont1.end(), itemId);
		if (it != PupCont1.end()) {
			Item& item = *it;
			invMouseMoveASCallback(&item,
				PupWCont1.L + PupX,
				PupWCont1.R + PupX,
				PupWCont1.T + PupY + ((GameOpt.MouseY - PupWCont1.T - PupY) / PupHeightItem1) * PupHeightItem1,
				PupWCont1.B + PupY + ((GameOpt.MouseY - PupWCont1.B - PupY) / PupHeightItem1) * PupHeightItem1,
				true);
			foundItem = true;
		}
	}
	if (IsCurInRect(PupWCont2, PupX, PupY)) {
		uint itemId = GetCurContainerItemId(Rect(PupWCont2, PupX, PupY), PupHeightItem2, PupScroll2, PupCont2);
		auto it = std::find(PupCont2.begin(), PupCont2.end(), itemId);
		if (it != PupCont2.end()) {
			Item& item = *it;
			invMouseMoveASCallback(&item,
				PupWCont2.L + PupX,
				PupWCont2.R + PupX,
				PupWCont2.T + PupY + ((GameOpt.MouseY - PupWCont2.T - PupY) / PupHeightItem2) * PupHeightItem2,
				PupWCont2.B + PupY + ((GameOpt.MouseY - PupWCont2.B - PupY) / PupHeightItem2) * PupHeightItem2,
				false);
			foundItem = true;
		}
	}
	if (!foundItem) {
		invMouseMoveASCallback(NULL, 0, 0, 0, 0, true);
	}


	if( IfaceHold == IFACE_PUP_MAIN )
    {
        PupX = GameOpt.MouseX - PupVectX;
        PupY = GameOpt.MouseY - PupVectY;

        if( PupX < 0 )
            PupX = 0;
        if( PupX + PupWMain[2] > MODE_WIDTH )
            PupX = MODE_WIDTH - PupWMain[2];
        if( PupY < 0 )
            PupY = 0;
        // if(PupY+PupWMain[3]>IntY) PupY=IntY-PupWMain[3];
        if( PupY + PupWMain[3] > MODE_HEIGHT )
            PupY = MODE_HEIGHT - PupWMain[3];
    }
}

void FOClient::PupRMouseDown()
{
    SetCurCastling( CURSOR_DEFAULT, CURSOR_HAND );
}

void FOClient::PupTransfer( uint item_id, uint cont, uint count )
{
    if( !count )
        return;

    // From Chosen to container
    if( cont == IFACE_PUP_CONT1 )
    {
        Item* item = Chosen->GetItem( item_id );
        if( !item )
            return;

        PupLastPutId = item_id;
        Net_SendItemCont( PupTransferType, PupContId, item_id, count, CONTAINER_PUT );
        WaitPing();
    }
    // From container to Chosen
    else if( cont == IFACE_PUP_CONT2 )
    {
        auto it = std::find( PupCont2Init.begin(), PupCont2Init.end(), item_id );
        if( it == PupCont2Init.end() )
            return;
        Item& item = *it;

        if( item.IsStackable() && count < item.GetCount() )
            item.Count_Sub( count );
        else
            PupCont2Init.erase( it );

        Net_SendItemCont( PupTransferType, PupContId, item_id, count, CONTAINER_GET );
        WaitPing();
    }
    CollectContItems();
}

CritVec& FOClient::PupGetLootCrits()
{
    static CritVec loot;
    loot.clear();
    if( PupTransferType != TRANSFER_CRIT_LOOT )
        return loot;
    CritterCl* loot_cr = HexMngr.GetCritter( PupContId );
    if( !loot_cr || !loot_cr->IsDead() )
        return loot;
    Field& f = HexMngr.GetField( loot_cr->GetHexX(), loot_cr->GetHexY() );
    for( uint i = 0, j = (uint)f.DeadCrits.size(); i < j; i++ )
        if( !f.DeadCrits[i]->IsRawParam( MODE_NO_LOOT ) )
            loot.push_back( f.DeadCrits[i] );
    return loot;
}

CritterCl* FOClient::PupGetLootCrit( int scroll )
{
    CritVec& loot = PupGetLootCrits();
    for( uint i = 0, j = (uint)loot.size(); i < j; i++ )
        if( i == (uint)scroll )
            return loot[i];
    return NULL;
}
