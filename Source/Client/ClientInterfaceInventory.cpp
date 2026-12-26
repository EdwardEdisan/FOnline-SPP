#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Script.h"
#include "Text.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void FOClient::InvDraw()
{
    // Check
    if( !Chosen )
        return;

    // Main pic
    SprMngr.DrawSprite( InvPWMain, InvX, InvY, COLOR_IFACE );

    // Scroll up
    if( InvScroll <= 0 )
        SprMngr.DrawSprite( InvPBScrUpOff, InvBScrUp[0] + InvX, InvBScrUp[1] + InvY );
    else
    {
        if( IfaceHold == IFACE_INV_SCRUP )
            SprMngr.DrawSprite( InvPBScrUpDw, InvBScrUp[0] + InvX, InvBScrUp[1] + InvY );
        else
            SprMngr.DrawSprite( InvPBScrUpUp, InvBScrUp[0] + InvX, InvBScrUp[1] + InvY );
    }

    // Scroll down
    if( InvScroll >= (int)InvCont.size() - (InvWInv[3] - InvWInv[1]) / InvHeightItem )
        SprMngr.DrawSprite( InvPBScrDwOff, InvBScrDn[0] + InvX, InvBScrDn[1] + InvY );
    else
    {
        if( IfaceHold == IFACE_INV_SCRDW )
            SprMngr.DrawSprite( InvPBScrDwDw, InvBScrDn[0] + InvX, InvBScrDn[1] + InvY );
        else
            SprMngr.DrawSprite( InvPBScrDwUp, InvBScrDn[0] + InvX, InvBScrDn[1] + InvY );
    }

    // Ok button
    if( IfaceHold == IFACE_INV_OK )
        SprMngr.DrawSprite( InvPBOkDw, InvBOk[0] + InvX, InvBOk[1] + InvY );
    else
        SprMngr.DrawSprite( InvPBOkUp, InvBOk[0] + InvX, InvBOk[1] + InvY );

    // Chosen
    Chosen->DrawStay( Rect( InvWChosen, InvX, InvY ) );

    // Slot Main
    if( Chosen->ItemSlotMain->GetId() && (IsCurMode( CURSOR_DEFAULT ) || IfaceHold != IFACE_INV_SLOT1) )
    {
        AnyFrames* anim = ResMngr.GetInvAnim( Chosen->ItemSlotMain->GetPicInv() );
        if( anim )
            SprMngr.DrawSpriteSize( anim->GetCurSprId(), InvWSlot1[0] + InvX, InvWSlot1[1] + InvY, (float)InvWSlot1.W(), (float)InvWSlot1.H(), false, true, Chosen->ItemSlotMain->GetInvColor() );
    }

    // Slot Extra
    if( Chosen->ItemSlotExt->GetId() && (IsCurMode( CURSOR_DEFAULT ) || IfaceHold != IFACE_INV_SLOT2) )
    {
        AnyFrames* anim = ResMngr.GetInvAnim( Chosen->ItemSlotExt->GetPicInv() );
        if( anim )
            SprMngr.DrawSpriteSize( anim->GetCurSprId(), InvWSlot2[0] + InvX, InvWSlot2[1] + InvY, (float)InvWSlot2.W(), (float)InvWSlot2.H(), false, true, Chosen->ItemSlotExt->GetInvColor() );
    }

    // Slot Armor
    if( Chosen->ItemSlotArmor->GetId() && (IsCurMode( CURSOR_DEFAULT ) || IfaceHold != IFACE_INV_ARMOR) )
    {
        AnyFrames* anim = ResMngr.GetInvAnim( Chosen->ItemSlotArmor->GetPicInv() );
        if( anim )
            SprMngr.DrawSpriteSize( anim->GetCurSprId(), InvWArmor[0] + InvX, InvWArmor[1] + InvY, (float)InvWArmor.W(), (float)InvWArmor.H(), false, true, Chosen->ItemSlotArmor->GetInvColor() );
    }

    // Extended slots
    for( auto it = SlotsExt.begin(), end = SlotsExt.end(); it != end; ++it )
    {
        SlotExt& se = *it;
        if( se.Region.IsZero() )
            continue;
        Item* item = Chosen->GetItemSlot( se.Index );
        if( !item || (!IsCurMode( CURSOR_DEFAULT ) && IfaceHold == IFACE_INV_SLOTS_EXT && item->GetId() == InvHoldId) )
            continue;
        AnyFrames* anim = ResMngr.GetInvAnim( item->GetPicInv() );
        if( !anim )
            continue;
        SprMngr.DrawSpriteSize( anim->GetCurSprId(), se.Region[0] + InvX, se.Region[1] + InvY, (float)se.Region.W(), (float)se.Region.H(), false, true, item->GetInvColor() );
    }

    // Items in inventory
    uint skip_id = 0;
    if( IsCurMode( CURSOR_HAND ) && IfaceHold == IFACE_INV_INV && InvHoldId )
        skip_id = InvHoldId;
    ContainerDraw( Rect( InvWInv, InvX, InvY ), InvHeightItem, InvScroll, InvCont, skip_id );

    if( InvItemInfo.empty() )
    {
        // Inventory info
        int         ox, oy;
        const char* result = FmtGenericDesc( DESC_INVENTORY_MAIN, ox, oy );
        if( result )
            SprMngr.DrawStr( Rect( InvWText, InvX + ox, InvY + oy ), result, FONT_FLAG_NOBREAK_LINE, 0U, inventoryFont );
        result = FmtGenericDesc( DESC_INVENTORY_SPECIAL, ox, oy );
        if( result )
            SprMngr.DrawStr( Rect( InvWText, InvX + ox, InvY + oy ), result, FONT_FLAG_NOBREAK_LINE, 0U, inventoryFont);
        result = FmtGenericDesc( DESC_INVENTORY_STATS, ox, oy );
        if( result )
            SprMngr.DrawStr( Rect( InvWText, InvX + ox, InvY + oy ), result, FONT_FLAG_NOBREAK_LINE, 0U, inventoryFont);
        result = FmtGenericDesc( DESC_INVENTORY_RESIST, ox, oy );
        if( result )
            SprMngr.DrawStr( Rect( InvWText, InvX + ox, InvY + oy ), result, FONT_FLAG_NOBREAK_LINE, 0U, inventoryFont);
    }
    else
    {
        // Item info
        SprMngr.DrawStr( Rect( InvWText, InvX, InvY ), InvItemInfo.c_str(), FONT_FLAG_SKIPLINES( InvItemInfoScroll ), 0U, inventoryFont);
    }
}

