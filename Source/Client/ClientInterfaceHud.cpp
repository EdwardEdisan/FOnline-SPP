#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

#define INDICATOR_CHANGE_TICK    (35)
void FOClient::DrawIndicator( Rect& rect, PointVec& points, uint color, int procent, uint& tick, bool is_vertical, bool from_top_or_left )
{
    if( Timer::GameTick() >= tick )
    {
        uint points_count = (is_vertical ? rect.H() : rect.W() ) / 2 * procent / 100;
        if( !points_count && procent )
            points_count = 1;
        if( points.size() != points_count )
        {
            if( points_count > (uint)points.size() )
                points_count = (uint)points.size() + 1;
            else
                points_count = (uint)points.size() - 1;
            points.resize( points_count );
            for( uint i = 0; i < points_count; i++ )
            {
                if( is_vertical )
                {
                    if( from_top_or_left )
                        points[i] = PrepPoint( rect[0], rect[1] + i * 2, color, NULL, NULL );
                    else
                        points[i] = PrepPoint( rect[0], rect[3] - i * 2, color, NULL, NULL );
                }
                else
                {
                    if( from_top_or_left )
                        points[i] = PrepPoint( rect[0] + i * 2, rect[1], color, NULL, NULL );
                    else
                        points[i] = PrepPoint( rect[2] - i * 2, rect[1], color, NULL, NULL );
                }
            }
        }
        tick = Timer::GameTick() + INDICATOR_CHANGE_TICK;
    }
    if( points.size() > 0 )
        SprMngr.DrawPoints( points, DRAW_PRIMITIVE_POINTLIST );
}

