#include "Core.h"

#include "FL/Fl.H"
#include "FL/x.H"

#include "App.h"
#include "Client.h"
#include "GameOptions.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "Timer.h"
#include "Utils.h"
#include "Window.h"

using namespace std;

void FOClient::ParseMouse()
{
    if( !MainWindow->Focused )
    {
        MainWindow->MouseEvents.clear();
        return;
    }
    MainWindow->ReadMouse();

    // Accelerators
    if( Timer::GetAcceleratorNum() != ACCELERATE_NONE && !IsCurMode( CURSOR_WAIT ) )
    {
        int iface_hold = IfaceHold;
        if( Timer::ProcessAccelerator( ACCELERATE_MESSBOX ) )
            MessBoxLMouseDown();
        else if( Timer::ProcessAccelerator( ACCELERATE_SPLIT_UP ) )
            SplitLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_SPLIT_DOWN ) )
            SplitLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_TIMER_UP ) )
            TimerLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_TIMER_DOWN ) )
            TimerLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_USE_SCRUP ) )
            UseLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_USE_SCRDOWN ) )
            UseLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_INV_SCRUP ) )
            InvLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_INV_SCRDOWN ) )
            InvLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_PUP_SCRUP1 ) )
            PupLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_PUP_SCRDOWN1 ) )
            PupLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_PUP_SCRUP2 ) )
            PupLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_PUP_SCRDOWN2 ) )
            PupLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_CHA_SW_SCRUP ) )
            ChaLMouseUp( false );
        else if( Timer::ProcessAccelerator( ACCELERATE_CHA_SW_SCRDOWN ) )
            ChaLMouseUp( false );
        else if( Timer::ProcessAccelerator( ACCELERATE_CHA_PLUS ) )
            ChaLMouseUp( false );
        else if( Timer::ProcessAccelerator( ACCELERATE_CHA_MINUS ) )
            ChaLMouseUp( false );
        else if( Timer::ProcessAccelerator( ACCELERATE_CHA_AGE_UP ) )
            ChaAgeLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_CHA_AGE_DOWN ) )
            ChaAgeLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_BARTER_CONT1SU ) )
            DlgLMouseUp( false );
        else if( Timer::ProcessAccelerator( ACCELERATE_BARTER_CONT1SD ) )
            DlgLMouseUp( false );
        else if( Timer::ProcessAccelerator( ACCELERATE_BARTER_CONT2SU ) )
            DlgLMouseUp( false );
        else if( Timer::ProcessAccelerator( ACCELERATE_BARTER_CONT2SD ) )
            DlgLMouseUp( false );
        else if( Timer::ProcessAccelerator( ACCELERATE_BARTER_CONT1OSU ) )
            DlgLMouseUp( false );
        else if( Timer::ProcessAccelerator( ACCELERATE_BARTER_CONT1OSD ) )
            DlgLMouseUp( false );
        else if( Timer::ProcessAccelerator( ACCELERATE_BARTER_CONT2OSU ) )
            DlgLMouseUp( false );
        else if( Timer::ProcessAccelerator( ACCELERATE_BARTER_CONT2OSD ) )
            DlgLMouseUp( false );
        else if( Timer::ProcessAccelerator( ACCELERATE_PERK_SCRUP ) )
            PerkLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_PERK_SCRDOWN ) )
            PerkLMouseUp();
        else if( Timer::ProcessAccelerator( ACCELERATE_DLG_TEXT_UP ) )
            DlgLMouseUp( true );
        else if( Timer::ProcessAccelerator( ACCELERATE_DLG_TEXT_DOWN ) )
            DlgLMouseUp( true );
        IfaceHold = iface_hold;
    }

    // Mouse move
    static int old_cur_x = GameOpt.MouseX;
    static int old_cur_y = GameOpt.MouseY;
    if( old_cur_x != GameOpt.MouseX || old_cur_y != GameOpt.MouseY )
    {
        old_cur_x = GameOpt.MouseX;
        old_cur_y = GameOpt.MouseY;

		if (GetMainScreen() == CLIENT_MAIN_SCREEN_REGISTRATION) {
			ChaMouseMove(true);
		}

        if( GetActiveScreen() )
        {
            switch( GetActiveScreen() )
            {
                case CLIENT_SCREEN_SPLIT:
                    SplitMouseMove();
                    break;
                case CLIENT_SCREEN_TIMER:
                    TimerMouseMove();
                    break;
                case CLIENT_SCREEN_DIALOGBOX:
                    DlgboxMouseMove();
                    break;
                case CLIENT_SCREEN_ELEVATOR:
                    ElevatorMouseMove();
                    break;
                case CLIENT_SCREEN_SAY:
                    SayMouseMove();
                    break;
                case CLIENT_SCREEN_INPUTBOX:
                    IboxMouseMove();
                    break;
                case CLIENT_SCREEN_SKILLBOX:
                    SboxMouseMove();
                    break;
                case CLIENT_SCREEN_USE:
                    UseMouseMove();
                    break;
                case CLIENT_SCREEN_PERK:
                    PerkMouseMove();
                    break;
                case CLIENT_SCREEN_WM_TOWNVIEW:
                    TViewMouseMove();
                    break;
                case CLIENT_SCREEN_DIALOG:
                    DlgMouseMove( true );
                    break;
                case CLIENT_SCREEN_BARTER:
                    DlgMouseMove( false );
                    break;
                case CLIENT_SCREEN_INVENTORY:
                    InvMouseMove();
                    break;
                case CLIENT_SCREEN_PICKUP:
                    PupMouseMove();
                    break;
                case CLIENT_SCREEN_MINIMAP:
                    LmapMouseMove();
                    break;
                case CLIENT_SCREEN_CHARACTER:
					ChaMouseMove(false);
                    break;
                case CLIENT_SCREEN_PIPBOY:
                    PipMouseMove();
                    break;
                case CLIENT_SCREEN_FIXBOY:
                    FixMouseMove();
                    break;
                case CLIENT_SCREEN_AIM:
                    AimMouseMove();
                    break;
                default:
                    break;
            }
        }
        else
        {
            switch( GetMainScreen() )
            {
                case CLIENT_MAIN_SCREEN_WORLDMAP:
                    GmapMouseMove();
                    break;
                default:
                    break;
            }
        }

        ProcessMouseScroll();
        LMenuMouseMove();

        if( Script::PrepareContext( ClientFunctions.MouseMove, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( GameOpt.MouseX );
            Script::SetArgUInt( GameOpt.MouseY );
            Script::RunPrepared();
        }
	}

    // Get buffered data
    if( MainWindow->MouseEvents.empty() )
        return;
    IntVec events = MainWindow->MouseEvents;
    MainWindow->MouseEvents.clear();

    // Process events
    for( uint i = 0; i < events.size(); i += 3 )
    {
        int event = events[i];
        int event_button = events[i + 1];
        int event_dy = -events[i + 2];

        // Stop video
        if( IsVideoPlayed() )
        {
            if( IsCanStopVideo() && (event == FL_PUSH && (event_button == FL_LEFT_MOUSE || event_button == FL_RIGHT_MOUSE) ) )
            {
                NextVideo();
                return;
            }
            continue;
        }

        // Scripts
        bool script_result = false;
        if( event == FL_MOUSEWHEEL && Script::PrepareContext( ClientFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( event_dy > 0 ? MOUSE_CLICK_WHEEL_UP : MOUSE_CLICK_WHEEL_DOWN );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_LEFT_MOUSE && Script::PrepareContext( ClientFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_LEFT );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_LEFT_MOUSE && Script::PrepareContext( ClientFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_LEFT );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_RIGHT_MOUSE && Script::PrepareContext( ClientFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_RIGHT );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_RIGHT_MOUSE && Script::PrepareContext( ClientFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_RIGHT );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_MIDDLE_MOUSE && Script::PrepareContext( ClientFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_MIDDLE );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_MIDDLE_MOUSE && Script::PrepareContext( ClientFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_MIDDLE );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();

            // Normalize zoom
            if( !script_result && !GameOpt.DisableMouseEvents && !ConsoleActive && GameOpt.MapZooming && GameOpt.SpritesZoomMin != GameOpt.SpritesZoomMax )
            {
                int screen = GetActiveScreen();
                if( IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) && (screen == CLIENT_SCREEN_NONE || screen == CLIENT_SCREEN_WM_TOWNVIEW) )
                {
                    HexMngr.ChangeZoom( 0 );
                    RebuildLookBorders = true;
                }
            }
        }
        if( event == FL_PUSH && event_button == FL_BUTTON( 1 ) && Script::PrepareContext( ClientFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT0 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_BUTTON( 1 ) && Script::PrepareContext( ClientFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT0 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_BUTTON( 2 ) && Script::PrepareContext( ClientFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT1 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_BUTTON( 2 ) && Script::PrepareContext( ClientFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT1 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_BUTTON( 3 ) && Script::PrepareContext( ClientFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT2 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_BUTTON( 3 ) && Script::PrepareContext( ClientFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT2 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_BUTTON( 4 ) && Script::PrepareContext( ClientFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT3 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_BUTTON( 4 ) && Script::PrepareContext( ClientFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT3 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_BUTTON( 5 ) && Script::PrepareContext( ClientFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT4 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_BUTTON( 5 ) && Script::PrepareContext( ClientFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT4 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }

        if( script_result || GameOpt.DisableMouseEvents )
            continue;
        if( IsCurMode( CURSOR_WAIT ) )
            continue;

        // Wheel
        if( event == FL_MOUSEWHEEL )
        {
            ProcessMouseWheel( event_dy );
            continue;
        }

        // Left Button Down
        if( event == FL_PUSH && event_button == FL_LEFT_MOUSE )
        {
            if( GetActiveScreen() )
            {
                switch( GetActiveScreen() )
                {
                    case CLIENT_SCREEN_SPLIT:
                        SplitLMouseDown();
                        break;
                    case CLIENT_SCREEN_TIMER:
                        TimerLMouseDown();
                        break;
                    case CLIENT_SCREEN_DIALOGBOX:
                        DlgboxLMouseDown();
                        break;
                    case CLIENT_SCREEN_ELEVATOR:
                        ElevatorLMouseDown();
                        break;
                    case CLIENT_SCREEN_SAY:
                        SayLMouseDown();
                        break;
                    case CLIENT_SCREEN_CHAR_NAME:
                        ChaNameLMouseDown();
                        break;
                    case CLIENT_SCREEN_CHAR_AGE:
                        ChaAgeLMouseDown();
                        break;
                    case CLIENT_SCREEN_CHAR_SEX:
                        ChaSexLMouseDown();
                        break;
                    case CLIENT_SCREEN_WM_TOWN:
                        GmapLMouseDown();
                        break;
                    case CLIENT_SCREEN_INPUTBOX:
                        IboxLMouseDown();
                        break;
                    case CLIENT_SCREEN_SKILLBOX:
                        SboxLMouseDown();
                        break;
                    case CLIENT_SCREEN_USE:
                        UseLMouseDown();
                        break;
                    case CLIENT_SCREEN_PERK:
                        PerkLMouseDown();
                        break;
                    case CLIENT_SCREEN_WM_TOWNVIEW:
                        TViewLMouseDown();
                        break;
                    case CLIENT_SCREEN_INVENTORY:
                        InvLMouseDown();
                        break;
                    case CLIENT_SCREEN_PICKUP:
                        PupLMouseDown();
                        break;
                    case CLIENT_SCREEN_DIALOG:
                        DlgLMouseDown( true );
                        break;
                    case CLIENT_SCREEN_BARTER:
                        DlgLMouseDown( false );
                        break;
                    case CLIENT_SCREEN_MINIMAP:
                        LmapLMouseDown();
                        break;
                    case CLIENT_SCREEN_MENU:
                        MoptLMouseDown();
                        break;
                    case CLIENT_SCREEN_CHARACTER:
                        ChaLMouseDown( false );
                        break;
                    case CLIENT_SCREEN_PIPBOY:
                        PipLMouseDown();
                        break;
                    case CLIENT_SCREEN_FIXBOY:
                        FixLMouseDown();
                        break;
                    case CLIENT_SCREEN_AIM:
                        AimLMouseDown();
                        break;
                    default:
                        break;
                }
            }
            else
            {
                switch( GetMainScreen() )
                {
                    case CLIENT_MAIN_SCREEN_GAME:
                        if( IntLMouseDown() == IFACE_NONE )
                            GameLMouseDown();
                        break;
                    case CLIENT_MAIN_SCREEN_WORLDMAP:
                        GmapLMouseDown();
                        break;
                    case CLIENT_MAIN_SCREEN_LOGIN:
                        LogLMouseDown();
                        break;
                    case CLIENT_MAIN_SCREEN_REGISTRATION:
                        ChaLMouseDown( true );
                        break;
                    case CLIENT_MAIN_SCREEN_CREDITS:
                        TryExit();
                        break;
                    default:
                        break;
                }
            }

			if (IsCurInRect(IntWMessTabs)) {
				MessBoxTabLMouseDown();
			}
			if( MessBoxLMouseDown() )
                Timer::StartAccelerator( ACCELERATE_MESSBOX );
            continue;
        }

        // Left Button Up
        if( event == FL_RELEASE && event_button == FL_LEFT_MOUSE )
        {
            if( GetActiveScreen() )
            {
                switch( GetActiveScreen() )
                {
                    case CLIENT_SCREEN_SPLIT:
                        SplitLMouseUp();
                        break;
                    case CLIENT_SCREEN_TIMER:
                        TimerLMouseUp();
                        break;
                    case CLIENT_SCREEN_DIALOGBOX:
                        DlgboxLMouseUp();
                        break;
                    case CLIENT_SCREEN_ELEVATOR:
                        ElevatorLMouseUp();
                        break;
                    case CLIENT_SCREEN_SAY:
                        SayLMouseUp();
                        break;
                    case CLIENT_SCREEN_CHAR_AGE:
                        ChaAgeLMouseUp();
                        break;
                    case CLIENT_SCREEN_CHAR_SEX:
                        ChaSexLMouseUp();
                        break;
                    case CLIENT_SCREEN_WM_TOWN:
                        GmapLMouseUp();
                        break;
                    case CLIENT_SCREEN_INPUTBOX:
                        IboxLMouseUp();
                        break;
                    case CLIENT_SCREEN_SKILLBOX:
                        SboxLMouseUp();
                        break;
                    case CLIENT_SCREEN_USE:
                        UseLMouseUp();
                        break;
                    case CLIENT_SCREEN_PERK:
                        PerkLMouseUp();
                        break;
                    case CLIENT_SCREEN_WM_TOWNVIEW:
                        TViewLMouseUp();
                        break;
                    case CLIENT_SCREEN_INVENTORY:
                        InvLMouseUp();
                        break;
                    case CLIENT_SCREEN_PICKUP:
                        PupLMouseUp();
                        break;
                    case CLIENT_SCREEN_DIALOG:
                        DlgLMouseUp( true );
                        break;
                    case CLIENT_SCREEN_BARTER:
                        DlgLMouseUp( false );
                        break;
                    case CLIENT_SCREEN_MINIMAP:
                        LmapLMouseUp();
                        break;
                    case CLIENT_SCREEN_MENU:
                        MoptLMouseUp();
                        break;
                    case CLIENT_SCREEN_CHARACTER:
                        ChaLMouseUp( false );
                        break;
                    case CLIENT_SCREEN_PIPBOY:
                        PipLMouseUp();
                        break;
                    case CLIENT_SCREEN_FIXBOY:
                        FixLMouseUp();
                        break;
                    case CLIENT_SCREEN_AIM:
                        AimLMouseUp();
                        break;
                    default:
                        break;
                }
            }
            else
            {
                switch( GetMainScreen() )
                {
                    case CLIENT_MAIN_SCREEN_GAME:
                        (IfaceHold == IFACE_NONE) ? GameLMouseUp() : IntLMouseUp();
                        break;
                    case CLIENT_MAIN_SCREEN_WORLDMAP:
                        GmapLMouseUp();
                        break;
                    case CLIENT_MAIN_SCREEN_LOGIN:
                        LogLMouseUp();
                        break;
                    case CLIENT_MAIN_SCREEN_REGISTRATION:
                        ChaLMouseUp( true );
                        break;
                    default:
                        break;
                }
            }

            LMenuMouseUp();
            Timer::StartAccelerator( ACCELERATE_NONE );
            continue;
        }

        // Right Button Down
        if( event == FL_PUSH && event_button == FL_RIGHT_MOUSE )
        {
            if( GetActiveScreen() )
            {
                switch( GetActiveScreen() )
                {
                    case CLIENT_SCREEN_USE:
                        UseRMouseDown();
                        break;
                    case CLIENT_SCREEN_INVENTORY:
                        InvRMouseDown();
                        break;
                    case CLIENT_SCREEN_DIALOG:
                        DlgRMouseDown( true );
                        break;
                    case CLIENT_SCREEN_BARTER:
                        DlgRMouseDown( false );
                        break;
                    case CLIENT_SCREEN_PICKUP:
                        PupRMouseDown();
                        break;
					case CLIENT_SCREEN_CHARACTER:
						ChaRMouseDown(false);
						break;
					case CLIENT_SCREEN_PIPBOY:
                        PipRMouseDown();
                        break;
					case CLIENT_SCREEN_FIXBOY:
						FixRMouseDown();
						break;
                    default:
                        break;
                }
            }
            else
            {
                switch( GetMainScreen() )
                {
                    case CLIENT_MAIN_SCREEN_GAME:
                        IntRMouseDown();
                        GameRMouseDown();
                        break;
                    case CLIENT_MAIN_SCREEN_WORLDMAP:
                        GmapRMouseDown();
                        break;
					case CLIENT_MAIN_SCREEN_REGISTRATION:
						ChaRMouseDown(true);
						break;
                    default:
                        break;
                }
            }
            continue;
        }

        // Right Button Up
        if( event == FL_RELEASE && event_button == FL_RIGHT_MOUSE )
        {
			if (GetActiveScreen())
			{
				switch (GetActiveScreen())
				{
                    case CLIENT_SCREEN_CHARACTER:
                        ChaRMouseUp( false );
                        break;
					case CLIENT_SCREEN_FIXBOY:
						FixRMouseUp();
						break;
					default:
						break;
				}
			} else {
                switch( GetMainScreen() )
                {
                    case CLIENT_MAIN_SCREEN_GAME:
                        GameRMouseUp();
                        break;
                    case CLIENT_MAIN_SCREEN_WORLDMAP:
                        GmapRMouseUp();
                        break;
                    default:
                        break;
                }
            }
            continue;
        }
    }
}

bool FOClient::IsCurInRect( const Rect& rect, int ax, int ay )
{
    return !rect.IsZero() && (GameOpt.MouseX >= rect.L + ax && GameOpt.MouseY >= rect.T + ay && GameOpt.MouseX <= rect.R + ax && GameOpt.MouseY <= rect.B + ay);
}

bool FOClient::IsCurInRect( const Rect& rect )
{
    return !rect.IsZero() && (GameOpt.MouseX >= rect.L && GameOpt.MouseY >= rect.T && GameOpt.MouseX <= rect.R && GameOpt.MouseY <= rect.B);
}

bool FOClient::IsCurInRectNoTransp( uint spr_id, Rect& rect, int ax, int ay )
{
    return IsCurInRect( rect, ax, ay ) && SprMngr.IsPixNoTransp( spr_id, GameOpt.MouseX - rect.L - ax, GameOpt.MouseY - rect.T - ay, false );
}

bool FOClient::IsCurInInterface()
{
    if( IntVisible && IsCurInRectNoTransp( IntMainPic->GetCurSprId(), IntWMain, 0, 0 ) )
        return true;
    if( IntVisible && IntAddMess && IsCurInRectNoTransp( IntPWAddMess->GetCurSprId(), IntWAddMess, 0, 0 ) )
        return true;
    // if( ConsoleActive && IsCurInRectNoTransp( ConsolePic, Main, 0, 0 ) ) // Todo: need check console?
    return false;
}

bool FOClient::GetCurHex( uint16& hx, uint16& hy, bool ignore_interface )
{
    hx = hy = 0;
    if( !ignore_interface && IsCurInInterface() )
        return false;
    return HexMngr.GetHexPixel( GameOpt.MouseX, GameOpt.MouseY, hx, hy );
}