void FOClient::InvLMouseDown()
{
    IfaceHold = IFACE_NONE;
    InvHoldId = 0;
    InvFocus = INVF_NONE;
    if( !Chosen )
        return;

    if( IsCurInRect( InvWMain, InvX, InvY ) )
    {
        if( IsCurInRect( InvWInv, InvX, InvY ) )
        {
            InvHoldId = GetCurContainerItemId( Rect( InvWInv, InvX, InvY ), InvHeightItem, InvScroll, InvCont );
            if( InvHoldId )
                IfaceHold = IFACE_INV_INV;
        }
        else if( IsCurInRect( InvWSlot1, InvX, InvY ) && Chosen->ItemSlotMain->GetId() )
        {
            InvHoldId = Chosen->ItemSlotMain->GetId();
            IfaceHold = IFACE_INV_SLOT1;
        }
        else if( IsCurInRect( InvWSlot2, InvX, InvY ) && Chosen->ItemSlotExt->GetId() )
        {
            InvHoldId = Chosen->ItemSlotExt->GetId();
            IfaceHold = IFACE_INV_SLOT2;
        }
        else if( IsCurInRect( InvWArmor, InvX, InvY ) && Chosen->ItemSlotArmor->GetId() )
        {
            InvHoldId = Chosen->ItemSlotArmor->GetId();
            IfaceHold = IFACE_INV_ARMOR;
        }
        else if( IsCurInRect( InvBScrUp, InvX, InvY ) )
        {
            Timer::StartAccelerator( ACCELERATE_INV_SCRUP );
            IfaceHold = IFACE_INV_SCRUP;
        }
        else if( IsCurInRect( InvBScrDn, InvX, InvY ) )
        {
            Timer::StartAccelerator( ACCELERATE_INV_SCRDOWN );
            IfaceHold = IFACE_INV_SCRDW;
        }
        else if( IsCurInRect( InvBOk, InvX, InvY ) )
        {
            IfaceHold = IFACE_INV_OK;
        }
        else
        {
            // Try find extended slot
            for( auto it = SlotsExt.begin(), end = SlotsExt.end(); it != end; ++it )
            {
                SlotExt& se = *it;
                if( !se.Region.IsZero() && IsCurInRect( se.Region, InvX, InvY ) )
                {
                    Item* item = Chosen->GetItemSlot( se.Index );
                    if( item )
                    {
                        InvHoldId = item->GetId();
                        IfaceHold = IFACE_INV_SLOTS_EXT;
                        break;
                    }
                }
            }

            // Move screen
            if( IfaceHold == IFACE_NONE )
            {
                InvVectX = GameOpt.MouseX - InvX;
                InvVectY = GameOpt.MouseY - InvY;
                IfaceHold = IFACE_INV_MAIN;
            }
        }

        if( IsCurMode( CURSOR_DEFAULT ) && (IfaceHold == IFACE_INV_INV || IfaceHold == IFACE_INV_SLOT1 || IfaceHold == IFACE_INV_SLOT2 ||
                                            IfaceHold == IFACE_INV_ARMOR || IfaceHold == IFACE_INV_SLOTS_EXT) )
            LMenuTryActivate();
    }
}