void FOClient::IntDraw()
{
    if( !ConsoleActive && GameOpt.MapZooming && GameOpt.SpritesZoomMin != GameOpt.SpritesZoomMax )
    {
        int screen = GetActiveScreen();
        if( screen == CLIENT_SCREEN_NONE || screen == CLIENT_SCREEN_WM_TOWNVIEW )
        {
            SprMngr.DrawStr( Rect( 0, 0, MODE_WIDTH, MODE_HEIGHT ),
                             FmtGameText( STR_ZOOM, (int)(1.0f / GameOpt.SpritesZoom * 100.0f) ), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_BIG );
        }
    }

    if( !Chosen || !IntVisible )
        return;

    SprMngr.DrawSprite( IntMainPic, IntX, IntY );
    SprMngr.DrawSprite( AnimGetCurSpr( IntWCombatAnim ), IntWCombat[0], IntWCombat[1] );

    if( IntAddMess )
    {
        SprMngr.DrawSprite( IntPWAddMess, IntWAddMess[0], IntWAddMess[1] );
        SprMngr.DrawSprite( IntPBAddMessDn, IntBAddMess[0], IntBAddMess[1] );
    }

    if( std::find( MessBoxFilters.begin(), MessBoxFilters.end(), MSGBOX_COMBAT_RESULT ) != MessBoxFilters.end() )
        SprMngr.DrawSprite( IntPBMessFilter1Dn, IntBMessFilter1[0], IntBMessFilter1[1] );
    if( std::find( MessBoxFilters.begin(), MessBoxFilters.end(), MSGBOX_TALK ) != MessBoxFilters.end() )
        SprMngr.DrawSprite( IntPBMessFilter2Dn, IntBMessFilter2[0], IntBMessFilter2[1] );
    if( std::find( MessBoxFilters.begin(), MessBoxFilters.end(), MSGBOX_VIEW ) != MessBoxFilters.end() )
        SprMngr.DrawSprite( IntPBMessFilter3Dn, IntBMessFilter3[0], IntBMessFilter3[1] );

    switch( IfaceHold )
    {
        case IFACE_INT_CHSLOT:
            SprMngr.DrawSprite( IntPBSlotsDn, IntBChangeSlot[0], IntBChangeSlot[1] );
            break;
        case IFACE_INT_INV:
            SprMngr.DrawSprite( IntPBInvDn, IntBInv[0], IntBInv[1] );
            break;
        case IFACE_INT_MENU:
            SprMngr.DrawSprite( IntPBMenuDn, IntBMenu[0], IntBMenu[1] );
            break;
        case IFACE_INT_SKILL:
            SprMngr.DrawSprite( IntPBSkillDn, IntBSkill[0], IntBSkill[1] );
            break;
        case IFACE_INT_MAP:
            SprMngr.DrawSprite( IntPBMapDn, IntBMap[0], IntBMap[1] );
            break;
        case IFACE_INT_CHAR:
            SprMngr.DrawSprite( IntPBChaDn, IntBChar[0], IntBChar[1] );
            break;
        case IFACE_INT_PIP:
            SprMngr.DrawSprite( IntPBPipDn, IntBPip[0], IntBPip[1] );
            break;
        case IFACE_INT_FIX:
            SprMngr.DrawSprite( IntPBFixDn, IntBFix[0], IntBFix[1] );
            break;
        case IFACE_INT_ITEM:
            SprMngr.DrawSprite( IntBItemPicDn, IntBItem[0], IntBItem[1] );
            break;
        case IFACE_INT_ADDMESS:
            SprMngr.DrawSprite( IntPBAddMessDn, IntBAddMess[0], IntBAddMess[1] );
            break;
        case IFACE_INT_FILTER1:
            SprMngr.DrawSprite( IntPBMessFilter1Dn, IntBMessFilter1[0], IntBMessFilter1[1] );
            break;
        case IFACE_INT_FILTER2:
            SprMngr.DrawSprite( IntPBMessFilter2Dn, IntBMessFilter2[0], IntBMessFilter2[1] );
            break;
        case IFACE_INT_FILTER3:
            SprMngr.DrawSprite( IntPBMessFilter3Dn, IntBMessFilter3[0], IntBMessFilter3[1] );
            break;
        case IFACE_INT_COMBAT_TURN:
            SprMngr.DrawSprite( IntBCombatTurnPicDown, IntBCombatTurn[0], IntBCombatTurn[1] );
            break;
        case IFACE_INT_COMBAT_END:
            SprMngr.DrawSprite( IntBCombatEndPicDown, IntBCombatEnd[0], IntBCombatEnd[1] );
            break;
        default:
            break;
    }

    if( IsTurnBased && Chosen->IsRawParam( MODE_END_COMBAT ) )
        SprMngr.DrawSprite( IntBCombatEndPicDown, IntBCombatEnd[0], IntBCombatEnd[1] );

    // Item offsets
    int item_offsx, item_offsy;
    item_offsx = (IfaceHold == IFACE_INT_ITEM ? IntBItemOffsX : 0);
    item_offsy = (IfaceHold == IFACE_INT_ITEM ? IntBItemOffsY : 0);

    // Item
    if( Chosen->ItemSlotMain->GetId() )
    {
        SprMngr.DrawSpriteSize(
            ResMngr.GetInvAnim( Chosen->ItemSlotMain->GetPicInv() ),
            IntBItem.L + item_offsx, IntBItem.T + item_offsy,
            (float)IntBItem.W(), (float)IntBItem.H(),
            false, true, Chosen->ItemSlotMain->GetInvColor() );
    }

    // Use
    AnyFrames* use_anim = ResMngr.GetIfaceAnim( Chosen->GetUsePicName( SLOT_HAND1 ) );
    if( use_anim )
    {
        SpriteInfo* si = SprMngr.GetSpriteInfo( use_anim->GetCurSprId() );
        if( si )
            SprMngr.DrawSprite( use_anim, IntUseX + item_offsx - si->Width, IntUseY + item_offsy );
    }

    // Aim
    if( Chosen->IsAim() )
        SprMngr.DrawSprite( IntAimPic, IntAimX + item_offsx, IntAimY + item_offsy );

    // Ap cost
    uint ap_cost = Chosen->GetUseApCost( Chosen->ItemSlotMain, Chosen->GetFullRate() );
    if( ap_cost )
    {
        SprMngr.DrawSprite( IntWApCostPicNone, IntWApCost[0] + item_offsx, IntWApCost[1] + item_offsy );
        SprMngr.DrawStr( Rect( IntWApCost, item_offsx + 20, item_offsy ), Str::FormatBuf( "%u", ap_cost ), 0, COLOR_IFACE_FIX, FONT_TYPE_SAND_NUM );
    }

    // Ap
    if( Chosen->GetParam( ST_CURRENT_AP ) >= 0 )
    {
        for( int i = 0, j = Chosen->GetParam( ST_CURRENT_AP ); i < j && i < IntAPMax; i++ )
            SprMngr.DrawSprite( IntDiodeG, IntAP[0] + i * IntAPstepX, IntAP[1] + i * IntAPstepY );
    }
    else
    {
        for( int i = 0, j = abs( Chosen->GetParam( ST_CURRENT_AP ) ); i < j && i < IntAPMax; i++ )
            SprMngr.DrawSprite( IntDiodeR, IntAP[0] + i * IntAPstepX, IntAP[1] + i * IntAPstepY );
    }

    // Move Ap
    if( IsTurnBased )
    {
        for( int i = Chosen->GetParam( ST_CURRENT_AP ), j = Chosen->GetParam( ST_CURRENT_AP ) + Chosen->GetParam( ST_MOVE_AP ); i < j && i < IntAPMax; i++ )
            SprMngr.DrawSprite( IntDiodeY, IntAP[0] + i * IntAPstepX, IntAP[1] + i * IntAPstepY );
    }

    // Break time
    if( !Chosen->IsFree() )
        SprMngr.DrawSprite( IntBreakTimePic, IntBreakTime[0], IntBreakTime[1] );

    // Hp
    char bin_str[32];
    Str::Format( bin_str, "%c%03d", bin_str[0] = '9' + 4, abs( Chosen->GetParam( ST_CURRENT_HP ) ) );
    if( Chosen->GetParam( ST_CURRENT_HP ) < 0 )
        bin_str[0] = '9' + 3;

    if( !Chosen->GetParam( ST_MAX_LIFE ) )
        Str::ChangeValue( bin_str, 0x20 );
    else if( (Chosen->GetParam( ST_CURRENT_HP ) * 100) / Chosen->GetParam( ST_MAX_LIFE ) <= 20 )
        Str::ChangeValue( bin_str, 0x20 );                                                         // Red
    else if( (Chosen->GetParam( ST_CURRENT_HP ) * 100) / Chosen->GetParam( ST_MAX_LIFE ) <= 40 )   // TODO:
        Str::ChangeValue( bin_str, 0x10 );                                                         // Yellow

    SprMngr.DrawStr( IntHP, bin_str, 0, COLOR_IFACE, FONT_TYPE_NUM );

    // Ac
    SprMngr.DrawStr( IntAC, Str::FormatBuf( "%c%03d", '9' + 4, Chosen->GetParam( ST_ARMOR_CLASS ) ), 0, COLOR_IFACE, FONT_TYPE_NUM );

    // Indicator
    Item* item = Chosen->ItemSlotMain;
    int indicator_max = item->Proto->IndicatorMax;
    int indicator_cur = item->Data.Indicator;

    if( item->IsWeapon() && item->WeapGetMaxAmmoCount() )
    {
        indicator_max = item->WeapGetMaxAmmoCount();
        indicator_cur = item->WeapGetAmmoCount();
    }

    if( indicator_max )
    {
        if( GameOpt.IndicatorType == INDICATOR_LINES || GameOpt.IndicatorType == INDICATOR_BOTH )
            DrawIndicator( IntWAmmoCount, IntAmmoPoints, COLOR_TEXT_GREEN, Procent( indicator_max, indicator_cur ), IntAmmoTick, true, false );
        if( GameOpt.IndicatorType == INDICATOR_NUMBERS || GameOpt.IndicatorType == INDICATOR_BOTH )
            SprMngr.DrawStr( Rect( IntWAmmoCountStr, item_offsx, item_offsy ), Str::FormatBuf( "%03d", indicator_cur ), 0, IfaceHold == IFACE_INT_ITEM ? COLOR_TEXT_DGREEN : COLOR_TEXT, FONT_TYPE_SPECIAL );
    }
    else if( GameOpt.IndicatorType == INDICATOR_LINES || GameOpt.IndicatorType == INDICATOR_BOTH )
    {
        DrawIndicator( IntWAmmoCount, IntAmmoPoints, COLOR_TEXT_GREEN, 0, IntAmmoTick, true, false );
    }

    // Deteoration indicator
    if( item->IsDeteriorable() )
    {
        if( GameOpt.IndicatorType == INDICATOR_LINES || GameOpt.IndicatorType == INDICATOR_BOTH )
            DrawIndicator( IntWWearProcent, IntWearPoints, COLOR_TEXT_RED, item->GetDeteriorationProc(), IntWearTick, true, false );
        if( GameOpt.IndicatorType == INDICATOR_NUMBERS || GameOpt.IndicatorType == INDICATOR_BOTH )
            SprMngr.DrawStr( Rect( IntWWearProcentStr, item_offsx, item_offsy ), Str::FormatBuf( "%d%%", item->GetDeteriorationProc() ), 0, IfaceHold == IFACE_INT_ITEM ? COLOR_TEXT_DRED : COLOR_TEXT_RED, FONT_TYPE_SPECIAL );
    }
    else if( GameOpt.IndicatorType == INDICATOR_LINES || GameOpt.IndicatorType == INDICATOR_BOTH )
    {
        DrawIndicator( IntWWearProcent, IntWearPoints, COLOR_TEXT_RED, 0, IntWearTick, true, false );
    }
}

