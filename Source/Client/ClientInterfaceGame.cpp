#include "Core.h"

#include "Client.h"
#include "CritterType.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void FOClient::GameDraw()
{
    // Move cursor
    if( IsCurMode( CURSOR_MOVE ) )
    {
        uint16 hx, hy;
        if( (GameOpt.ScrollMouseRight || GameOpt.ScrollMouseLeft || GameOpt.ScrollMouseUp || GameOpt.ScrollMouseDown) || !GetCurHex( hx, hy, false ) )
        {
            HexMngr.SetCursorVisible( false );
        }
        else
        {
            HexMngr.SetCursorVisible( true );
            HexMngr.SetCursorPos( GameOpt.MouseX, GameOpt.MouseY, Keyb::CtrlDwn, false );
        }
    }

	//    Make sure smart cursor go to location stays at last click position
	if (!LegacyMouseCursor)
	{
		if ((IsCurMode(CURSOR_DEFAULT) || IsCurMode(CURSOR_USE_WEAPON)) && (SmartMouseLastClick))
		{
			if (HexMngr.ChosenDistanceHex(HexMngr.MouseXLastHexMoveClick, HexMngr.MouseYLastHexMoveClick) < 1)
			{
				HideSmartCursorLastPosition();
			}
			else {
				HexMngr.SetCursorVisible(true);
				HexMngr.SetCursorPos_Hex(HexMngr.MouseXLastHexMoveClick, HexMngr.MouseYLastHexMoveClick, true, true);
			}
		}
	}

    // Map
    HexMngr.DrawMap();

    // Look borders
    LookBordersDraw();

    // Critters
    for( auto it = HexMngr.GetCritters().begin(); it != HexMngr.GetCritters().end(); it++ )
    {
        CritterCl* cr = (*it).second;

        // Follow pic
        if( GameOpt.ShowGroups && cr->SprDrawValid && Chosen )
        {
            if( cr->GetId() == (uint)Chosen->Params[ST_FOLLOW_CRIT] )
            {
                SpriteInfo* si = SprMngr.GetSpriteInfo( WorldmapPFollowCrit->GetCurSprId() );
                Rect        tr = cr->GetTextRect();
                int         x = (int)( (tr.L + ( (tr.R - tr.L) / 2 ) + GameOpt.ScrOx) / GameOpt.SpritesZoom - (float)(si ? si->Width / 2 : 0) );
                int         y = (int)( (tr.T + GameOpt.ScrOy) / GameOpt.SpritesZoom - (float)(si ? si->Height : 0) );
                uint        col = (CheckDist( cr->GetHexX(), cr->GetHexY(), Chosen->GetHexX(), Chosen->GetHexY(), FOLLOW_DIST ) /* && Chosen->IsFree()*/) ? COLOR_IFACE : COLOR_IFACE_RED;
                SprMngr.DrawSprite( WorldmapPFollowCrit, x, y, col );
            }
            if( Chosen->GetId() == (uint)cr->Params[ST_FOLLOW_CRIT] )
            {
                SpriteInfo* si = SprMngr.GetSpriteInfo( WorldmapPFollowCritSelf->GetCurSprId() );
                Rect        tr = cr->GetTextRect();
                int         x = (int)( (tr.L + ( (tr.R - tr.L) / 2 ) + GameOpt.ScrOx) / GameOpt.SpritesZoom - (float)(si ? si->Width / 2 : 0) );
                int         y = (int)( (tr.T + GameOpt.ScrOy) / GameOpt.SpritesZoom - (float)(si ? si->Height : 0) );
                uint        col = (CheckDist( cr->GetHexX(), cr->GetHexY(), Chosen->GetHexX(), Chosen->GetHexY(), FOLLOW_DIST ) /* && Chosen->IsFree()*/) ? COLOR_IFACE : COLOR_IFACE_RED;
                SprMngr.DrawSprite( WorldmapPFollowCritSelf, x, y, col );
            }
        }

        // Text on head
        cr->DrawTextOnHead();
    }

    // Texts on map
    uint tick = Timer::GameTick();
    for( auto it = GameMapTexts.begin(); it != GameMapTexts.end();)
    {
        MapText& mt = (*it);
        if( tick >= mt.StartTick + mt.Tick )
            it = GameMapTexts.erase( it );
        else
        {
            uint   dt = tick - mt.StartTick;
            int    procent = Procent( mt.Tick, dt );
            Rect   r = mt.Pos.Interpolate( mt.EndPos, procent );
            Field& f = HexMngr.GetField( mt.HexX, mt.HexY );
            int    x = (int)( (f.ScrX + HEX_OX + GameOpt.ScrOx) / GameOpt.SpritesZoom - 100.0f - (float)(mt.Pos.L - r.L) );
            int    y = (int)( (f.ScrY + HEX_OY - mt.Pos.H() - (mt.Pos.T - r.T) + GameOpt.ScrOy) / GameOpt.SpritesZoom - 70.0f );

            uint   color = mt.Color;
            if( mt.Fade )
                color = (color ^ 0xFF000000) | ( (0xFF * (100 - procent) / 100) << 24 );
            else if( mt.Tick > 500 )
            {
                uint hide = mt.Tick - 200;
                if( dt >= hide )
                {
                    uint alpha = 0xFF * (100 - Procent( mt.Tick - hide, dt - hide ) ) / 100;
                    color = (alpha << 24) | (color & 0xFFFFFF);
                }
            }

            SprMngr.DrawStr( Rect( x, y, x + 200, y + 70 ), mt.Text.c_str(), FONT_FLAG_CENTERX | FONT_FLAG_BOTTOM | FONT_FLAG_BORDERED, color, mapFont );
            it++;
        }
    }
}