void FOClient::InvLMouseUp()
{
    if( !Chosen )
        return;
    if( IsCurMode( CURSOR_HAND ) && (IfaceHold == IFACE_INV_INV || IfaceHold == IFACE_INV_SLOT1 || IfaceHold == IFACE_INV_SLOT2 || IfaceHold == IFACE_INV_ARMOR || IfaceHold == IFACE_INV_SLOTS_EXT) )
    {
        int   to_slot = -1;
        Item* to_weap = NULL;
        if( IsCurInRect( InvWInv, InvX, InvY ) )
            to_slot = SLOT_INV;
        else if( IsCurInRect( InvWSlot1, InvX, InvY ) )
        {
            to_slot = SLOT_HAND1;
            if( Chosen->ItemSlotMain->GetId() )
                to_weap = Chosen->ItemSlotMain;
        }
        else if( IsCurInRect( InvWSlot2, InvX, InvY ) )
        {
            to_slot = SLOT_HAND2;
            if( Chosen->ItemSlotExt->GetId() )
                to_weap = Chosen->ItemSlotExt;
        }
        else if( IsCurInRect( InvWArmor, InvX, InvY ) )
            to_slot = SLOT_ARMOR;
        else if( !IsCurInRect( InvWMain, InvX, InvY ) )
            to_slot = SLOT_GROUND;
        else
        {
            // Find extended slot
            for( auto it = SlotsExt.begin(), end = SlotsExt.end(); it != end; ++it )
            {
                SlotExt& se = *it;
                if( !se.Region.IsZero() && IsCurInRect( se.Region, InvX, InvY ) )
                {
                    to_slot = se.Index;
                    break;
                }
            }
        }

        if( to_slot == -1 )
        {
            IfaceHold = 0;
            InvHoldId = 0;
            return;
        }

        if( to_weap && !to_weap->IsWeapon() )
            to_weap = NULL;

        int from_slot = -1;
        switch( IfaceHold )
        {
            case IFACE_INV_INV:
                from_slot = SLOT_INV;
                break;
            case IFACE_INV_SLOT1:
                from_slot = SLOT_HAND1;
                break;
            case IFACE_INV_SLOT2:
                from_slot = SLOT_HAND2;
                break;
            case IFACE_INV_ARMOR:
                from_slot = SLOT_ARMOR;
                break;
            default:     // IFACE_INV_SLOTS_EXT:
            {
                Item* item = Chosen->GetItem( InvHoldId );
                if( item )
                    from_slot = item->AccCritter.Slot;
                break;
            }
        }
        IfaceHold = IFACE_NONE;

        if( from_slot == -1 || from_slot == to_slot )
            return;

        Item* item = Chosen->GetItem( InvHoldId );
        InvHoldId = 0;
        if( !item || item->AccCritter.Slot != from_slot )
            return;

        // Load weapon
        if( item->IsAmmo() && to_weap )
        {
            if( item->Proto->Ammo_Caliber == to_weap->Proto->Weapon_Caliber && (to_weap->Data.AmmoCount < to_weap->Proto->Weapon_MaxAmmoCount || to_weap->Data.AmmoPid != item->GetProtoId() ) )
            {
                AddActionBack( CHOSEN_USE_ITEM, to_weap->GetId(), 0, TARGET_SELF_ITEM, item->GetId(), USE_RELOAD );
            }
        }
        // Transit
        else
        {
            // Split
            if( to_slot == SLOT_GROUND && item->IsStackable() && item->GetCount() > 1 )
            {
                SplitStart( item, to_slot );
                return;
            }
            // Without split
            else
            {
                AddActionBack( CHOSEN_MOVE_ITEM, item->GetId(), item->GetCount(), to_slot );
            }
        }
    }
    else if( IfaceHold == IFACE_INV_SCRUP && IsCurInRect( InvBScrUp, InvX, InvY ) )
    {
        if( InvScroll > 0 )
            InvScroll--;
    }
    else if( IfaceHold == IFACE_INV_SCRDW && IsCurInRect( InvBScrDn, InvX, InvY ) )
    {
        if( InvScroll < (int)InvCont.size() - InvWInv.H() / InvHeightItem )
            InvScroll++;
    }
    else if( IfaceHold == IFACE_INV_OK && IsCurInRect( InvBOk, InvX, InvY ) )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
    }

    InvHoldId = 0;
    IfaceHold = IFACE_NONE;
}

void FOClient::InvRMouseDown()
{
    if( IfaceHold == IFACE_NONE )
    {
        SetCurCastling( CURSOR_DEFAULT, CURSOR_HAND );
        if( IsCurMode( CURSOR_HAND ) )
            InvItemInfo = "";
    }
}

void FOClient::invMouseMoveASCallback(Item* item, int left, int right, int top, int bottom, bool preferLeft) {
	if (Script::PrepareContext(ClientFunctions.IfaceShowItemDetail, _FUNC_, "Game"))
	{
		Script::SetArgObject(item);
		Script::SetArgUInt(left);
		Script::SetArgUInt(right);
		Script::SetArgUInt(top);
		Script::SetArgUInt(bottom);
		Script::SetArgBool(preferLeft);
		Script::RunPrepared();
	}
}

