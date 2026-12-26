#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "Log.h"
#include "ResourceManager.h"
#include "SoundManager.h"
#include "Timer.h"
#include "Utils.h"
#include "Window.h"

using namespace std;

bool FOClient::IsLMenu()
{
    return LMenuMode != LMENU_OFF && LMenuActive;
}

void FOClient::LMenuTryActivate()
{
    LMenuTryActivated = true;
    LMenuStartTime = Timer::FastTick();
}

void FOClient::LMenuStayOff()
{
    if( TargetSmth.IsItem() )
    {
        ItemHex* item = GetItem( TargetSmth.GetId() );
        if( item && item->IsDrawContour() && item->SprDrawValid )
            item->SprDraw->SetContour( 0 );
    }
    if( TargetSmth.IsCritter() )
    {
        CritterCl* cr = GetCritter( TargetSmth.GetId() );
        if( cr && cr->SprDrawValid && cr->SprDraw->ContourType == CONTOUR_YELLOW )
            cr->SprDraw->SetContour( 0 );
    }
    TargetSmth.Clear();
    LMenuCurNodes = NULL;
}

void FOClient::LMenuTryCreate()
{
    // Check valid current state
    if( GameOpt.DisableLMenu || !Chosen || IsScroll() || !IsCurInWindow() || !IsCurMode( CURSOR_DEFAULT ) || GameOpt.HideCursor )
    {
        /*if(IsLMenu()) */ LMenuSet( LMENU_OFF );
        return;
    }

    // Already created and showed
    if( IsLMenu() )
        return;

    // Add name of item
    if( !LMenuTryActivated && Timer::FastTick() - GameMouseStay >= LMENU_SHOW_TIME )
    {
        LMenuCollect();
        if( !LMenuCurNodes )
            return;

        static SmthSelected last_look;
        if( TargetSmth.IsItem() && TargetSmth != last_look )
        {
            ItemHex* item = GetItem( TargetSmth.GetId() );
            if( item )
                AddMess( MSGBOX_VIEW, FmtItemLook( item, ITEM_LOOK_ONLY_NAME ) );
            last_look = TargetSmth;
        }
        if( TargetSmth.IsCritter() && TargetSmth != last_look )
        {
            CritterCl* cr = GetCritter( TargetSmth.GetId() );
            if( cr )
                AddMess( MSGBOX_VIEW, FmtCritLook( cr, CRITTER_LOOK_SHORT ) );
            last_look = TargetSmth;
        }
        if( TargetSmth.IsContItem() && TargetSmth != last_look )
        {
            Item* cont_item = GetTargetContItem();
            if( cont_item )
            {
                if( GetActiveScreen() == CLIENT_SCREEN_BARTER )
                {
                    if( BarterIsPlayers )
                    {
                        const char* str = FmtItemLook( cont_item, ITEM_LOOK_DEFAULT );
                        if( str )
                        {
                            BarterText += str;
                            BarterText += "\n";
                            DlgMainTextLinesReal = SprMngr.GetLinesCount( DlgWText.W(), 0, BarterText.c_str(), dialogFont);
                        }
                    }
                    else
                    {
                        const char* str = FmtItemLook( cont_item, ITEM_LOOK_DEFAULT );
                        if( str )
                        {
                            BarterText = FmtItemLook( cont_item, ITEM_LOOK_BARTER );
                            DlgMainTextCur = 0;
                            DlgMainTextLinesReal = SprMngr.GetLinesCount( DlgWText.W(), 0, BarterText.c_str(), dialogFont);
                        }
                    }
                }
                else
                {
                    AddMess( MSGBOX_VIEW, FmtItemLook( cont_item, ITEM_LOOK_ONLY_NAME ) );
                }
            }
            last_look = TargetSmth;
        }

        if( TargetSmth.IsItem() )
        {
            ItemHex* item = GetItem( TargetSmth.GetId() );
            if( item && item->IsDrawContour() && item->SprDrawValid )
                item->SprDraw->SetContour( CONTOUR_YELLOW );
        }
        if( TargetSmth.IsCritter() )
        {
            CritterCl* cr = GetCritter( TargetSmth.GetId() );
            if( cr && cr->IsDead() && cr->SprDrawValid )
                cr->SprDraw->SetContour( CONTOUR_YELLOW );
        }
    }
    // Show LMenu
    else if( LMenuTryActivated && Timer::FastTick() - LMenuStartTime >= LMENU_SHOW_TIME )
    {
        LMenuCollect();
        if( !LMenuCurNodes )
            return;

        SndMngr.PlaySound( SOUND_LMENU );
        int height = (int)LMenuCurNodes->size() * LMenuNodeHeight;
        if( LMenuY + height > MODE_HEIGHT )
            LMenuY -= LMenuY + height - MODE_HEIGHT;
        if( LMenuX + LMenuNodeHeight > MODE_WIDTH )
            LMenuX -= LMenuX + LMenuNodeHeight - MODE_WIDTH;
        SetCurPos( LMenuX, LMenuY );
        LMenuCurNode = 0;
        LMenuTryActivated = false;
        LMenuActive = true;
    }
}