void FOClient::GameKeyDown( uint8 dik, const char* dik_text [[maybe_unused]] )
{
    if( ConsoleActive )
        return;

    if( Keyb::AltDwn && GameOpt.DebugInfo )
    {
        static int anim_offs = 0;
        switch( dik )
        {
            // Show/Hide sprites
//              case DIK_1: GameOpt.ShowItem=!GameOpt.ShowItem; HexMngr.RefreshMap(); break;
//              case DIK_2: GameOpt.ShowScen=!GameOpt.ShowScen; HexMngr.RefreshMap(); break;
//              case DIK_3: GameOpt.ShowWall=!GameOpt.ShowWall; HexMngr.RefreshMap(); break;
//              case DIK_4: GameOpt.ShowCrit=!GameOpt.ShowCrit; HexMngr.RefreshMap(); break;
//              case DIK_5: GameOpt.ShowTile=!GameOpt.ShowTile; HexMngr.RefreshMap(); break;
//              case DIK_6: GameOpt.ShowRoof=!GameOpt.ShowRoof; HexMngr.RefreshMap(); break;

            #define CHOSEN_ANIMATE( anim2 ) \
                if( Chosen )                \
                    Chosen->Animate( 0, anim_offs + (anim2), NULL )
            case DIK_0:
                if( Keyb::CtrlDwn )
                    anim_offs = 0;
                else
                    CHOSEN_ANIMATE( 0 );
                break;
            case DIK_1:
                if( Keyb::CtrlDwn )
                    anim_offs = 10;
                else
                    CHOSEN_ANIMATE( 1 );
                break;
            case DIK_2:
                if( Keyb::CtrlDwn )
                    anim_offs = 20;
                else
                    CHOSEN_ANIMATE( 2 );
                break;
            case DIK_3:
                if( Keyb::CtrlDwn )
                    anim_offs = 30;
                else
                    CHOSEN_ANIMATE( 3 );
                break;
            case DIK_4:
                if( Keyb::CtrlDwn )
                    anim_offs = 40;
                else
                    CHOSEN_ANIMATE( 4 );
                break;
            case DIK_5:
                if( Keyb::CtrlDwn )
                    anim_offs = 50;
                else
                    CHOSEN_ANIMATE( 5 );
                break;
            case DIK_6:
                if( Keyb::CtrlDwn )
                    anim_offs = 60;
                else
                    CHOSEN_ANIMATE( 6 );
                break;
            case DIK_7:
                if( Keyb::CtrlDwn )
                    anim_offs = 70;
                else
                    CHOSEN_ANIMATE( 7 );
                break;
            case DIK_8:
                if( Keyb::CtrlDwn )
                    anim_offs = 80;
                else
                    CHOSEN_ANIMATE( 8 );
                break;
            case DIK_9:
                if( Keyb::CtrlDwn )
                    anim_offs = 90;
                else
                    CHOSEN_ANIMATE( 9 );
                break;
            case DIK_A:
                if( Keyb::CtrlDwn )
                    anim_offs = 100;
                else
                    CHOSEN_ANIMATE( 10 );
                break;
            case DIK_B:
                if( Keyb::CtrlDwn )
                    anim_offs = 110;
                else
                    CHOSEN_ANIMATE( 11 );
                break;
            case DIK_C:
                if( Keyb::CtrlDwn )
                    anim_offs = 120;
                else
                    CHOSEN_ANIMATE( 12 );
                break;
            case DIK_D:
                if( Keyb::CtrlDwn )
                    anim_offs = 130;
                else
                    CHOSEN_ANIMATE( 13 );
                break;
            case DIK_E:
                if( Keyb::CtrlDwn )
                    anim_offs = 140;
                else
                    CHOSEN_ANIMATE( 14 );
                break;
            case DIK_F:
                if( Keyb::CtrlDwn )
                    anim_offs = 150;
                else
                    CHOSEN_ANIMATE( 15 );
                break;
            default:
                break;
        }

        return;
    }

    if( Keyb::CtrlDwn || Keyb::ShiftDwn || Keyb::AltDwn )
        return;

    switch( dik )
    {
        case DIK_EQUALS:
        case DIK_ADD:
            GameOpt.Light += 5;
            if( GameOpt.Light > 50 )
                GameOpt.Light = 50;
            SetDayTime( true );
            break;
        case DIK_MINUS:
        case DIK_SUBTRACT:
            GameOpt.Light -= 5;
            if( GameOpt.Light < 0 )
                GameOpt.Light = 0;
            SetDayTime( true );
            break;
        default:
            break;
    }

    if( Chosen )
    {
        switch( dik )
        {
            // Hot keys
            case DIK_A:
                if( Chosen->ItemSlotMain->IsWeapon() && Chosen->GetUse() < USE_MAX )
                    SetCurMode( CURSOR_USE_WEAPON );
                break;
            case DIK_C:
                ShowScreen( CLIENT_SCREEN_CHARACTER );
                if( Chosen->Params[ST_UNSPENT_PERKS] )
                    ShowScreen( CLIENT_SCREEN_PERK );
                break;
            case DIK_G:
                TryPickItemOnGround();
                break;
            case DIK_T:
                GameOpt.ShowGroups = !GameOpt.ShowGroups;
                break;
            case DIK_I:
                ShowScreen( CLIENT_SCREEN_INVENTORY );
                break;
            case DIK_P:
				RecalcPipQuestTabRectangles();
                ShowScreen( CLIENT_SCREEN_PIPBOY );
                break;
            case DIK_U:
                ShowScreen( CLIENT_SCREEN_FIXBOY );
                break;
            // case DIK_Z: PipBoy clock
            case DIK_O:
                ShowScreen( CLIENT_SCREEN_MENU );
                break;
            case DIK_B:
                ChosenChangeSlot();
                break;
			case DIK_Q:
				if (!LegacyMouseCursor) {
					GameMouseCrosshairToLook();
				}
				break;
			case DIK_M:
				if (!LegacyMouseCursor) {
					GameMouseCrosshairToMove();
				}
				else {
					IfaceHold = IFACE_GAME_MNEXT;
					GameRMouseUp();
				}
                break;
            case DIK_N:
                if( Chosen->NextRateItem( false ) )
                    Net_SendRateItem();
                break;
            case DIK_Y:
                SboxUseOn.Clear();
                ShowScreen( CLIENT_SCREEN_SKILLBOX );
                break;
            case DIK_SLASH:
                AddMess( MSGBOX_GAME, Str::FormatBuf( "Time: %02d.%02d.%d %02d:%02d:%02d x%u", GameOpt.Day, GameOpt.Month, GameOpt.Year, GameOpt.Hour, GameOpt.Minute, GameOpt.Second, GameOpt.TimeMultiplier ) );
                break;
            case DIK_COMMA:
                SetAction( CHOSEN_DIR, 1 /*CW*/ );
				Net_SendDir();
                break;
            case DIK_PERIOD:
                SetAction( CHOSEN_DIR, 0 /*CCW*/ );
				Net_SendDir();
				break;
            case DIK_TAB:
                ShowScreen( CLIENT_SCREEN_MINIMAP );
                break;
            case DIK_HOME:
                HexMngr.ScrollToHex( Chosen->HexX, Chosen->HexY, 0.1, true );
                break;
            case DIK_SCROLL:
                if( HexMngr.AutoScroll.LockedCritter )
                    HexMngr.AutoScroll.LockedCritter = 0;
                else
                    HexMngr.AutoScroll.LockedCritter = Chosen->GetId();
                break;
            // Skills
            case DIK_1:
                SetAction( CHOSEN_USE_SKILL_ON_CRITTER, SK_SNEAK );
                break;
            case DIK_2:
                CurSkill = SK_LOCKPICK;
                SetCurMode( CURSOR_USE_SKILL );
                break;
            case DIK_3:
                CurSkill = SK_STEAL;
                SetCurMode( CURSOR_USE_SKILL );
                break;
            case DIK_4:
                CurSkill = SK_TRAPS;
                SetCurMode( CURSOR_USE_SKILL );
                break;
            case DIK_5:
                CurSkill = SK_FIRST_AID;
                SetCurMode( CURSOR_USE_SKILL );
                break;
            case DIK_6:
                CurSkill = SK_DOCTOR;
                SetCurMode( CURSOR_USE_SKILL );
                break;
            case DIK_7:
                CurSkill = SK_SCIENCE;
                SetCurMode( CURSOR_USE_SKILL );
                break;
            case DIK_8:
                CurSkill = SK_REPAIR;
                SetCurMode( CURSOR_USE_SKILL );
                break;
            default:
                break;
        }
    }
}