int FOClient::IntLMouseDown()
{
    IfaceHold = IFACE_NONE;
    if( !Chosen || !IntVisible )
        return IFACE_NONE;

    if( IsCurInRect( IntBItem, 0, 0 ) )
    {
        IfaceHold = IFACE_INT_ITEM;
        return IfaceHold;
    }

    // if(!IsCurMode(CURSOR_DEFAULT) && !IsCurMode(CURSOR_MOVE)) return 0;

    if( IsCurInRect( IntBChangeSlot ) )
        IfaceHold = IFACE_INT_CHSLOT;
    else if( IsCurInRect( IntBInv ) )
        IfaceHold = IFACE_INT_INV;
    else if( IsCurInRect( IntBMenu ) )
        IfaceHold = IFACE_INT_MENU;
    else if( IsCurInRect( IntBSkill ) )
        IfaceHold = IFACE_INT_SKILL;
    else if( IsCurInRect( IntBMap ) )
        IfaceHold = IFACE_INT_MAP;
    else if( IsCurInRect( IntBChar ) )
        IfaceHold = IFACE_INT_CHAR;
    else if( IsCurInRect( IntBPip ) )
        IfaceHold = IFACE_INT_PIP;
    else if( IsCurInRect( IntBFix ) )
        IfaceHold = IFACE_INT_FIX;
    else if( IsCurInRect( IntBAddMess ) )
        IfaceHold = IFACE_INT_ADDMESS;
    else if( IsCurInRect( IntBMessFilter1 ) )
        IfaceHold = IFACE_INT_FILTER1;
    else if( IsCurInRect( IntBMessFilter2 ) )
        IfaceHold = IFACE_INT_FILTER2;
    else if( IsCurInRect( IntBMessFilter3 ) )
        IfaceHold = IFACE_INT_FILTER3;
    else if( IsCurInRect( IntBCombatTurn ) && IsTurnBasedMyTurn() )
        IfaceHold = IFACE_INT_COMBAT_TURN;
    else if( IsCurInRect( IntBCombatEnd ) && IsTurnBased )
        IfaceHold = IFACE_INT_COMBAT_END;
    else if( IsCurInRectNoTransp( IntMainPic->GetCurSprId(), IntWMain, 0, 0 ) )
        IfaceHold = IFACE_INT_MAIN;
    else if( IntAddMess && IsCurInRectNoTransp( IntPWAddMess->GetCurSprId(), IntWAddMess, 0, 0 ) )
        IfaceHold = IFACE_INT_MAIN;

    return IfaceHold;
}