void FOClient::InvMouseMove()
{
	bool foundItem = false;
	//	inventory
	if (IsCurInRect(InvWInv, InvX, InvY)) {
		uint itemId = GetCurContainerItemId(Rect(InvWInv, InvX, InvY), InvHeightItem, InvScroll, InvCont);
		Item* item = Chosen->GetItem(itemId);
		invMouseMoveASCallback(item,
								InvWInv.L + InvX,
								InvWInv.R + InvX,
								InvWInv.T + InvY + ((GameOpt.MouseY - InvWInv.T - InvY) / InvHeightItem) * InvHeightItem,
								InvWInv.B + InvY + ((GameOpt.MouseY - InvWInv.B - InvY) / InvHeightItem) * InvHeightItem,
								true);
		foundItem = true;
	} else if (IsCurInRect(InvWSlot1, InvX, InvY)) {
		//	SLOT_HAND1;
		uint itemId = Chosen->ItemSlotMain->GetId();
		Item* item = Chosen->GetItem(itemId);
		invMouseMoveASCallback(item,
			InvWSlot1.L + InvX,
			InvWSlot1.R + InvX,
			InvWSlot1.T + InvY,
			InvWSlot1.B + InvY,
			true);
		foundItem = true;
	} else if (IsCurInRect(InvWSlot2, InvX, InvY)) {
		//	SLOT_HAND2;
		uint itemId = Chosen->ItemSlotExt->GetId();
		Item* item = Chosen->GetItem(itemId);
		invMouseMoveASCallback(item,
			InvWSlot2.L + InvX,
			InvWSlot2.R + InvX,
			InvWSlot2.T + InvY,
			InvWSlot2.B + InvY,
			false);
		foundItem = true;
	} else if (IsCurInRect(InvWArmor, InvX, InvY)) {
		//	SLOT_ARMOR;
		uint itemId = Chosen->ItemSlotArmor->GetId();
		Item* item = Chosen->GetItem(itemId);
		invMouseMoveASCallback(item,
			InvWArmor.L + InvX,
			InvWArmor.R + InvX,
			InvWArmor.T + InvY,
			InvWArmor.B + InvY,
			false);
		foundItem = true;
	} else {
		// Find extended slot
		for (auto it = SlotsExt.begin(), end = SlotsExt.end(); it != end; ++it) {
			SlotExt& se = *it;
			if (!se.Region.IsZero() && IsCurInRect(se.Region, InvX, InvY)) {
				Item* item = Chosen->GetItemSlot(se.Index);
				invMouseMoveASCallback(item,
					se.Region.L + InvX,
					se.Region.R + InvX,
					se.Region.T + InvY,
					se.Region.B + InvY,
					true);
				foundItem = true;
			}
		}
	}

	if (!foundItem) {
		invMouseMoveASCallback(NULL, 0, 0, 0, 0, true);
	}
	if (IfaceHold == IFACE_INV_MAIN)
	{
		InvX = GameOpt.MouseX - InvVectX;
		InvY = GameOpt.MouseY - InvVectY;

		if (InvX < 0)
			InvX = 0;
		if (InvX + InvWMain[2] > MODE_WIDTH)
			InvX = MODE_WIDTH - InvWMain[2];
		if (InvY < 0)
			InvY = 0;
		// if(InvY+InvMain[3]>IntY) InvY=IntY-InvMain[3];
		if (InvY + InvWMain[3] > MODE_HEIGHT)
			InvY = MODE_HEIGHT - InvWMain[3];
	}
}

// ==============================================================================================================================
// ******************************************************************************************************************************
// ==============================================================================================================================

void FOClient::UseDraw()
{
    // Check
    if( !Chosen )
        return;

    // Main
    SprMngr.DrawSprite( UseWMainPicNone, UseX, UseY );

    // Scroll up
    if( UseScroll <= 0 )
        SprMngr.DrawSprite( UseBScrUpPicOff, UseBScrUp[0] + UseX, UseBScrUp[1] + UseY );
    else
    {
        if( IfaceHold == IFACE_USE_SCRUP )
            SprMngr.DrawSprite( UseBScrUpPicDown, UseBScrUp[0] + UseX, UseBScrUp[1] + UseY );
        else
            SprMngr.DrawSprite( UseBScrUpPicUp, UseBScrUp[0] + UseX, UseBScrUp[1] + UseY );
    }

    // Scroll down
    if( UseScroll >= (int)UseCont.size() - UseWInv.H() / UseHeightItem )
        SprMngr.DrawSprite( UseBScrDownPicOff, UseBScrDown[0] + UseX, UseBScrDown[1] + UseY );
    else
    {
        if( IfaceHold == IFACE_USE_SCRDW )
            SprMngr.DrawSprite( UseBScrDownPicDown, UseBScrDown[0] + UseX, UseBScrDown[1] + UseY );
        else
            SprMngr.DrawSprite( UseBScrDownPicUp, UseBScrDown[0] + UseX, UseBScrDown[1] + UseY );
    }

    // Cancel button
    if( IfaceHold == IFACE_USE_CANCEL )
        SprMngr.DrawSprite( UseBCancelPicDown, UseBCancel[0] + UseX, UseBCancel[1] + UseY );

    // Chosen
    Chosen->DrawStay( Rect( UseWChosen, UseX, UseY ) );

    // Items
    ContainerDraw( Rect( UseWInv, UseX, UseY ), UseHeightItem, UseScroll, UseCont, 0 );
}