void FOClient::GameLMouseDown()
{
    IfaceHold = IFACE_NONE;
    if( !Chosen )
        return;

	if (IsCurMode(CURSOR_DEFAULT))
	{
		LMenuTryActivate();
    }
    else if( IsCurMode( CURSOR_MOVE ) )
    {
		//    set last move hex location
		if (!LegacyMouseCursor) {
			HexMngr.GetHexPixel(GameOpt.MouseX, GameOpt.MouseY, HexMngr.MouseXLastHexMoveClick, HexMngr.MouseYLastHexMoveClick);
		}

        ActionEvent* act = (IsAction( CHOSEN_MOVE ) ? &ChosenAction[0] : NULL);
        uint16 hx, hy;
        if( act && Timer::FastTick() - act->Param[5] < (GameOpt.DoubleClickTime ? GameOpt.DoubleClickTime : GetDoubleClickTicks() ) )
        {
            act->Param[2] = (GameOpt.AlwaysRun ? 0 : 1);
            act->Param[4] = 0;
        }
        else if( GetCurHex( hx, hy, false ) && Chosen )
        {
            uint dist = DistGame( Chosen->GetHexX(), Chosen->GetHexY(), hx, hy );
            bool is_run = (Keyb::ShiftDwn ? (!GameOpt.AlwaysRun) : (GameOpt.AlwaysRun && dist >= GameOpt.AlwaysRunMoveDist) );
            SetAction( CHOSEN_MOVE, hx, hy, is_run, 0, act ? 0 : 1, Timer::FastTick() );
        }
    }
    else if( IsCurMode( CURSOR_USE_ITEM ) || IsCurMode( CURSOR_USE_WEAPON ) )
    {
        CritterCl* cr;
        ItemHex* item;
        if( Chosen->ItemSlotMain->IsWeapon() && Chosen->GetUse() < USE_MAX )
        {
            cr = HexMngr.GetCritterPixel( GameOpt.MouseX, GameOpt.MouseY, true );
            if( cr == Chosen )
                cr = NULL;
            item = NULL;
        }
        else
        {
            HexMngr.GetSmthPixel( GameOpt.MouseX, GameOpt.MouseY, item, cr );
        }

        if( cr )
        {
            // Memory target id
            TargetSmth.SetCritter( cr->GetId() );

            // Aim shoot
            if( Chosen->ItemSlotMain->IsWeapon() && Chosen->GetUse() < USE_MAX && cr != Chosen && Chosen->IsAim() )
            {
				if (!CritType::IsCanAim(Chosen->GetCrType()))
				{
					AddMess(MSGBOX_GAME, "Aim attack is not aviable for this critter type.");
					if (!LegacyMouseCursor) {
						HideSmartCursorLastPosition();
					}
				}
				else if (!Chosen->IsRawParam(MODE_NO_AIM))
				{
					ShowScreen(CLIENT_SCREEN_AIM);
				}
				return;
            }

            // Use item
            SetAction( CHOSEN_USE_ITEM, Chosen->ItemSlotMain->GetId(), Chosen->ItemSlotMain->GetProtoId(), TARGET_CRITTER, cr->GetId(), Chosen->GetFullRate() );
			if (!LegacyMouseCursor) {
				HideSmartCursorLastPosition();
			}
        }
        else if( item )
        {
            TargetSmth.SetItem( item->GetId() );
            SetAction( CHOSEN_USE_ITEM, Chosen->ItemSlotMain->GetId(), Chosen->ItemSlotMain->GetProtoId(), item->IsItem() ? TARGET_ITEM : TARGET_SCENERY, item->GetId(), USE_USE );
			if (!LegacyMouseCursor) {
				HideSmartCursorLastPosition();
			}
		}
    }
    else if( IsCurMode( CURSOR_USE_SKILL ) )
    {
        CritterCl* cr;
        ItemHex* item;
        HexMngr.GetSmthPixel( GameOpt.MouseX, GameOpt.MouseY, item, cr );

		// Use skill
		if (cr)
		{
			SetAction(CHOSEN_USE_SKILL_ON_CRITTER, CurSkill, cr->GetId(), Chosen->GetFullRate());
			if (!LegacyMouseCursor) {
				SetCurMode(CURSOR_DEFAULT);
				HideSmartCursorLastPosition();
			}
		}
		else
			if (item && item->IsCanUseSkill())
			{
				if (item->IsScenOrGrid()) {
					SetAction(CHOSEN_USE_SKILL_ON_SCENERY, CurSkill, item->GetProtoId(), item->GetHexX(), item->GetHexY());
					if (!LegacyMouseCursor) {
						SetCurMode(CURSOR_DEFAULT);
						HideSmartCursorLastPosition();
					}
				}
				else {
					SetAction(CHOSEN_USE_SKILL_ON_ITEM, false, CurSkill, item->GetId());
					if (!LegacyMouseCursor) {
						SetCurMode(CURSOR_DEFAULT);
						HideSmartCursorLastPosition();
					}
				}
			}
			else {
				if (LegacyMouseCursor) {
					SetCurMode(CURSOR_DEFAULT);
				}
				else {
					//    Do nothing, but also do not change cursor, to help if misclick! If other behaviour req uncomment.
					//SetCurMode(CURSOR_DEFAULT);
				}
			}
    }
}