void FOClient::LMenuCollect()
{
    LMenuStayOff();
    GameMouseStay = Timer::FastTick();

    SpriteInfo* si_cur = SprMngr.GetSpriteInfo( CurPDef->GetCurSprId() );
    LMenuX = GameOpt.MouseX + (si_cur ? si_cur->Width : 0);
    LMenuY = GameOpt.MouseY;
    LMenuRestoreCurX = GameOpt.MouseX;
    LMenuRestoreCurY = GameOpt.MouseY;

    int screen = GetActiveScreen();
    if( screen )
    {
        switch( screen )
        {
            case CLIENT_SCREEN_USE:
            {
                uint item_id = GetCurContainerItemId( Rect( UseWInv, UseX, UseY ), UseHeightItem, UseScroll, UseCont );
                if( item_id )
                {
                    TargetSmth.SetContItem( item_id, 0 );
                    LMenuSet( LMENU_ITEM_INV );
                }
                break;
            }
            case CLIENT_SCREEN_INVENTORY:
            {
                if( !Chosen )
                    break;
                uint item_id = GetCurContainerItemId( Rect( InvWInv, InvX, InvY ), InvHeightItem, InvScroll, InvCont );
                if( !item_id && IsCurInRect( InvWSlot1, InvX, InvY ) )
                    item_id = Chosen->ItemSlotMain->GetId();
                if( !item_id && IsCurInRect( InvWSlot2, InvX, InvY ) )
                    item_id = Chosen->ItemSlotExt->GetId();
                if( !item_id && IsCurInRect( InvWArmor, InvX, InvY ) )
                    item_id = Chosen->ItemSlotArmor->GetId();
                if( !item_id )
                {
                    // Find in extended slots
                    for( auto it = SlotsExt.begin(), end = SlotsExt.end(); it != end; ++it )
                    {
                        SlotExt& se = *it;
                        if( !se.Region.IsZero() && IsCurInRect( se.Region, InvX, InvY ) )
                        {
                            Item* item = Chosen->GetItemSlot( se.Index );
                            if( item )
                            {
                                item_id = item->GetId();
                                break;
                            }
                        }
                    }
                }
                if( !item_id )
                    break;

                TargetSmth.SetContItem( item_id, 0 );
                LMenuSet( LMENU_ITEM_INV );
                break;
            }
            case CLIENT_SCREEN_BARTER:
            {
                int cont_type = 0;
                uint item_id = GetCurContainerItemId( Rect( BarterWCont1, DlgX, DlgY ), BarterCont1HeightItem, BarterScroll1, BarterCont1 );
                if( !item_id )
                    item_id = GetCurContainerItemId( Rect( BarterWCont2, DlgX, DlgY ), BarterCont2HeightItem, BarterScroll2, BarterCont2 );
                if( !item_id )
                {
                    cont_type = 1;
                    item_id = GetCurContainerItemId( Rect( BarterWCont1o, DlgX, DlgY ), BarterCont1oHeightItem, BarterScroll1o, BarterCont1o );
                    if( !item_id )
                        item_id = GetCurContainerItemId( Rect( BarterWCont2o, DlgX, DlgY ), BarterCont2oHeightItem, BarterScroll2o, BarterCont2o );
                }
                if( !item_id )
                    break;

                TargetSmth.SetContItem( item_id, cont_type );
                LMenuSet( LMENU_ITEM_INV );
                break;
            }
            case CLIENT_SCREEN_PICKUP:
            {
                uint item_id = GetCurContainerItemId( Rect( PupWCont1, PupX, PupY ), PupHeightItem1, PupScroll1, PupCont1 );
                if( !item_id )
                    item_id = GetCurContainerItemId( Rect( PupWCont2, PupX, PupY ), PupHeightItem2, PupScroll2, PupCont2 );
                if( !item_id )
                    break;

                TargetSmth.SetContItem( item_id, 0 );
                LMenuSet( LMENU_ITEM_INV );
                break;
            }
            default:
                break;
        }
    }
    else
    {
        switch( GetMainScreen() )
        {
            case CLIENT_MAIN_SCREEN_GAME:
            {
                if( IntVisible )
                {
                    if( IsCurInRectNoTransp( IntMainPic->GetCurSprId(), IntWMain, 0, 0 ) )
                        break;
                    if( IntAddMess && IsCurInRectNoTransp( IntPWAddMess->GetCurSprId(), IntWAddMess, 0, 0 ) )
                        break;
                }

                CritterCl* cr;
                ItemHex* item;
                HexMngr.GetSmthPixel( GameOpt.MouseX, GameOpt.MouseY, item, cr );

                if( cr )
                {
                    TargetSmth.SetCritter( cr->GetId() );
                    if( cr->IsPlayer() )
                        LMenuSet( LMENU_PLAYER );
                    else if( cr->IsNpc() )
                        LMenuSet( LMENU_NPC );
                }
                else if( item )
                {
                    TargetSmth.SetItem( item->GetId() );
                    LMenuSet( LMENU_ITEM );
                }
                break;
            }
            case CLIENT_MAIN_SCREEN_WORLDMAP:
            {
                int pos = 0;
                for( auto it = HexMngr.GetCritters().begin(); it != HexMngr.GetCritters().end(); it++, pos++ )
                {
                    CritterCl* cr = (*it).second;
                    if( !IsCurInRect( Rect( WorldmapWName, WorldmapWNameStepX * pos, WorldmapWNameStepY * pos ) ) )
                        continue;
                    TargetSmth.SetCritter( cr->GetId() );
                    LMenuSet( LMENU_GMAP_CRIT );
                    break;
                }
                break;
            }
        }
    }

    if( !LMenuCurNodes )
        LMenuSet( LMENU_OFF );
}