void FOClient::UseLMouseDown()
{
    IfaceHold = IFACE_NONE;

    if( !IsCurInRect( UseWMain, UseX, UseY ) )
        return;

    if( IsCurInRect( UseWInv, UseX, UseY ) )
    {
        UseHoldId = GetCurContainerItemId( Rect( UseWInv, UseX, UseY ), UseHeightItem, UseScroll, UseCont );
        if( UseHoldId && IsCurMode( CURSOR_HAND ) )
            IfaceHold = IFACE_USE_INV;
        if( UseHoldId && IsCurMode( CURSOR_DEFAULT ) )
            LMenuTryActivate();
    }
    else if( IsCurInRect( UseBScrUp, UseX, UseY ) )
    {
        Timer::StartAccelerator( ACCELERATE_USE_SCRUP );
        IfaceHold = IFACE_USE_SCRUP;
    }
    else if( IsCurInRect( UseBScrDown, UseX, UseY ) )
    {
        Timer::StartAccelerator( ACCELERATE_USE_SCRDOWN );
        IfaceHold = IFACE_USE_SCRDW;
    }
    else if( IsCurInRect( UseBCancel, UseX, UseY ) )
        IfaceHold = IFACE_USE_CANCEL;
    else
    {
        UseVectX = GameOpt.MouseX - UseX;
        UseVectY = GameOpt.MouseY - UseY;
        IfaceHold = IFACE_USE_MAIN;
    }
}

void FOClient::UseLMouseUp()
{
    switch( IfaceHold )
    {
        case IFACE_USE_INV:
            if( !IsCurInRect( UseWInv, UseX, UseY ) || !IsCurMode( CURSOR_HAND ) || !UseHoldId )
                break;

            if( ShowScreenType )
            {
                if( ShowScreenNeedAnswer )
                    Net_SendScreenAnswer( UseHoldId, "" );
            }
            else
            {
                if( UseSelect.IsCritter() )
                {
                    AddActionBack( CHOSEN_USE_ITEM, UseHoldId, 0, TARGET_CRITTER, UseSelect.GetId(), USE_USE );
                }
                else if( UseSelect.IsItem() )
                {
                    ItemHex* item = GetItem( UseSelect.GetId() );
                    if( item )
                        AddActionBack( CHOSEN_USE_ITEM, UseHoldId, 0, item->IsItem() ? TARGET_ITEM : TARGET_SCENERY, UseSelect.GetId(), USE_USE );
                }
            }

            ShowScreen( CLIENT_SCREEN_NONE );
            break;
        case IFACE_USE_SCRUP:
            if( !IsCurInRect( UseBScrUp, UseX, UseY ) || UseScroll <= 0 )
                break;
            UseScroll--;
            break;
        case IFACE_USE_SCRDW:
            if( !IsCurInRect( UseBScrDown, UseX, UseY ) || UseScroll >= (int)UseCont.size() - UseWInv.H() / UseHeightItem )
                break;
            UseScroll++;
            break;
        case IFACE_USE_CANCEL:
            if( !IsCurInRect( UseBCancel, UseX, UseY ) )
                break;
            ShowScreen( CLIENT_SCREEN_NONE );
            break;
        default:
            break;
    }

    UseHoldId = 0;
    IfaceHold = IFACE_NONE;
}

void FOClient::UseRMouseDown()
{
    if( IfaceHold == IFACE_NONE )
        SetCurCastling( CURSOR_DEFAULT, CURSOR_HAND );
}

void FOClient::UseMouseMove()
{
	bool foundItem = false;
	//	use
	if (IsCurInRect(UseWInv, UseX, UseY)) {
		uint itemId = GetCurContainerItemId(Rect(UseWInv, UseX, UseY), UseHeightItem, UseScroll, UseCont);
		Item* item = Chosen->GetItem(itemId);
		invMouseMoveASCallback(item,
			UseWInv.L + UseX,
			UseWInv.R + UseX,
			UseWInv.T + UseY + ((GameOpt.MouseY - UseWInv.T - UseY) / UseHeightItem) * UseHeightItem,
			UseWInv.B + UseY + ((GameOpt.MouseY - UseWInv.B - UseY) / UseHeightItem) * UseHeightItem,
			true);
		foundItem = true;
	}
	if (!foundItem) {
		invMouseMoveASCallback(NULL, 0, 0, 0, 0, true);
	}

    if( IfaceHold == IFACE_USE_MAIN )
    {
        UseX = GameOpt.MouseX - UseVectX;
        UseY = GameOpt.MouseY - UseVectY;
        if( UseX < 0 )
            UseX = 0;
        if( UseX + UseWMain[2] > MODE_WIDTH )
            UseX = MODE_WIDTH - UseWMain[2];
        if( UseY < 0 )
            UseY = 0;
        if( UseY + UseWMain[3] > MODE_HEIGHT )
            UseY = MODE_HEIGHT - UseWMain[3];
    }
}

