#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Text.h"

using namespace std;

void ContainerWheelScroll( int items_count, int cont_height, int item_height, int& cont_scroll, int wheel_data )
{
    int height_items = cont_height / item_height;
    int scroll = 1;
    if( Keyb::ShiftDwn )
        scroll = height_items;
    if( wheel_data > 0 )
        scroll = -scroll;
    cont_scroll += scroll;
    if( cont_scroll < 0 )
        cont_scroll = 0;
    else if( cont_scroll > items_count - height_items )
        cont_scroll = max( 0, items_count - height_items );
}

void FOClient::ProcessMouseWheel( int data )
{
    int screen = GetActiveScreen();

/************************************************************************/
/* Split value                                                          */
/************************************************************************/
    if( screen == CLIENT_SCREEN_SPLIT )
    {
        if( IsCurInRect( SplitWValue, SplitX, SplitY ) || IsCurInRect( SplitWItem, SplitX, SplitY ) )
        {
            if( data > 0 && SplitValue < SplitMaxValue )
                SplitValue++;
            else if( data < 0 && SplitValue > SplitMinValue )
                SplitValue--;
        }
    }
/************************************************************************/
/* Timer value                                                          */
/************************************************************************/
    else if( screen == CLIENT_SCREEN_TIMER )
    {
        if( IsCurInRect( TimerWValue, TimerX, TimerY ) || IsCurInRect( TimerWItem, TimerX, TimerY ) )
        {
            if( data > 0 && TimerValue < TIMER_MAX_VALUE )
                TimerValue++;
            else if( data < 0 && TimerValue > TIMER_MIN_VALUE )
                TimerValue--;
        }
    }
/************************************************************************/
/* Use scroll                                                           */
/************************************************************************/
    else if( screen == CLIENT_SCREEN_USE )
    {
        if( IsCurInRect( UseWInv, UseX, UseY ) )
            ContainerWheelScroll( (int)UseCont.size(), UseWInv.H(), UseHeightItem, UseScroll, data );
    }
/************************************************************************/
/* PerkUp scroll                                                        */
/************************************************************************/
    else if( screen == CLIENT_SCREEN_PERK )
    {
        if( data > 0 && IsCurInRect( PerkWPerks, PerkX, PerkY ) && PerkScroll > 0 )
            PerkScroll--;
        else if( data < 0 && IsCurInRect( PerkWPerks, PerkX, PerkY ) && PerkScroll < (int)PerkCollection.size() - 1 )
            PerkScroll++;
    }
/************************************************************************/
/* Local, global map zoom, global tabs scroll, mess box scroll          */
/************************************************************************/
    else if( screen == CLIENT_SCREEN_NONE || screen == CLIENT_SCREEN_WM_TOWNVIEW )
    {
        Rect r = MessBoxCurRectDraw();
		if( !r.IsZero() && IsCurInRect( r ) )
        {
			if (Keyb::CtrlDwn) {
				if (data < 0) {
					messboxFont = fontManager.getPrev(messboxFont);
					MessBoxGenerate();
				}
				if (data > 0) {
					messboxFont = fontManager.getNext(messboxFont);
					MessBoxGenerate();
				}
			}
			else {
				if (data > 0)
				{
					if (GameOpt.MsgboxInvert && MessBoxScroll > 0)
						MessBoxScroll--;
					if (!GameOpt.MsgboxInvert && MessBoxScroll < MessBoxMaxScroll)
						MessBoxScroll++;
					MessBoxGenerate();
				}
				else
				{
					if (GameOpt.MsgboxInvert && MessBoxScroll < MessBoxMaxScroll)
						MessBoxScroll++;
					if (!GameOpt.MsgboxInvert && MessBoxScroll > 0)
						MessBoxScroll--;
					MessBoxGenerate();
				}
			}
        }
        else if( IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) )
        {
			if( IntVisible && Chosen && IsCurInRect( IntBItem ) )
            {
                bool send = false;
                if( data > 0 )
                    send = Chosen->NextRateItem( true );
                else
                    send = Chosen->NextRateItem( false );
                if( send )
                    Net_SendRateItem();
            }

            if( !ConsoleActive && GameOpt.MapZooming && IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) && GameOpt.SpritesZoomMin != GameOpt.SpritesZoomMax )
            {
                HexMngr.ChangeZoom( data > 0 ? -1 : 1 );
                RebuildLookBorders = true;
            }
        }
        else if( IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ) )
        {
			GmapChangeZoom( (float)-data / 20.0f );
            if( IsCurInRect( WorldmapWTabs ) )
            {
                if( data > 0 )
                {
                    if( WorldmapTabNextX )
                        WorldmapTabsScrX -= 26;
                    if( WorldmapTabNextY )
                        WorldmapTabsScrY -= 26;
                    if( WorldmapTabsScrX < 0 )
                        WorldmapTabsScrX = 0;
                    if( WorldmapTabsScrY < 0 )
                        WorldmapTabsScrY = 0;
                }
                else
                {
                    if( WorldmapTabNextX )
                        WorldmapTabsScrX += 26;
                    if( WorldmapTabNextY )
                        WorldmapTabsScrY += 26;

                    int tabs_count = 0;
                    for( uint i = 0, j = (uint)GmapLoc.size(); i < j; i++ )
                    {
                        GmapLocation& loc = GmapLoc[i];
                        if( MsgGM->Count( STR_GM_LABELPIC_( loc.LocPid ) ) && ResMngr.GetIfaceAnim( Str::GetHash( MsgGM->GetStr( STR_GM_LABELPIC_( loc.LocPid ) ) ) ) )
                            tabs_count++;
                    }
                    if( WorldmapTabNextX && WorldmapTabsScrX > WorldmapWTab.W() * tabs_count )
                        WorldmapTabsScrX = WorldmapWTab.W() * tabs_count;
                    if( WorldmapTabNextY && WorldmapTabsScrY > WorldmapWTab.H() * tabs_count )
                        WorldmapTabsScrY = WorldmapWTab.H() * tabs_count;
                }
            }
        }
    }
