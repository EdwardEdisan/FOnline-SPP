#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "ResourceManager.h"
#include "Utils.h"
#include "Window.h"

using namespace std;

void FOClient::SetCurMode( int new_cur )
{
    if( CurModeLast != CurMode )
        CurModeLast = CurMode;
    CurMode = new_cur;

    LMenuSet( LMENU_OFF );

    if( CurMode == CURSOR_USE_WEAPON && IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) && Chosen && Chosen->ItemSlotMain->IsWeapon() )
        HexMngr.SetCrittersContour( CONTOUR_CUSTOM );
    else if( CurModeLast == CURSOR_USE_WEAPON )
        HexMngr.SetCrittersContour( 0 );

    if( CurMode == CURSOR_MOVE )
        HexMngr.SetCursorVisible( true );
    else if( CurModeLast == CURSOR_MOVE )
        HexMngr.SetCursorVisible( false );
}

void FOClient::SetCurCastling( int cur1, int cur2 )
{
    if( CurMode == cur1 )
        SetCurMode( cur2 );
    else if( CurMode == cur2 )
        SetCurMode( cur1 );
}

void FOClient::SetLastCurMode()
{
    if( CurModeLast == CURSOR_WAIT )
        return;
    if( CurMode == CurModeLast )
        return;
    SetCurMode( CurModeLast );
}

void FOClient::SetCurPos( int x, int y )
{
    GameOpt.MouseX = x;
    GameOpt.MouseY = y;
    MainWindow->MoveMouse( x, y );
}