void FOClient::LMenuSet( uint8 set_lmenu )
{
    if( IsLMenu() )
        SetCurPos( LMenuRestoreCurX, LMenuRestoreCurY );
    LMenuMode = set_lmenu;

    switch( LMenuMode )
    {
        case LMENU_OFF:
        {
            LMenuActive = false;
            LMenuStayOff();
            LMenuTryActivated = false;
            GameMouseStay = Timer::FastTick();
            LMenuStartTime = Timer::FastTick();
            break;
        }
        case LMENU_PLAYER:
        case LMENU_NPC:
        {
            if( !TargetSmth.IsCritter() )
                break;
            CritterCl* cr = GetCritter( TargetSmth.GetId() );
            if( !cr || !Chosen )
                break;

            LMenuCritNodes.clear();

            if( Chosen->IsLife() )
            {
                if( LMenuMode == LMENU_NPC )
                {
                    // Npc
                    if( cr->IsCanTalk() )
                        LMenuCritNodes.push_back( LMENU_NODE_TALK );
                    if( cr->IsDead() && !cr->IsRawParam( MODE_NO_LOOT ) )
                        LMenuCritNodes.push_back( LMENU_NODE_USE );
                    LMenuCritNodes.push_back( LMENU_NODE_LOOK );
                    if( cr->IsLife() && !cr->IsRawParam( MODE_NO_PUSH ) )
                        LMenuCritNodes.push_back( LMENU_NODE_PUSH );
                    LMenuCritNodes.push_back( LMENU_NODE_BAG );
                    LMenuCritNodes.push_back( LMENU_NODE_SKILL );
                }
                else
                {
                    if( cr != Chosen )
                    {
                        // Player
                        if( cr->IsDead() && !cr->IsRawParam( MODE_NO_LOOT ) )
                            LMenuCritNodes.push_back( LMENU_NODE_USE );
                        LMenuCritNodes.push_back( LMENU_NODE_LOOK );
                        if( cr->IsLife() && !cr->IsRawParam( MODE_NO_PUSH ) )
                            LMenuCritNodes.push_back( LMENU_NODE_PUSH );
                        LMenuCritNodes.push_back( LMENU_NODE_BAG );
                        LMenuCritNodes.push_back( LMENU_NODE_SKILL );
                        LMenuCritNodes.push_back( LMENU_NODE_GMFOLLOW );
                        if( cr->IsLife() && cr->IsPlayer() && cr->IsOnline() && CheckDist( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY(), BARTER_DIST ) )
                        {
                            LMenuCritNodes.push_back( LMENU_NODE_BARTER_OPEN );
                            LMenuCritNodes.push_back( LMENU_NODE_BARTER_HIDE );
                        }
                        if( !Chosen->GetParam( TO_KARMA_VOTING ) )
                        {
                            LMenuCritNodes.push_back( LMENU_NODE_VOTE_UP );
                            LMenuCritNodes.push_back( LMENU_NODE_VOTE_DOWN );
                        }
                    }
                    else
                    {
                        // Self
                        LMenuCritNodes.push_back( LMENU_NODE_ROTATE );
                        LMenuCritNodes.push_back( LMENU_NODE_LOOK );
                        LMenuCritNodes.push_back( LMENU_NODE_BAG );
                        LMenuCritNodes.push_back( LMENU_NODE_SKILL );
                        LMenuCritNodes.push_back( LMENU_NODE_PICK_ITEM );
                    }
                }
            }
            else
            {
                LMenuCritNodes.push_back( LMENU_NODE_LOOK );
                if( LMenuMode != LMENU_NPC && cr != Chosen && !Chosen->GetParam( TO_KARMA_VOTING ) )
                {
                    LMenuCritNodes.push_back( LMENU_NODE_VOTE_UP );
                    LMenuCritNodes.push_back( LMENU_NODE_VOTE_DOWN );
                }
            }

            LMenuCritNodes.push_back( LMENU_NODE_BREAK );
            LMenuCurNodes = &LMenuCritNodes;
            break;
        }
        case LMENU_ITEM:
        {
            if( !TargetSmth.IsItem() )
                break;
            ItemHex* item = GetItem( TargetSmth.GetId() );
            if( !item )
                break;

            LMenuNodes.clear();

            if( item->IsUsable() )
                LMenuNodes.push_back( LMENU_NODE_PICK );
            LMenuNodes.push_back( LMENU_NODE_LOOK );
            if( item->IsCanUseSkill() )
                LMenuNodes.push_back( LMENU_NODE_BAG );
            if( item->IsCanUseSkill() )
                LMenuNodes.push_back( LMENU_NODE_SKILL );
            LMenuNodes.push_back( LMENU_NODE_BREAK );

            LMenuCurNodes = &LMenuNodes;
            break;
        }
        case LMENU_ITEM_INV:
        {
            Item* cont_item = GetTargetContItem();
            if( !cont_item || !Chosen )
                break;
            Item* inv_item = Chosen->GetItem( cont_item->GetId() );

            LMenuNodes.clear();
            LMenuNodes.push_back( LMENU_NODE_LOOK );

            if( inv_item )
            {
                if( inv_item->IsWeapon() && inv_item->WeapGetMaxAmmoCount() && !inv_item->WeapIsEmpty() && inv_item->WeapGetAmmoCaliber() )
                    LMenuNodes.push_back( LMENU_NODE_UNLOAD );
                if( inv_item->IsCanUse() || inv_item->IsCanUseOnSmth() )
                    LMenuNodes.push_back( LMENU_NODE_USE );
                LMenuNodes.push_back( LMENU_NODE_SKILL );
                if( inv_item->AccCritter.Slot == SLOT_INV && Chosen->IsCanSortItems() )
                {
                    LMenuNodes.push_back( LMENU_NODE_SORT_UP );
                    LMenuNodes.push_back( LMENU_NODE_SORT_DOWN );
                }
                LMenuNodes.push_back( LMENU_NODE_DROP );
            }
            else
            {
                // Items in another containers
            }

            LMenuNodes.push_back( LMENU_NODE_BREAK );
            LMenuCurNodes = &LMenuNodes;
            break;
        }
        case LMENU_GMAP_CRIT:
        {
            if( !TargetSmth.IsCritter() )
                break;
            CritterCl* cr = GetCritter( TargetSmth.GetId() );
            if( !cr || !Chosen )
                break;

            LMenuNodes.clear();
            LMenuNodes.push_back( LMENU_NODE_LOOK );
            LMenuNodes.push_back( LMENU_NODE_SKILL );
            LMenuNodes.push_back( LMENU_NODE_BAG );

            if( cr->GetId() != Chosen->GetId() )         // Another critters
            {
                if( cr->IsPlayer() && cr->IsLife() )
                {
                    // Kick and give rule
                    if( Chosen->IsGmapRule() )
                    {
                        LMenuNodes.push_back( LMENU_NODE_GMAP_KICK );
                        if( !cr->IsOffline() )
                            LMenuNodes.push_back( LMENU_NODE_GMAP_RULE );
                    }

                    // Barter
                    if( !cr->IsOffline() )
                    {
                        LMenuNodes.push_back( LMENU_NODE_BARTER_OPEN );
                        LMenuNodes.push_back( LMENU_NODE_BARTER_HIDE );
                    }
                }
            }
            else             // Self
            {
                // Kick self
                if( !Chosen->IsGmapRule() && HexMngr.GetCritters().size() > 1 )
                    LMenuNodes.push_back( LMENU_NODE_GMAP_KICK );
            }

            if( cr->IsPlayer() && cr->GetId() != Chosen->GetId() && !Chosen->GetParam( TO_KARMA_VOTING ) )
            {
                LMenuNodes.push_back( LMENU_NODE_VOTE_UP );
                LMenuNodes.push_back( LMENU_NODE_VOTE_DOWN );
            }

            LMenuNodes.push_back( LMENU_NODE_BREAK );
            LMenuCurNodes = &LMenuNodes;
            break;
        }
        default:
            break;
    }
}