/************************************************************************/
/* Inventory scroll                                                     */
/************************************************************************/
    else if( screen == CLIENT_SCREEN_INVENTORY )
    {
        if( IsCurInRect( InvWInv, InvX, InvY ) )
            ContainerWheelScroll( (int)InvCont.size(), InvWInv.H(), InvHeightItem, InvScroll, data );
        else if( IsCurInRect( InvWText, InvX, InvY ) )
        {
            if( data > 0 )
            {
                if( InvItemInfoScroll > 0 )
                    InvItemInfoScroll--;
            }
            else
            {
                if( InvItemInfoScroll < InvItemInfoMaxScroll )
                    InvItemInfoScroll++;
            }
        }
    }
/************************************************************************/
/* Dialog texts, answers                                                */
/************************************************************************/
    else if( screen == CLIENT_SCREEN_DIALOG )
    {
		if (Keyb::CtrlDwn) {

			if (IsCurInRect(DlgWText, DlgX, DlgY) || IsCurInRect(DlgAnswText, DlgX, DlgY)) {
				//	scrolled down
				if (data < 0) {
					dialogFont = fontManager.getPrev(dialogFont);
					RecalcDlgMainTextLinesRect();
					RecalcDlgMainTextLinesReal();
					RecalcDlgAnswerPositions();
				}
				//	scrolled up
				if (data > 0) {
					dialogFont = fontManager.getNext(dialogFont);
					RecalcDlgMainTextLinesRect();
					RecalcDlgMainTextLinesReal();
					RecalcDlgAnswerPositions();
				}
			}
		} else {
			if (IsCurInRect(DlgWText, DlgX, DlgY))
			{
				if (data > 0 && DlgMainTextCur > 0)
					DlgMainTextCur--;
				else if (data < 0 && DlgMainTextCur < DlgMainTextLinesReal - DlgMainTextLinesRect + 2)
					DlgMainTextCur++;
			}
			else if (IsCurInRect(DlgAnswText, DlgX, DlgY))
			{
				DlgCollectAnswers(data < 0);
			}
		}
    }