void FOClient::SplitStart( Item* item, int to_cont )
{
    SplitItemId = item->GetId();
    SplitCont = to_cont;
    SplitValue = 1;
    SplitMinValue = 1;
    SplitMaxValue = item->GetCount();
    SplitValueKeyPressed = false;
    SplitItemPic = ResMngr.GetInvAnim( item->GetPicInv() );
    SplitItemColor = item->GetInvColor();
    SplitParentScreen = GetActiveScreen();

    ShowScreen( CLIENT_SCREEN_SPLIT );
}

void FOClient::SplitClose( bool change )
{
    if( change && (SplitValue < SplitMinValue || SplitValue > SplitMaxValue) )
        return;

    if( (SplitCont & 0xFFFF) == 0xFF )
        goto label_DropItems;
    switch( SplitParentScreen )
    {
        case CLIENT_SCREEN_INVENTORY:
            IfaceHold = IFACE_NONE;
            InvHoldId = 0;
label_DropItems:
            if( !change )
                break;
            AddActionBack( CHOSEN_MOVE_ITEM, SplitItemId, SplitValue, SplitCont & 0xFFFF, (SplitCont >> 16) & 1 );
            break;
        case CLIENT_SCREEN_BARTER:
            IfaceHold = IFACE_NONE;
            BarterHoldId = 0;
            if( !change )
                break;
            BarterTransfer( SplitItemId, SplitCont & 0xFFFF, SplitValue );
            break;
        case CLIENT_SCREEN_PICKUP:
            IfaceHold = IFACE_NONE;
            PupHoldId = 0;
            if( !change )
                break;
            SetAction( CHOSEN_MOVE_ITEM_CONTAINER, SplitItemId, SplitCont & 0xFFFF, SplitValue );
            break;
        default:
            break;
    }

    SplitParentScreen = CLIENT_SCREEN_NONE;
    ShowScreen( CLIENT_SCREEN_NONE, -2 );
}