void FOClient::LMenuDraw()
{
    if( !LMenuCurNodes )
        return;

    for( uint i = 0, j = (uint)LMenuCurNodes->size(); i < j; i++ )
    {
        int num_node = (*LMenuCurNodes)[i];

// ==================================================================================
        #define LMENU_DRAW_CASE( node, pic_up, pic_down )                                  \
            case node:                                                                     \
                if( i == (uint)LMenuCurNode && IsLMenu() )                                 \
                    SprMngr.DrawSprite( pic_down, LMenuX, LMenuY + LMenuNodeHeight * i );  \
                else                                                                       \
                    SprMngr.DrawSprite( pic_up, LMenuX, LMenuY + LMenuNodeHeight * i );    \
                break
// ==================================================================================

        switch( num_node )
        {
            LMENU_DRAW_CASE( LMENU_NODE_LOOK, LmenuPLookOff, LmenuPLookOn );
            LMENU_DRAW_CASE( LMENU_NODE_TALK, LmenuPTalkOff, LmenuPTalkOn );
            LMENU_DRAW_CASE( LMENU_NODE_BREAK, LmenuPBreakOff, LmenuPBreakOn );
            LMENU_DRAW_CASE( LMENU_NODE_PICK, LmenuPUseOff, LmenuPUseOn );
            LMENU_DRAW_CASE( LMENU_NODE_GMFOLLOW, LmenuPGMFollowOff, LmenuPGMFollowOn );
            LMENU_DRAW_CASE( LMENU_NODE_ROTATE, LmenuPRotateOff, LmenuPRotateOn );
            LMENU_DRAW_CASE( LMENU_NODE_DROP, LmenuPDropOff, LmenuPDropOn );
            LMENU_DRAW_CASE( LMENU_NODE_UNLOAD, LmenuPUnloadOff, LmenuPUnloadOn );
            LMENU_DRAW_CASE( LMENU_NODE_USE, LmenuPUseOff, LmenuPUseOn );
            LMENU_DRAW_CASE( LMENU_NODE_SORT_UP, LmenuPSortUpOff, LmenuPSortUpOn );
            LMENU_DRAW_CASE( LMENU_NODE_SORT_DOWN, LmenuPSortDownOff, LmenuPSortDownOn );
            LMENU_DRAW_CASE( LMENU_NODE_PICK_ITEM, LmenuPPickItemOff, LmenuPPickItemOn );
            LMENU_DRAW_CASE( LMENU_NODE_PUSH, LmenuPPushOff, LmenuPPushOn );
            LMENU_DRAW_CASE( LMENU_NODE_BAG, LmenuPBagOff, LmenuPBagOn );
            LMENU_DRAW_CASE( LMENU_NODE_SKILL, LmenuPSkillOff, LmenuPSkillOn );
            LMENU_DRAW_CASE( LMENU_NODE_BARTER_OPEN, LmenuPBarterOpenOff, LmenuPBarterOpenOn );
            LMENU_DRAW_CASE( LMENU_NODE_BARTER_HIDE, LmenuPBarterHideOff, LmenuPBarterHideOn );
            LMENU_DRAW_CASE( LMENU_NODE_GMAP_KICK, LmenuPWorldmapKickOff, LmenuPWorldmapKickOn );
            LMENU_DRAW_CASE( LMENU_NODE_GMAP_RULE, LmenuPWorldmapRuleOff, LmenuPWorldmapRuleOn );
            LMENU_DRAW_CASE( LMENU_NODE_VOTE_UP, LmenuPVoteUpOff, LmenuPVoteUpOn );
            LMENU_DRAW_CASE( LMENU_NODE_VOTE_DOWN, LmenuPVoteDownOff, LmenuPVoteDownOn );
            default:
                WriteLogF( _FUNC_, " - Unknown node<%d>.\n", num_node );
                break;
        }
        if( !IsLMenu() )
            break;
    }
}