/************************************************************************/
/* Barter scroll                                                        */
/************************************************************************/
	else if (screen == CLIENT_SCREEN_BARTER)
	{
		if (Keyb::CtrlDwn) {

			if (IsCurInRect(DlgWText, DlgX, DlgY)) {
				//	scrolled down
				if (data < 0) {
					dialogFont = fontManager.getPrev(dialogFont);
					RecalcDlgMainTextLinesRect();
					RecalcDlgMainTextLinesReal();
				}
				//	scrolled up
				if (data > 0) {
					dialogFont = fontManager.getNext(dialogFont);
					RecalcDlgMainTextLinesRect();
					RecalcDlgMainTextLinesReal();
				}
			}
		}
		else {
			if (IsCurInRect(BarterWCont1, DlgX, DlgY))
				ContainerWheelScroll((int)BarterCont1.size(), BarterWCont1.H(), BarterCont1HeightItem, BarterScroll1, data);
			else if (IsCurInRect(BarterWCont2, DlgX, DlgY))
				ContainerWheelScroll((int)BarterCont2.size(), BarterWCont2.H(), BarterCont2HeightItem, BarterScroll2, data);
			else if (IsCurInRect(BarterWCont1o, DlgX, DlgY))
				ContainerWheelScroll((int)BarterCont1o.size(), BarterWCont1o.H(), BarterCont1oHeightItem, BarterScroll1o, data);
			else if (IsCurInRect(BarterWCont2o, DlgX, DlgY))
				ContainerWheelScroll((int)BarterCont2o.size(), BarterWCont2o.H(), BarterCont2oHeightItem, BarterScroll2o, data);
			else if (IsCurInRect(DlgWText, DlgX, DlgY))
			{
				if (data > 0 && DlgMainTextCur > 0)
					DlgMainTextCur--;
				else if (data < 0 && DlgMainTextCur < DlgMainTextLinesReal - DlgMainTextLinesRect)
					DlgMainTextCur++;
			}
		}
	}
/************************************************************************/
/* PickUp scroll                                                        */
/************************************************************************/
    else if( screen == CLIENT_SCREEN_PICKUP )
    {
        if( IsCurInRect( PupWCont1, PupX, PupY ) )
            ContainerWheelScroll( (int)PupCont1.size(), PupWCont1.H(), PupHeightItem1, PupScroll1, data );
        else if( IsCurInRect( PupWCont2, PupX, PupY ) )
            ContainerWheelScroll( (int)PupCont2.size(), PupWCont2.H(), PupHeightItem2, PupScroll2, data );
    }
/************************************************************************/
/* Character switch scroll                                              */
/************************************************************************/
    else if( screen == CLIENT_SCREEN_CHARACTER )
    {
        if( data > 0 )
        {
            if( IsCurInRect( ChaTSwitch, ChaX, ChaY ) && ChaSwitchScroll[ChaCurSwitch] > 0 )
                ChaSwitchScroll[ChaCurSwitch]--;
        }
        else
        {
            if( IsCurInRect( ChaTSwitch, ChaX, ChaY ) )
            {
                int               max_lines = ChaTSwitch.H() / 11;
                SwitchElementVec& text = ChaSwitchText[ChaCurSwitch];
                int&              scroll = ChaSwitchScroll[ChaCurSwitch];
                if( scroll + max_lines < (int)text.size() )
                    scroll++;
            }
        }

    }
/************************************************************************/
/* Minimap zoom                                                         */
/************************************************************************/
    else if( screen == CLIENT_SCREEN_MINIMAP )
    {
        if( IsCurInRect( LmapWMap, LmapX, LmapY ) )
        {
            if( data > 0 )
                LmapZoom++;
            else
                LmapZoom--;
            LmapZoom = CLAMP( LmapZoom, 2, 13 );
            LmapPrepareMap();
        }
    }