void FOClient::GameLMouseUp()
{
    IfaceHold = IFACE_NONE;
}

void FOClient::GameRMouseDown()
{
	if (!LegacyMouseCursor) {
		//    copied from Left Mouse Down when about to move
		ActionEvent* act = (IsAction(CHOSEN_MOVE) ? &ChosenAction[0] : NULL);
		uint16 hx, hy;
		if (act && Timer::FastTick() - act->Param[5] < (GameOpt.DoubleClickTime ? GameOpt.DoubleClickTime : GetDoubleClickTicks()))
		{
			act->Param[2] = (GameOpt.AlwaysRun ? 0 : 1);
			act->Param[4] = 0;
		}
		else if (GetCurHex(hx, hy, false) && Chosen)
		{
			uint dist = DistGame(Chosen->GetHexX(), Chosen->GetHexY(), hx, hy);
			bool is_run = (Keyb::ShiftDwn ? (!GameOpt.AlwaysRun) : (GameOpt.AlwaysRun && dist >= GameOpt.AlwaysRunMoveDist));

			//    Show where we clicked, until click is released
			SmartMouseLastClick = true;
			HexMngr.SetCursorVisible(true);
			HexMngr.SetCursorPos(GameOpt.MouseX, GameOpt.MouseY, true, false);
			HexMngr.GetHexPixel(GameOpt.MouseX, GameOpt.MouseY, HexMngr.MouseXLastHexMoveClick, HexMngr.MouseYLastHexMoveClick);

			SetAction(CHOSEN_MOVE, hx, hy, is_run, 0, act ? 0 : 1, Timer::FastTick());
		}
	}
	else {
		IfaceHold = IFACE_NONE;
		if (!(IntVisible && ((IsCurInRect(IntWMain) && SprMngr.IsPixNoTransp(IntMainPic->GetCurSprId(), GameOpt.MouseX - IntWMain[0], GameOpt.MouseY - IntWMain[1], false)) ||
			(IntAddMess && IsCurInRect(IntWAddMess) && SprMngr.IsPixNoTransp(IntPWAddMess->GetCurSprId(), GameOpt.MouseX - IntWAddMess[0], GameOpt.MouseY - IntWAddMess[1], false)))))
			IfaceHold = IFACE_GAME_MNEXT;
	}
}