void FOClient::SplitDraw()
{
    SprMngr.DrawSprite( SplitMainPic, SplitWMain[0] + SplitX, SplitWMain[1] + SplitY );

    switch( IfaceHold )
    {
        case IFACE_SPLIT_UP:
            SprMngr.DrawSprite( SplitPBUpDn, SplitBUp[0] + SplitX, SplitBUp[1] + SplitY );
            break;
        case IFACE_SPLIT_DOWN:
            SprMngr.DrawSprite( SplitPBDnDn, SplitBDown[0] + SplitX, SplitBDown[1] + SplitY );
            break;
        case IFACE_SPLIT_ALL:
            SprMngr.DrawSprite( SplitPBAllDn, SplitBAll[0] + SplitX, SplitBAll[1] + SplitY );
            break;
        case IFACE_SPLIT_DONE:
            SprMngr.DrawSprite( SplitPBDoneDn, SplitBDone[0] + SplitX, SplitBDone[1] + SplitY );
            break;
        case IFACE_SPLIT_CANCEL:
            SprMngr.DrawSprite( SplitPBCancelDn, SplitBCancel[0] + SplitX, SplitBCancel[1] + SplitY );
            break;
        default:
            break;
    }

    if( SplitItemPic )
        SprMngr.DrawSpriteSize( SplitItemPic, SplitWItem[0] + SplitX, SplitWItem[1] + SplitY, (float)SplitWItem.W(), (float)SplitWItem.H(), false, true, SplitItemColor );

    SprMngr.DrawStr( Rect( SplitWTitle, SplitX, SplitY ), MsgGame->GetStr( STR_SPLIT_TITLE ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( SplitBAll, SplitX, SplitY - (IfaceHold == IFACE_SPLIT_ALL ? 1 : 0) ), MsgGame->GetStr( STR_SPLIT_ALL ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( SplitWValue, SplitX, SplitY ), Str::FormatBuf( "%05d", SplitValue ), FONT_FLAG_NOBREAK, COLOR_IFACE, FONT_TYPE_BIG_NUM );
}

void FOClient::SplitKeyDown( uint8 dik, const char* dik_text [[maybe_unused]] )
{
    int add = 0;

    switch( dik )
    {
        case DIK_RETURN:
        case DIK_NUMPADENTER:
            SplitClose( true );
            return;
        case DIK_ESCAPE:
            SplitClose( false );
            return;
        case DIK_BACK:
            add = -1;
            break;
        case DIK_DELETE:
            add = -2;
            break;
        case DIK_0:
        case DIK_NUMPAD0:
            add = 0;
            break;
        case DIK_1:
        case DIK_NUMPAD1:
            add = 1;
            break;
        case DIK_2:
        case DIK_NUMPAD2:
            add = 2;
            break;
        case DIK_3:
        case DIK_NUMPAD3:
            add = 3;
            break;
        case DIK_4:
        case DIK_NUMPAD4:
            add = 4;
            break;
        case DIK_5:
        case DIK_NUMPAD5:
            add = 5;
            break;
        case DIK_6:
        case DIK_NUMPAD6:
            add = 6;
            break;
        case DIK_7:
        case DIK_NUMPAD7:
            add = 7;
            break;
        case DIK_8:
        case DIK_NUMPAD8:
            add = 8;
            break;
        case DIK_9:
        case DIK_NUMPAD9:
            add = 9;
            break;
        default:
            return;
    }

    if( add == -1 )
        SplitValue /= 10;
    else if( add == -2 )
        SplitValue = 0;
    else if( !SplitValueKeyPressed )
        SplitValue = add;
    else
        SplitValue = SplitValue * 10 + add;

    SplitValueKeyPressed = true;
    if( SplitValue >= MAX_SPLIT_VALUE )
        SplitValue = SplitValue % MAX_SPLIT_VALUE;
}

void FOClient::SplitLMouseDown()
{
    IfaceHold = IFACE_NONE;

    if( !IsCurInRect( SplitWMain, SplitX, SplitY ) )
        return;

    if( IsCurInRect( SplitBUp, SplitX, SplitY ) )
    {
        Timer::StartAccelerator( ACCELERATE_SPLIT_UP );
        IfaceHold = IFACE_SPLIT_UP;
    }
    else if( IsCurInRect( SplitBDown, SplitX, SplitY ) )
    {
        Timer::StartAccelerator( ACCELERATE_SPLIT_DOWN );
        IfaceHold = IFACE_SPLIT_DOWN;
    }
    else if( IsCurInRect( SplitBAll, SplitX, SplitY ) )
        IfaceHold = IFACE_SPLIT_ALL;
    else if( IsCurInRect( SplitBDone, SplitX, SplitY ) )
        IfaceHold = IFACE_SPLIT_DONE;
    else if( IsCurInRect( SplitBCancel, SplitX, SplitY ) )
        IfaceHold = IFACE_SPLIT_CANCEL;
    else
    {
        SplitVectX = GameOpt.MouseX - SplitX;
        SplitVectY = GameOpt.MouseY - SplitY;
        IfaceHold = IFACE_SPLIT_MAIN;
    }
}

void FOClient::SplitLMouseUp()
{
    switch( IfaceHold )
    {
        case IFACE_SPLIT_UP:
            if( !IsCurInRect( SplitBUp, SplitX, SplitY ) )
                break;
            if( SplitValue < SplitMaxValue )
                SplitValue++;
            break;
        case IFACE_SPLIT_DOWN:
            if( !IsCurInRect( SplitBDown, SplitX, SplitY ) )
                break;
            if( SplitValue > SplitMinValue )
                SplitValue--;
            break;
        case IFACE_SPLIT_ALL:
            if( !IsCurInRect( SplitBAll, SplitX, SplitY ) )
                break;
            SplitValue = SplitMaxValue;
            if( SplitValue >= MAX_SPLIT_VALUE )
                SplitValue = MAX_SPLIT_VALUE - 1;
            break;
        case IFACE_SPLIT_DONE:
            if( !IsCurInRect( SplitBDone, SplitX, SplitY ) )
                break;
            SplitClose( true );
            break;
        case IFACE_SPLIT_CANCEL:
            if( !IsCurInRect( SplitBCancel, SplitX, SplitY ) )
                break;
            SplitClose( false );
            break;
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::SplitMouseMove()
{
    if( IfaceHold == IFACE_SPLIT_MAIN )
    {
        SplitX = GameOpt.MouseX - SplitVectX;
        SplitY = GameOpt.MouseY - SplitVectY;

        if( SplitX < 0 )
            SplitX = 0;
        if( SplitX + SplitWMain[2] > MODE_WIDTH )
            SplitX = MODE_WIDTH - SplitWMain[2];
        if( SplitY < 0 )
            SplitY = 0;
        if( SplitY + SplitWMain[3] > MODE_HEIGHT )
            SplitY = MODE_HEIGHT - SplitWMain[3];
    }
}

// ==============================================================================================================================
// ******************************************************************************************************************************
// ==============================================================================================================================

void FOClient::TimerStart( uint item_id, AnyFrames* pic, uint pic_color )
{
    TimerItemId = item_id;
    TimerValue = TIMER_MIN_VALUE;
    TimerItemPic = pic;
    TimerItemColor = pic_color;

    ShowScreen( CLIENT_SCREEN_TIMER );
}

void FOClient::TimerClose( bool done )
{
    if( done )
    {
        if( ShowScreenType )
        {
            if( ShowScreenNeedAnswer )
                Net_SendScreenAnswer( TimerValue, "" );
        }
        else
            AddActionBack( CHOSEN_USE_ITEM, TimerItemId, 0, TARGET_SELF, 0, USE_USE, TimerValue );
    }
    ShowScreen( CLIENT_SCREEN_NONE, -2 );
}

void FOClient::TimerDraw()
{
    SprMngr.DrawSprite( TimerMainPic, TimerWMain[0] + TimerX, TimerWMain[1] + TimerY );

    switch( IfaceHold )
    {
        case IFACE_TIMER_UP:
            SprMngr.DrawSprite( TimerBUpPicDown, TimerBUp[0] + TimerX, TimerBUp[1] + TimerY );
            break;
        case IFACE_TIMER_DOWN:
            SprMngr.DrawSprite( TimerBDownPicDown, TimerBDown[0] + TimerX, TimerBDown[1] + TimerY );
            break;
        case IFACE_TIMER_DONE:
            SprMngr.DrawSprite( TimerBDonePicDown, TimerBDone[0] + TimerX, TimerBDone[1] + TimerY );
            break;
        case IFACE_TIMER_CANCEL:
            SprMngr.DrawSprite( TimerBCancelPicDown, TimerBCancel[0] + TimerX, TimerBCancel[1] + TimerY );
            break;
        default:
            break;
    }

    if( TimerItemPic )
        SprMngr.DrawSpriteSize( TimerItemPic, TimerWItem[0] + TimerX, TimerWItem[1] + TimerY, (float)TimerWItem.W(), (float)TimerWItem.H(), false, true, TimerItemColor );
    SprMngr.Flush();

    SprMngr.DrawStr( Rect( TimerWTitle, TimerX, TimerY ), MsgGame->GetStr( STR_TIMER_TITLE ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( TimerWValue, TimerX, TimerY ), Str::FormatBuf( "%d%c%02d", TimerValue / 60, '9' + 3, TimerValue % 60 ), FONT_FLAG_NOBREAK, COLOR_IFACE, FONT_TYPE_BIG_NUM );
}

void FOClient::TimerKeyDown( uint8 dik, const char* dik_text [[maybe_unused]] )
{
    switch( dik )
    {
        case DIK_RETURN:
        case DIK_NUMPADENTER:
            TimerClose( true );
            return;
        case DIK_ESCAPE:
            TimerClose( false );
            return;
        // Numetric +, -
        // Arrow Right, Left
        case DIK_EQUALS:
        case DIK_ADD:
        case DIK_RIGHT:
            TimerValue += 1;
            break;
        case DIK_MINUS:
        case DIK_SUBTRACT:
        case DIK_LEFT:
            TimerValue -= 1;
            break;
        // PageUp, PageDown
        case DIK_PRIOR:
            TimerValue += 60;
            break;
        case DIK_NEXT:
            TimerValue -= 60;
            break;
        // Arrow Up, Down
        case DIK_UP:
            TimerValue += 10;
            break;
        case DIK_DOWN:
            TimerValue -= 10;
            break;
        // End, Home
        case DIK_END:
            TimerValue = TIMER_MAX_VALUE;
            break;
        case DIK_HOME:
            TimerValue = TIMER_MIN_VALUE;
            break;
        default:
            return;
    }

    if( TimerValue < TIMER_MIN_VALUE )
        TimerValue = TIMER_MIN_VALUE;
    if( TimerValue > TIMER_MAX_VALUE )
        TimerValue = TIMER_MAX_VALUE;
}

void FOClient::TimerLMouseDown()
{
    IfaceHold = IFACE_NONE;

    if( !IsCurInRect( TimerWMain, TimerX, TimerY ) )
        return;

    if( IsCurInRect( TimerBUp, TimerX, TimerY ) )
    {
        Timer::StartAccelerator( ACCELERATE_TIMER_UP );
        IfaceHold = IFACE_TIMER_UP;
    }
    else if( IsCurInRect( TimerBDown, TimerX, TimerY ) )
    {
        Timer::StartAccelerator( ACCELERATE_TIMER_DOWN );
        IfaceHold = IFACE_TIMER_DOWN;
    }
    else if( IsCurInRect( TimerBDone, TimerX, TimerY ) )
        IfaceHold = IFACE_TIMER_DONE;
    else if( IsCurInRect( TimerBCancel, TimerX, TimerY ) )
        IfaceHold = IFACE_TIMER_CANCEL;
    else
    {
        TimerVectX = GameOpt.MouseX - TimerX;
        TimerVectY = GameOpt.MouseY - TimerY;
        IfaceHold = IFACE_TIMER_MAIN;
    }
}

void FOClient::TimerLMouseUp()
{
    switch( IfaceHold )
    {
        case IFACE_TIMER_UP:
            if( !IsCurInRect( TimerBUp, TimerX, TimerY ) )
                break;
            if( TimerValue < TIMER_MAX_VALUE )
                TimerValue++;
            break;
        case IFACE_TIMER_DOWN:
            if( !IsCurInRect( TimerBDown, TimerX, TimerY ) )
                break;
            if( TimerValue > TIMER_MIN_VALUE )
                TimerValue--;
            break;
        case IFACE_TIMER_DONE:
            if( !IsCurInRect( TimerBDone, TimerX, TimerY ) )
                break;
            TimerClose( true );
            break;
        case IFACE_TIMER_CANCEL:
            if( !IsCurInRect( TimerBCancel, TimerX, TimerY ) )
                break;
            TimerClose( false );
            break;
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::TimerMouseMove()
{
    if( IfaceHold == IFACE_TIMER_MAIN )
    {
        TimerX = GameOpt.MouseX - TimerVectX;
        TimerY = GameOpt.MouseY - TimerVectY;

        if( TimerX < 0 )
            TimerX = 0;
        if( TimerX + TimerWMain[2] > MODE_WIDTH )
            TimerX = MODE_WIDTH - TimerWMain[2];
        if( TimerY < 0 )
            TimerY = 0;
        if( TimerY + TimerWMain[3] > MODE_HEIGHT )
            TimerY = MODE_HEIGHT - TimerWMain[3];
    }
}