void FOClient::CurDraw()
{
    if( GameOpt.HideCursor )
        return;

    SpriteInfo* si = NULL;
    int x = 0, y = 0;

    // Wait
    if( IsCurMode( CURSOR_WAIT ) )
    {
        if( (si = SprMngr.GetSpriteInfo( CurPWait->GetCurSprId() )) != NULL )
        {
            x = GameOpt.MouseX - (si->Width / 2) + si->OffsX;
            y = GameOpt.MouseY - si->Height + si->OffsY;
            SprMngr.DrawSprite( CurPWait, x, y );
        }
        return;
    }

    // Game scroll
    if( IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) && GetActiveScreen() == CLIENT_SCREEN_NONE )
    {
        AnyFrames* cur_di = NULL;

        if( GameOpt.ScrollMouseRight )
            cur_di = CurPScrRt;
        else if( GameOpt.ScrollMouseLeft )
            cur_di = CurPScrLt;
        else if( GameOpt.ScrollMouseUp )
            cur_di = CurPScrUp;
        else if( GameOpt.ScrollMouseDown )
            cur_di = CurPScrDw;

        if( GameOpt.ScrollMouseRight && GameOpt.ScrollMouseUp )
            cur_di = CurPScrRU;
        else if( GameOpt.ScrollMouseLeft && GameOpt.ScrollMouseUp )
            cur_di = CurPScrLU;
        else if( GameOpt.ScrollMouseRight && GameOpt.ScrollMouseDown )
            cur_di = CurPScrRD;
        else if( GameOpt.ScrollMouseLeft && GameOpt.ScrollMouseDown )
            cur_di = CurPScrLD;

        if( cur_di )
        {
            if( !(si = SprMngr.GetSpriteInfo( CurPDef->GetCurSprId() ) ) )
                return;

            //	x=cur_x-si->offs_x;
            //	y=cur_y-si->offs_y;
            x = GameOpt.MouseX - (si->Width / 2) + si->OffsX;
            y = GameOpt.MouseY - si->Height + si->OffsY;

            if( cur_di == CurPScrRt )
            {
                x -= si->Width;
                y -= si->Height / 2;
            }
            else if( cur_di == CurPScrLt )
            {
                y -= si->Height / 2;
            }
            else if( cur_di == CurPScrUp )
            {
                x -= si->Width / 2;
            }
            else if( cur_di == CurPScrDw )
            {
                x -= si->Width / 2;
                y -= si->Height;
            }
            else if( cur_di == CurPScrRU )
            {
                x -= si->Width;
            }
            else if( cur_di == CurPScrRD )
            {
                x -= si->Width;
                y -= si->Height;
            }
            else if( cur_di == CurPScrLD )
            {
                y -= si->Height;
            }

            SprMngr.DrawSprite( cur_di, x, y );
            return;
        }
    }

    // Messboxes scroll
    Rect rmb = MessBoxCurRectScroll();
    if( !rmb.IsZero() && IsCurInRect( rmb ) )
    {
        AnyFrames* anim = IntPBScrDnDn;
        if( IsCurInRect( Rect( rmb.L, rmb.T, rmb.R, rmb.CY() ) ) )
            anim = IntPBScrUpDn;
        if( (si = SprMngr.GetSpriteInfo( anim->GetCurSprId() )) != NULL )
            SprMngr.DrawSprite( anim, GameOpt.MouseX - si->Width / 2, GameOpt.MouseY - si->Height / 2 );
        return;
    }

    // Other cursors
    switch( GetCurMode() )
    {
        case CURSOR_USE_WEAPON:
        {
            if( !(si = SprMngr.GetSpriteInfo( CurPUseItem->GetCurSprId() ) ) )
                return;
            x = GameOpt.MouseX - (si->Width / 2) + si->OffsX;
            y = GameOpt.MouseY - si->Height + si->OffsY;
            SprMngr.DrawSprite( CurPUseItem, x, y );

            CritterCl* cr = HexMngr.GetCritterPixel( GameOpt.MouseX, GameOpt.MouseY, true );
            if( !cr || !Chosen || cr == Chosen )
                break;

            if( !HexMngr.TraceBullet( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY(), Chosen->GetAttackDist(), 0.0f, cr, false, NULL, 0, NULL, NULL, NULL, true ) )
                break;

            int hit = ScriptGetHitProc( cr, HIT_LOCATION_NONE );
            if( !hit )
                break;

            char str[16];
            Str::Format( str, "%d%%", hit );

            SprMngr.Flush();
            SprMngr.DrawStr( Rect( GameOpt.MouseX + 6, GameOpt.MouseY + 6, x + 500, y + 500 ), str, FONT_FLAG_BORDERED, COLOR_TEXT_RED, mapFont );
            break;
        }
        case CURSOR_USE_ITEM:
        case CURSOR_USE_SKILL:
        {
            if( !(si = SprMngr.GetSpriteInfo( CurPUseSkill->GetCurSprId() ) ) )
                return;
            x = GameOpt.MouseX - (si->Width / 2) + si->OffsX;
            y = GameOpt.MouseY - si->Height + si->OffsY;
            SprMngr.DrawSprite( CurPUseSkill, x, y );
            break;
        }
        case CURSOR_MOVE:
            uint16 hx, hy;
            if( GetCurHex( hx, hy, false ) )
                break;
        /*{
                Field& f=HexMngr.HexField[TargetY][TargetX];
                if(!(si=SprMngr.GetSpriteInfo(CurPMove))) return;

                if(HexMngr.IsHexPassed(TargetX,TargetY))
                        SprMngr.DrawSpriteSize(CurPMove,(f.ScrX+1+GameOpt.ScrOx)/GameOpt.SpritesZoom,(f.ScrY-1+GameOpt.ScrOy)/GameOpt.SpritesZoom,si->Width/GameOpt.SpritesZoom,si->Height/GameOpt.SpritesZoom,TRUE,FALSE);
                else
                        SprMngr.DrawSpriteSize(CurPMoveBlock,(f.ScrX+1+GameOpt.ScrOx)/GameOpt.SpritesZoom,(f.ScrY-1+GameOpt.ScrOy)/GameOpt.SpritesZoom,si->Width/GameOpt.SpritesZoom,si->Height/GameOpt.SpritesZoom,TRUE,FALSE);

                break;
           }*/
        // Draw default
        case CURSOR_DEFAULT:
            if( !(si = SprMngr.GetSpriteInfo( CurPDef->GetCurSprId() ) ) )
                return;
            if( IsLMenu() )
            {
                x = LMenuRestoreCurX - (si->Width / 2) + si->OffsX;
                y = LMenuRestoreCurY - si->Height + si->OffsY;
            }
            else
            {
                x = GameOpt.MouseX - (si->Width / 2) + si->OffsX;
                y = GameOpt.MouseY - si->Height + si->OffsY;
            }
            SprMngr.DrawSprite( CurPDef, x, y );
            break;
        case CURSOR_HAND:
            if( !Chosen )
                break;

            if( GetActiveScreen() == CLIENT_SCREEN_INVENTORY )
            {
                if( IfaceHold && InvHoldId )
                {
                    Item* item = Chosen->GetItem( InvHoldId );
                    if( !item )
                        break;
                    AnyFrames* anim = ResMngr.GetInvAnim( item->GetPicInv() );
                    if( !anim )
                        break;
                    if( !(si = SprMngr.GetSpriteInfo( anim->GetCurSprId() ) ) )
                        return;
                    x = GameOpt.MouseX - (si->Width / 2) + si->OffsX;
                    y = GameOpt.MouseY - (si->Height / 2) + si->OffsY;
                    SprMngr.DrawSprite( anim, x, y, item->GetInvColor() );
                }
                else
                {
DrawCurHand:
                    if( !(si = SprMngr.GetSpriteInfo( CurPHand->GetCurSprId() ) ) )
                        return;
                    x = GameOpt.MouseX - (si->Width / 2) + si->OffsX;
                    y = GameOpt.MouseY - si->Height + si->OffsY;
                    SprMngr.DrawSprite( CurPHand, x, y );
                    break;
                }
            }
            else if( GetActiveScreen() == CLIENT_SCREEN_BARTER )
            {
                if( IfaceHold && BarterHoldId )
                {
                    ItemVec* cont = NULL;
                    switch( IfaceHold )
                    {
                        case IFACE_BARTER_CONT1:
                            cont = &InvContInit;
                            break;
                        case IFACE_BARTER_CONT2:
                            cont = &BarterCont2Init;
                            break;
                        case IFACE_BARTER_CONT1O:
                            cont = &BarterCont1oInit;
                            break;
                        case IFACE_BARTER_CONT2O:
                            cont = &BarterCont2oInit;
                            break;
                        default:
                            goto DrawCurHand;
                    }

                    auto it = std::find( cont->begin(), cont->end(), BarterHoldId );
                    if( it == cont->end() )
                        goto DrawCurHand;
                    Item* item = &(*it);

                    AnyFrames* anim = ResMngr.GetInvAnim( item->GetPicInv() );
                    if( !anim )
                        goto DrawCurHand;

                    if( !(si = SprMngr.GetSpriteInfo( anim->GetCurSprId() ) ) )
                        goto DrawCurHand;
                    x = GameOpt.MouseX - (si->Width / 2) + si->OffsX;
                    y = GameOpt.MouseY - (si->Height / 2) + si->OffsY;
                    SprMngr.DrawSprite( anim, x, y, item->GetInvColor() );
                }
                else
                    goto DrawCurHand;
            }
            else if( GetActiveScreen() == CLIENT_SCREEN_PICKUP && PupHoldId )
            {
                Item* item = GetContainerItem( IfaceHold == IFACE_PUP_CONT1 ? PupCont1 : PupCont2, PupHoldId );
                if( item )
                {
                    AnyFrames* anim = ResMngr.GetInvAnim( item->GetPicInv() );
                    if( anim )
                    {
                        if( !(si = SprMngr.GetSpriteInfo( anim->GetCurSprId() ) ) )
                            return;
                        x = GameOpt.MouseX - (si->Width / 2) + si->OffsX;
                        y = GameOpt.MouseY - (si->Height / 2) + si->OffsY;
                        SprMngr.DrawSprite( anim, x, y, item->GetInvColor() );
                    }
                }
            }
            else
                goto DrawCurHand;
            break;
        default:
            SetCurMode( CURSOR_DEFAULT );
            break;
    }
}