void FOClient::IntRMouseDown()
{
    IfaceHold = IFACE_NONE;
    if( !Chosen || !IntVisible )
        return;
    if( IsCurInRect( IntBItem ) && Chosen->NextRateItem( false ) )
        Net_SendRateItem();
}

void FOClient::IntLMouseUp()
{
    if( !Chosen || IfaceHold == IFACE_NONE )
        return;

    if( IfaceHold == IFACE_INT_CHSLOT && IsCurInRect( IntBChangeSlot ) )
    {
        ChosenChangeSlot();
    }
    else if( IfaceHold == IFACE_INT_INV && IsCurInRect( IntBInv ) )
    {
        ShowScreen( CLIENT_SCREEN_INVENTORY );
    }
    else if( IfaceHold == IFACE_INT_MENU && IsCurInRect( IntBMenu ) )
    {
        ShowScreen( CLIENT_SCREEN_MENU );
    }
    else if( IfaceHold == IFACE_INT_SKILL && IsCurInRect( IntBSkill ) )
    {
        SboxUseOn.Clear();
        ShowScreen( CLIENT_SCREEN_SKILLBOX );
    }
    else if( IfaceHold == IFACE_INT_MAP && IsCurInRect( IntBMap ) )
    {
        ShowScreen( CLIENT_SCREEN_MINIMAP );
    }
    else if( IfaceHold == IFACE_INT_CHAR && IsCurInRect( IntBChar ) )
    {
        ShowScreen( CLIENT_SCREEN_CHARACTER );
        if( Chosen->Params[ST_UNSPENT_PERKS] )
            ShowScreen( CLIENT_SCREEN_PERK );
    }
    else if( IfaceHold == IFACE_INT_PIP && IsCurInRect( IntBPip ) )
    {
        ShowScreen( CLIENT_SCREEN_PIPBOY );
    }
    else if( IfaceHold == IFACE_INT_FIX && IsCurInRect( IntBFix ) )
    {
        ShowScreen( CLIENT_SCREEN_FIXBOY );
    }
    else if( IfaceHold == IFACE_INT_ITEM && IsCurInRect( IntBItem ) )
    {
        if( Chosen->GetUse() == USE_RELOAD )
        {
            SetAction( CHOSEN_USE_ITEM, Chosen->ItemSlotMain->GetId(), 0, TARGET_SELF_ITEM, 0, USE_RELOAD );
        }
        else if( Chosen->GetUse() < USE_MAX && Chosen->ItemSlotMain->IsWeapon() )
        {
            SetCurMode( CURSOR_USE_WEAPON );
        }
        else if( Chosen->GetUse() == USE_USE && Chosen->ItemSlotMain->IsCanUseOnSmth() )
        {
            SetCurMode( CURSOR_USE_ITEM );
        }
        else if( Chosen->GetUse() == USE_USE && Chosen->ItemSlotMain->IsCanUse() )
        {
            if( !Chosen->ItemSlotMain->IsHasTimer() )
                SetAction( CHOSEN_USE_ITEM, Chosen->ItemSlotMain->GetId(), 0, TARGET_SELF, 0, USE_USE );
            else
                TimerStart( Chosen->ItemSlotMain->GetId(), ResMngr.GetInvAnim( Chosen->ItemSlotMain->GetPicInv() ), Chosen->ItemSlotMain->GetInvColor() );
        }
    }
    else if( IfaceHold == IFACE_INT_ADDMESS && IsCurInRect( IntBAddMess ) )
    {
        IntAddMess = !IntAddMess;
        MessBoxGenerate();
    }
    else if( IfaceHold == IFACE_INT_FILTER1 && IsCurInRect( IntBMessFilter1 ) )
    {
		showTimestamps = !showTimestamps;
        MessBoxScroll = 0;
        MessBoxGenerate();
    }
    else if( IfaceHold == IFACE_INT_FILTER2 && IsCurInRect( IntBMessFilter2 ) )
    {
        MessBoxScroll = 0;
		IntMessBoxTabsShown = !IntMessBoxTabsShown;
		IntMessBoxActiveTab = 1;
        MessBoxGenerate();
    }
    else if( IfaceHold == IFACE_INT_FILTER3 && IsCurInRect( IntBMessFilter3 ) )
    {
        MessBoxScroll = 0;
        auto it = std::find( MessBoxFilters.begin(), MessBoxFilters.end(), MSGBOX_VIEW );
        if( it != MessBoxFilters.end() )
            MessBoxFilters.erase( it );
        else
            MessBoxFilters.push_back( MSGBOX_VIEW );
        MessBoxGenerate();
    }
    else if( IfaceHold == IFACE_INT_COMBAT_TURN && IsCurInRect( IntBCombatTurn ) && IsTurnBasedMyTurn() )
    {
        Net_SendCombat( COMBAT_TB_END_TURN, 1 );
        TurnBasedTime = 0;
        TurnBasedCurCritterId = 0;
    }
    else if( IfaceHold == IFACE_INT_COMBAT_END && IsCurInRect( IntBCombatEnd ) && IsTurnBased )
    {
        if( Chosen->IsRawParam( MODE_END_COMBAT ) )
            Net_SendCombat( COMBAT_TB_END_COMBAT, 0 );
        else
            Net_SendCombat( COMBAT_TB_END_COMBAT, 1 );
        Chosen->Params[MODE_END_COMBAT] = !Chosen->Params[MODE_END_COMBAT];
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::IntMouseMove()
{}