/************************************************************************/
/* PipBoy scroll                                                        */
/************************************************************************/
    else if( screen == CLIENT_SCREEN_PIPBOY )
    {
        if( IsCurInRect( PipWMonitor, PipX, PipY ) )
        {
            if( PipMode != PIP__AUTOMAPS_MAP )
            {
				if (Keyb::CtrlDwn) {

					//	scrolled down
					if (data < 0) {
						pipboyFont = fontManager.getPrev(pipboyFont);
					}
					//	scrolled up
					if (data > 0) {
						pipboyFont = fontManager.getNext(pipboyFont);
					}
					return;
				}
				int scroll = 1;
				if( Keyb::ShiftDwn )
                    scroll = SprMngr.GetLinesCount( 0, PipWMonitor.H(), NULL, pipboyFont);
                if( data > 0 )
                    scroll = -scroll;
                PipScroll[PipMode] += scroll;
                if( PipScroll[PipMode] < 0 )
                    PipScroll[PipMode] = 0;
                #pragma MESSAGE("Check maximums in PipBoy scrolling.")
            }
            else
            {
                float scr_x = ( (float)(PipWMonitor.CX() + PipX) - AutomapScrX ) * AutomapZoom;
                float scr_y = ( (float)(PipWMonitor.CY() + PipY) - AutomapScrY ) * AutomapZoom;
                if( data > 0 )
                    AutomapZoom -= 0.1f;
                else
                    AutomapZoom += 0.1f;
                AutomapZoom = CLAMP( AutomapZoom, 0.1f, 10.0f );
                AutomapScrX = (float)(PipWMonitor.CX() + PipX) - scr_x / AutomapZoom;
                AutomapScrY = (float)(PipWMonitor.CY() + PipY) - scr_y / AutomapZoom;
            }
        }
    }
	/************************************************************************/
	/* FixBoy scroll                                                        */
	/************************************************************************/
	else if (screen == CLIENT_SCREEN_FIXBOY)
	{
		if (IsCurInRect(FixWWin, FixX, FixY))
		{
			//	font increase/decrease
			if (Keyb::CtrlDwn) {
				//	scrolled down
				if (data < 0) {
					fixboyFont = fontManager.getPrev(fixboyFont);
					if (FixMode == FIX_MODE_LIST)
						FixGenerate(FIX_MODE_LIST);
				}
				//	scrolled up
				if (data > 0) {
					fixboyFont = fontManager.getNext(fixboyFont);
					if (FixMode == FIX_MODE_LIST)
						FixGenerate(FIX_MODE_LIST);
				}
				return;
			} else {
				if (FixMode == FIX_MODE_LIST)
				{
					if (data < 0) {
						//	scroll down
						if (FixScrollLst < (int)FixCraftLst.size() - 1)
							FixScrollLst++;
					} else {
						//	scroll up
						if (FixScrollLst > 0)
							FixScrollLst--;
					}
				}
			}
		}
	}
/************************************************************************/
/*                                                                      */
/************************************************************************/
}

bool FOClient::IsScroll()
{
    return GameOpt.ScrollMouseUp || GameOpt.ScrollMouseRight || GameOpt.ScrollMouseDown || GameOpt.ScrollMouseLeft || GameOpt.ScrollKeybUp || GameOpt.ScrollKeybRight || GameOpt.ScrollKeybDown || GameOpt.ScrollKeybLeft;
}

void FOClient::ProcessMouseScroll()
{
    if( IsLMenu() || !GameOpt.MouseScroll )
        return;

    if( GameOpt.MouseX >= MODE_WIDTH - 1 )
        GameOpt.ScrollMouseRight = true;
    else
        GameOpt.ScrollMouseRight = false;

    if( GameOpt.MouseX <= 0 )
        GameOpt.ScrollMouseLeft = true;
    else
        GameOpt.ScrollMouseLeft = false;

    if( GameOpt.MouseY >= MODE_HEIGHT - 1 )
        GameOpt.ScrollMouseDown = true;
    else
        GameOpt.ScrollMouseDown = false;

    if( GameOpt.MouseY <= 0 )
        GameOpt.ScrollMouseUp = true;
    else
        GameOpt.ScrollMouseUp = false;
}

void FOClient::ProcessKeybScroll( bool down, uint8 dik )
{
    if( down && IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) && ConsoleActive )
        return;

    switch( dik )
    {
        case DIK_LEFT:
            GameOpt.ScrollKeybLeft = down;
            break;
        case DIK_RIGHT:
            GameOpt.ScrollKeybRight = down;
            break;
        case DIK_UP:
            GameOpt.ScrollKeybUp = down;
            break;
        case DIK_DOWN:
            GameOpt.ScrollKeybDown = down;
            break;
        default:
            break;
    }
}

void FOClient::DropScroll()
{
    GameOpt.ScrollMouseUp = false;
    GameOpt.ScrollMouseRight = false;
    GameOpt.ScrollMouseDown = false;
    GameOpt.ScrollMouseLeft = false;
    GameOpt.ScrollKeybUp = false;
    GameOpt.ScrollKeybRight = false;
    GameOpt.ScrollKeybDown = false;
    GameOpt.ScrollKeybLeft = false;
}