void FOClient::LMenuMouseMove()
{
    if( IsLMenu() )
    {
        LMenuCurNode = (GameOpt.MouseY - LMenuY) / LMenuNodeHeight;
        if( LMenuCurNode < 0 )
            LMenuCurNode = 0;
        if( LMenuCurNode > (int)LMenuCurNodes->size() - 1 )
            LMenuCurNode = (int)LMenuCurNodes->size() - 1;
    }
    else
    {
        GameMouseStay = Timer::FastTick();
        LMenuStartTime = Timer::FastTick();
        LMenuStayOff();
    }
}

void FOClient::LMenuMouseUp()
{
    if( !IsLMenu() && !LMenuTryActivated )
        return;
    LMenuTryActivated = false;
    if( !LMenuCurNodes )
        LMenuCollect();
    if( !Chosen || !LMenuCurNodes )
        return;
    if( !IsLMenu() )
        LMenuCurNode = 0;

    auto it_l = LMenuCurNodes->begin();
    it_l += LMenuCurNode;

    switch( LMenuMode )
    {
        case LMENU_PLAYER:
        {
            if( !TargetSmth.IsCritter() )
                break;
            CritterCl* cr = GetCritter( TargetSmth.GetId() );
            if( !cr )
                break;

            switch( *it_l )
            {
                case LMENU_NODE_LOOK:
                    AddMess( MSGBOX_VIEW, FmtCritLook( cr, CRITTER_LOOK_FULL ) );
                    break;
                case LMENU_NODE_GMFOLLOW:
                    Net_SendRuleGlobal( GM_CMD_FOLLOW_CRIT, cr->GetId() );
                    break;
                case LMENU_NODE_USE:
                    SetAction( CHOSEN_PICK_CRITTER, cr->GetId(), 0 );
					if (!LegacyMouseCursor)
						HideSmartCursorLastPosition();
                    break;
                case LMENU_NODE_ROTATE:
                    SetAction( CHOSEN_DIR, 0 );
                    break;
                case LMENU_NODE_PICK_ITEM:
                    TryPickItemOnGround();
					if (!LegacyMouseCursor)
						HideSmartCursorLastPosition();
					break;
                case LMENU_NODE_PUSH:
                    SetAction( CHOSEN_PICK_CRITTER, cr->GetId(), 1 );
					if (!LegacyMouseCursor)
						HideSmartCursorLastPosition();
                    break;
                case LMENU_NODE_BAG:
                    UseSelect = TargetSmth;
                    ShowScreen( CLIENT_SCREEN_USE );
                    break;
                case LMENU_NODE_SKILL:
                    SboxUseOn = TargetSmth;
                    ShowScreen( CLIENT_SCREEN_SKILLBOX );
                    break;
                case LMENU_NODE_BARTER_OPEN:
                    Net_SendPlayersBarter( BARTER_TRY, cr->GetId(), false );
                    break;
                case LMENU_NODE_BARTER_HIDE:
                    Net_SendPlayersBarter( BARTER_TRY, cr->GetId(), true );
                    break;
                case LMENU_NODE_VOTE_UP:
                    Net_SendKarmaVoting( cr->GetId(), true );
                    break;
                case LMENU_NODE_VOTE_DOWN:
                    Net_SendKarmaVoting( cr->GetId(), false );
                    break;
                case LMENU_NODE_BREAK:
                    break;
                default:
                    break;
            }
            break;
        }
        case LMENU_NPC:
        {
            if( !TargetSmth.IsCritter() )
                break;
            CritterCl* cr = GetCritter( TargetSmth.GetId() );
            if( !cr )
                break;

            switch( *it_l )
            {
                case LMENU_NODE_LOOK:
                    AddMess( MSGBOX_VIEW, FmtCritLook( cr, CRITTER_LOOK_FULL ) );
                    break;
                case LMENU_NODE_TALK:
                    SetAction( CHOSEN_TALK_NPC, cr->GetId() );
					if (!LegacyMouseCursor)
						HideSmartCursorLastPosition();
                    break;
                case LMENU_NODE_GMFOLLOW:
                    Net_SendRuleGlobal( GM_CMD_FOLLOW_CRIT, cr->GetId() );
					if (!LegacyMouseCursor)
						HideSmartCursorLastPosition();
					break;
                case LMENU_NODE_USE:
                    SetAction( CHOSEN_PICK_CRITTER, cr->GetId(), 0 );
					if (!LegacyMouseCursor)
						HideSmartCursorLastPosition();
					break;
                case LMENU_NODE_PUSH:
                    SetAction( CHOSEN_PICK_CRITTER, cr->GetId(), 1 );
					if (!LegacyMouseCursor)
						HideSmartCursorLastPosition();
                    break;
                case LMENU_NODE_BAG:
                    UseSelect = TargetSmth;
                    ShowScreen( CLIENT_SCREEN_USE );
                    break;
                case LMENU_NODE_SKILL:
                    SboxUseOn = TargetSmth;
                    ShowScreen( CLIENT_SCREEN_SKILLBOX );
                    break;
                case LMENU_NODE_BREAK:
                    break;
                default:
                    break;
            }
            break;
        }
        case LMENU_ITEM:
        {
            if( !TargetSmth.IsItem() )
                break;
            ItemHex* item = GetItem( TargetSmth.GetId() );
            if( !item )
                break;

            switch( *it_l )
            {
                case LMENU_NODE_LOOK:
                    AddMess( MSGBOX_VIEW, FmtItemLook( item, ITEM_LOOK_MAP ) );
                    break;
                case LMENU_NODE_PICK:
                    SetAction( CHOSEN_PICK_ITEM, item->GetProtoId(), item->HexX, item->HexY );
					if (!LegacyMouseCursor)
						HideSmartCursorLastPosition();
                    break;
                case LMENU_NODE_BAG:
                    UseSelect = TargetSmth;
                    ShowScreen( CLIENT_SCREEN_USE );
                    break;
                case LMENU_NODE_SKILL:
                    SboxUseOn = TargetSmth;
                    ShowScreen( CLIENT_SCREEN_SKILLBOX );
                    break;
                case LMENU_NODE_BREAK:
                    break;
                default:
                    break;
            }
            break;
        }
        case LMENU_ITEM_INV:
        {
            Item* cont_item = GetTargetContItem();
            if( !cont_item )
                break;
            Item* inv_item = Chosen->GetItem( cont_item->GetId() );

            switch( *it_l )
            {
                case LMENU_NODE_LOOK:
                    if( GetActiveScreen() == CLIENT_SCREEN_INVENTORY )
                    {
                        if( !inv_item )
                            break;
                        const char* str = FmtItemLook( inv_item, ITEM_LOOK_INVENTORY );
                        if( str )
                        {
                            InvItemInfo = str;
                            InvItemInfoScroll = 0;
                            InvItemInfoMaxScroll = SprMngr.GetLinesCount( InvWText.W(), 0, str, inventoryFont ) - SprMngr.GetLinesCount( 0, InvWText.H(), NULL );
                        }
                    }
                    else if( GetActiveScreen() == CLIENT_SCREEN_BARTER )
                    {
                        if( BarterIsPlayers )
                        {
                            const char* str = FmtItemLook( cont_item, ITEM_LOOK_DEFAULT );
                            if( str )
                            {
                                BarterText += str;
                                BarterText += "\n";
                                DlgMainTextLinesReal = SprMngr.GetLinesCount( DlgWText.W(), 0, BarterText.c_str(), dialogFont);
                            }
                        }
                        else
                        {
                            const char* str = FmtItemLook( cont_item, ITEM_LOOK_BARTER );
                            if( str )
                            {
                                BarterText = str;
                                DlgMainTextCur = 0;
                                DlgMainTextLinesReal = SprMngr.GetLinesCount( DlgWText.W(), 0, BarterText.c_str(), dialogFont);
                            }
                        }
                    }
                    else if( GetActiveScreen() == CLIENT_SCREEN_PICKUP )
                        AddMess( MSGBOX_VIEW, FmtItemLook( cont_item, ITEM_LOOK_DEFAULT ) );
                    break;
                case LMENU_NODE_DROP:
                    if( !cont_item )
                        break;
                    if( !Chosen->IsLife() || !Chosen->IsFree() )
                        break;
                    if( cont_item->IsStackable() && cont_item->GetCount() > 1 )
                        SplitStart( cont_item, SLOT_GROUND | ( (TargetSmth.GetParam() ? 1 : 0) << 16 ) );
                    else
                        AddActionBack( CHOSEN_MOVE_ITEM, cont_item->GetId(), cont_item->GetCount(), SLOT_GROUND, TargetSmth.GetParam() ? 1 : 0 );
                    break;
                case LMENU_NODE_UNLOAD:
                    if( !inv_item )
                        break;
                    SetAction( CHOSEN_USE_ITEM, cont_item->GetId(), 0, TARGET_SELF_ITEM, UINT_MAX, USE_RELOAD );
                    break;
                case LMENU_NODE_USE:
                    if( !inv_item )
                        break;
                    if( inv_item->IsHasTimer() )
                        TimerStart( inv_item->GetId(), ResMngr.GetInvAnim( inv_item->GetPicInv() ), inv_item->GetInvColor() );
                    else
                        SetAction( CHOSEN_USE_ITEM, inv_item->GetId(), 0, TARGET_SELF, 0, USE_USE );
                    break;
                case LMENU_NODE_SKILL:
                    if( !inv_item )
                        break;
                    SboxUseOn.SetContItem( inv_item->GetId(), 0 );
                    ShowScreen( CLIENT_SCREEN_SKILLBOX );
                    break;
                case LMENU_NODE_SORT_UP:
                {
                    if( !inv_item )
                        break;
                    Item* item = Chosen->GetItemLowSortValue();
                    if( !item || inv_item == item )
                        break;
                    if( inv_item->GetSortValue() < item->GetSortValue() )
                        break;
                    inv_item->Data.SortValue = item->GetSortValue() - 1;
                    Net_SendSortValueItem( inv_item );
                    break;
                }
                case LMENU_NODE_SORT_DOWN:
                {
                    if( !inv_item )
                        break;
                    Item* item = Chosen->GetItemHighSortValue();
                    if( !item || inv_item == item )
                        break;
                    if( inv_item->GetSortValue() > item->GetSortValue() )
                        break;
                    inv_item->Data.SortValue = item->GetSortValue() + 1;
                    Net_SendSortValueItem( inv_item );
                    break;
                }
                case LMENU_NODE_BREAK:
                    break;
                default:
                    break;
            }
            break;
        }
        case LMENU_GMAP_CRIT:
        {
            if( !TargetSmth.IsCritter() )
                break;
            CritterCl* cr = GetCritter( TargetSmth.GetId() );
            if( !cr )
                break;

            switch( *it_l )
            {
                case LMENU_NODE_LOOK:
                    AddMess( MSGBOX_VIEW, FmtCritLook( cr, CRITTER_LOOK_FULL ) );
                    break;
                case LMENU_NODE_SKILL:
                    SboxUseOn = TargetSmth;
                    ShowScreen( CLIENT_SCREEN_SKILLBOX );
                    break;
                case LMENU_NODE_BAG:
                    UseSelect = TargetSmth;
                    ShowScreen( CLIENT_SCREEN_USE );
                    break;
                case LMENU_NODE_GMAP_KICK:
                    Net_SendRuleGlobal( GM_CMD_KICKCRIT, cr->GetId() );
                    break;
                case LMENU_NODE_GMAP_RULE:
                    Net_SendRuleGlobal( GM_CMD_GIVE_RULE, cr->GetId() );
                    break;
                case LMENU_NODE_BARTER_OPEN:
                    Net_SendPlayersBarter( BARTER_TRY, cr->GetId(), false );
                    break;
                case LMENU_NODE_BARTER_HIDE:
                    Net_SendPlayersBarter( BARTER_TRY, cr->GetId(), true );
                    break;
                case LMENU_NODE_VOTE_UP:
                    Net_SendKarmaVoting( cr->GetId(), true );
                    break;
                case LMENU_NODE_VOTE_DOWN:
                    Net_SendKarmaVoting( cr->GetId(), false );
                    break;
                case LMENU_NODE_BREAK:
                    break;
                default:
                    break;
            }
            break;
        }
        default:
            break;
    }

    LMenuSet( LMENU_OFF );
}