void FOClient::GameRMouseUp()
{
	if (LegacyMouseCursor) {
		if (IfaceHold == IFACE_GAME_MNEXT && Chosen)
		{
			switch (GetCurMode())
			{
			case CURSOR_DEFAULT:
				SetCurMode(CURSOR_MOVE);
				break;
			case CURSOR_MOVE:
				if (Chosen->GetParam(TO_BATTLE) && Chosen->ItemSlotMain->IsWeapon())
					SetCurMode(CURSOR_USE_WEAPON);
				else
					SetCurMode(CURSOR_DEFAULT);
				break;
			case CURSOR_USE_ITEM:
				SetCurMode(CURSOR_DEFAULT);
				break;
			case CURSOR_USE_WEAPON:
				SetCurMode(CURSOR_DEFAULT);
				break;
			case CURSOR_USE_SKILL:
				SetCurMode(CURSOR_MOVE);
				break;
			default:
				SetCurMode(CURSOR_DEFAULT);
				break;
			}
		}
		IfaceHold = IFACE_NONE;
	}
	else {
		//	with smart cursor enable, nothing to do, can be used later for visual effects
	}
}

void FOClient::HideSmartCursorLastPosition()
{
	HexMngr.SetCursorVisible(false);
	SmartMouseLastClick = false;
	HexMngr.MouseXLastHexMoveClick = Chosen->GetHexX();
	HexMngr.MouseYLastHexMoveClick = Chosen->GetHexY();
}

void FOClient::GameMouseCrosshairToMove()
{
	SetCurMode(CURSOR_MOVE);
}

void FOClient::GameMouseCrosshairToLook()
{
	SetCurMode(CURSOR_DEFAULT);
}
