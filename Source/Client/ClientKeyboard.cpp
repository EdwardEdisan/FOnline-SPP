#include "Core.h"

#include "FL/Fl.H"
#include "FL/x.H"

#include "App.h"
#include "Client.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "Controls.h"
#include "LocalSession.h"
#include <regex>
#include "MsgStr.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "SoundManager.h"
#include "Timer.h"
#include "Window.h"

using namespace std;

void FOClient::ParseKeyboard()
{
    // Keep key-up paired with key-down across screen and modifier changes.
    static std::array<uint8, 256> held {};
    if( MainWindow->ConsumeFocusLoss() )
    {
        held.fill( 0 );
        Keyb::Lost();
        IfaceHold = IFACE_NONE;
        Timer::StartAccelerator( ACCELERATE_NONE );
        if( Script::PrepareContext( ClientFunctions.InputLost, _FUNC_, "Game" ) )
            Script::RunPrepared();
    }
    if( !MainWindow->Focused )
    {
        MainWindow->KeyboardEvents.clear();
        MainWindow->KeyboardEventsText.clear();
        return;
    }

    // Accelerators
    if( !IsCurMode( CURSOR_WAIT ) )
    {
        if( Timer::ProcessAccelerator( ACCELERATE_PAGE_UP ) )
            ProcessMouseWheel( 1 );
        if( Timer::ProcessAccelerator( ACCELERATE_PAGE_DOWN ) )
            ProcessMouseWheel( -1 );
    }

    // Get buffered data
    if( MainWindow->KeyboardEvents.empty() )
        return;
    IntVec events = MainWindow->KeyboardEvents;
    StrVec events_text = MainWindow->KeyboardEventsText;
    MainWindow->KeyboardEvents.clear();
    MainWindow->KeyboardEventsText.clear();

    // Process events
    for( uint i = 0; i < events.size(); i += 2 )
    {
        // Event data
        int         event = events[i];
        int         event_key = events[i + 1];
        const char* event_text = events_text[i / 2].c_str();

        // Keys codes mapping
        uint8 dikdw = 0;
        uint8 dikup = 0;
        if( event == FL_KEYDOWN )
            dikdw = Keyb::MapKey( event_key );
        else if( event == FL_KEYUP )
            dikup = Keyb::MapKey( event_key );
        if( !dikdw  && !dikup )
            continue;

        if( dikup && held[dikup] )
        {
            const auto physical = dikup;
            dikup = held[physical];
            held[physical] = 0;
        }
        if( dikdw )
        {
            const auto physical = dikdw;
            if( held[physical] && Keyb::KeyPressed[held[physical]] ) continue;
            const int screen = GetActiveScreen();
            const bool gameplay = screen == CLIENT_SCREEN_NONE || screen == CLIENT_SCREEN_CHARACTER ||
                screen == CLIENT_SCREEN_INVENTORY || screen == CLIENT_SCREEN_PIPBOY || screen == CLIENT_SCREEN_FIXBOY ||
                screen == CLIENT_SCREEN_MINIMAP || screen == CLIENT_SCREEN_PICKUP || screen == CLIENT_SCREEN_USE;
            if( gameplay && Chosen && IsConnected && !ConsoleActive && !IsVideoPlayed() &&
                (!GameOpt.DisableKeyboardEvents || LocalSession::manualPause) &&
                int( Keyb::ShiftDwn ) + int( Keyb::CtrlDwn ) + int( Keyb::AltDwn ) <= 1 )
            {
                const int layer = Keyb::ShiftDwn ? Controls::Shift : Keyb::CtrlDwn ? Controls::Ctrl :
                    Keyb::AltDwn ? Controls::Alt : Controls::Plain;
                dikdw = Controls::Current()[layer][physical];
            }
            if( Keyb::KeyPressed[dikdw] ) continue;
            held[physical] = dikdw;
        }

        // Avoid repeating
        if( dikup && !Keyb::KeyPressed[dikup] )
            continue;

        // Keyboard states, to know outside function
        Keyb::KeyPressed[dikup] = false;
        Keyb::KeyPressed[dikdw] = true;

        // Video
        if( IsVideoPlayed() )
        {
            if( IsCanStopVideo() && (dikdw == DIK_ESCAPE || dikdw == DIK_SPACE || dikdw == DIK_RETURN || dikdw == DIK_NUMPADENTER) )
            {
                NextVideo();
                return;
            }
            continue;
        }

        if( dikdw == DIK_ESCAPE && GetActiveScreen() == CLIENT_SCREEN_PIPBOY && PipMode == PIP__ALARM &&
            (LocalSession::RestState() == Rest::Running || LocalSession::RestState() == Rest::Requested) )
        {
            LocalSession::CancelRest();
            continue;
        }

        if( dikdw == DIK_SPACE && !Keyb::ShiftDwn && !Keyb::CtrlDwn && !Keyb::AltDwn &&
            !ConsoleActive && IsConnected && Chosen && GetActiveScreen() == CLIENT_SCREEN_NONE &&
            LocalSession::CanEdit() && (LocalSession::manualPause || (!IsTurnBased && !GameOpt.DisableKeyboardEvents)) )
        {
            LocalSession::manualPause = !LocalSession::manualPause;
            continue;
        }

        // Only the private session owner can request quick saves or restores.
        if( (dikdw == DIK_F5 || dikdw == DIK_F9 || dikup == DIK_F5 || dikup == DIK_F9) &&
            !Keyb::ShiftDwn && !Keyb::AltDwn && !Keyb::CtrlDwn && !GameOpt.DisableKeyboardEvents &&
            IsConnected && Chosen && !ConsoleActive && GetActiveScreen() == CLIENT_SCREEN_NONE && LocalSession::CanEdit() )
        {
            if( !dikdw || LocalSession::Applying() ) continue;
            if( dikdw == DIK_F5 )
                LocalSession::RequestWorldSave( true );
            else
            {
                static const regex quick( "Quick-[0-9]{8}-[0-9]{6}-[0-9]{3}" );
                const auto names = LocalSession::Slots();
                const auto latest = std::find_if( names.begin(), names.end(), []( const string& name ) {
                    return regex_match( name, quick );
                } );
                if( latest == names.end() )
                {
                    AddMess( MSGBOX_GAME, names.empty() ? LocalSession::message.c_str() : "No quicksave available." );
                    continue;
                }
                TryExit();
                if( GetActiveScreen() == CLIENT_SCREEN_MENU )
                {
                    LocalSession::quickLoad = *latest;
                    LocalSession::liveEditor = true;
                }
            }
            continue;
        }

        if( LocalSession::manualPause && GetActiveScreen() == CLIENT_SCREEN_NONE && dikdw && dikdw != DIK_ESCAPE )
            continue;

        // Key script event
        bool script_result = false;
        if( dikdw && Script::PrepareContext( ClientFunctions.KeyDown, _FUNC_, "Game" ) )
        {
            ScriptString* event_text_script = new ScriptString( event_text );
            Script::SetArgUChar( dikdw );
            Script::SetArgObject( event_text_script );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
            event_text_script->Release();
        }

        if( dikup && Script::PrepareContext( ClientFunctions.KeyUp, _FUNC_, "Game" ) )
        {
            ScriptString* event_text_script = new ScriptString( event_text );
            Script::SetArgUChar( dikup );
            Script::SetArgObject( event_text_script );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
            event_text_script->Release();
        }

        // Disable keyboard events
        if( script_result || GameOpt.DisableKeyboardEvents )
        {
            if( dikdw == DIK_ESCAPE && Keyb::ShiftDwn )
                GameOpt.Quit = true;
            continue;
        }

        // Control keys
        if( dikdw == DIK_RCONTROL || dikdw == DIK_LCONTROL )
            Keyb::CtrlDwn = true;
        else if( dikdw == DIK_LMENU || dikdw == DIK_RMENU )
            Keyb::AltDwn = true;
        else if( dikdw == DIK_LSHIFT || dikdw == DIK_RSHIFT )
            Keyb::ShiftDwn = true;
        if( dikup == DIK_RCONTROL || dikup == DIK_LCONTROL )
            Keyb::CtrlDwn = false;
        else if( dikup == DIK_LMENU || dikup == DIK_RMENU )
            Keyb::AltDwn = false;
        else if( dikup == DIK_LSHIFT || dikup == DIK_RSHIFT )
            Keyb::ShiftDwn = false;

        // Hotkeys
        if( !Keyb::ShiftDwn && !Keyb::AltDwn && !Keyb::CtrlDwn )
        {
            // F Buttons
            switch( dikdw )
            {
                case DIK_F1:
                    GameOpt.HelpInfo = !GameOpt.HelpInfo;
                    break;
                case DIK_F2:
                    if( SaveLogFile() )
                        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_LOG_SAVED ) );
                    else
                        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_LOG_NOT_SAVED ) );
                    break;
                case DIK_F3:
                    if( SaveScreenshot() )
                        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_SCREENSHOT_SAVED ) );
                    else
                        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_SCREENSHOT_NOT_SAVED ) );
                    break;
                case DIK_F4:
                    IntVisible = !IntVisible;
                    MessBoxGenerate();
                    break;
                case DIK_F6:
                    GameOpt.ShowPlayerNames = !GameOpt.ShowPlayerNames;
                    break;

                case DIK_F7:
                    if( GameOpt.DebugInfo )
                        GameOpt.ShowNpcNames = !GameOpt.ShowNpcNames;
                    break;

                case DIK_F8:
                    GameOpt.MouseScroll = !GameOpt.MouseScroll;
                    GameOpt.ScrollMouseRight = false;
                    GameOpt.ScrollMouseLeft = false;
                    GameOpt.ScrollMouseDown = false;
                    GameOpt.ScrollMouseUp = false;
                    break;

                case DIK_F10:
                    if( GameOpt.DebugInfo )
                        HexMngr.SwitchShowHex();
                    break;

                case DIK_F11:
                    MainWindow->ToggleBorderless();
                    SprMngr.RefreshViewPort();
                    continue;
                // Minimize
                case DIK_F12:
                    MainWindow->iconize();
                    continue;

                // Exit buttons
                case DIK_TAB:
                    if( GetActiveScreen() == CLIENT_SCREEN_MINIMAP )
                    {
                        TryExit();
                        continue;
                    }
                    break;
                // Mouse wheel emulate
                case DIK_PRIOR:
                    ProcessMouseWheel( 1 );
                    Timer::StartAccelerator( ACCELERATE_PAGE_UP );
                    break;
                case DIK_NEXT:
                    ProcessMouseWheel( -1 );
                    Timer::StartAccelerator( ACCELERATE_PAGE_DOWN );
                    break;

                case DIK_ESCAPE:
					if (ConsoleActive) {
						ConsoleActive = false;
					}
					else {
						TryExit();
					}
                    continue;
                default:
                    break;
            }

            if( !ConsoleActive )
            {
                switch( dikdw )
                {
                    case DIK_C:
                        if( GetActiveScreen() == CLIENT_SCREEN_CHARACTER )
                        {
                            TryExit();
                            continue;
                        }
                        break;
                    case DIK_P:
                        if( GetActiveScreen() == CLIENT_SCREEN_PIPBOY )
                        {
                            if( PipMode == PIP__NONE )
                                PipMode = PIP__STATUS;
                            else
                                TryExit();
                            continue;
                        }
                    case DIK_U:
                        if( GetActiveScreen() == CLIENT_SCREEN_FIXBOY )
                        {
                            TryExit();
                            continue;
                        }
                        break;
                    case DIK_I:
                        if( GetActiveScreen() == CLIENT_SCREEN_INVENTORY )
                        {
                            TryExit();
                            continue;
                        }
                        break;
					case DIK_W:
						if (GetActiveScreen() == CLIENT_SCREEN_INVENTORY || GetActiveScreen() == CLIENT_SCREEN_BARTER
							|| GetActiveScreen() == CLIENT_SCREEN_PICKUP || GetActiveScreen() == CLIENT_SCREEN_USE) {
							HexMngr.ShowItemDurability = !HexMngr.ShowItemDurability;
						} else {
							HexMngr.ItemHighlightActive = !HexMngr.ItemHighlightActive;
							HexMngr.RefreshMap();
						}
						break;
                    case DIK_LBRACKET:
                        if( IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) && GetActiveScreen() == CLIENT_SCREEN_NONE )
                        {
                            DrawLookBorders = !DrawLookBorders;
                            RebuildLookBorders = true;
                        }
                        break;
                    case DIK_RBRACKET:
                        if( IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) && GetActiveScreen() == CLIENT_SCREEN_NONE )
                        {
                            DrawShootBorders = !DrawShootBorders;
                            RebuildLookBorders = true;
                        }
                        break;
                    default:
                        break;
                }
            }
        }
        else
        {
            switch( dikdw )
            {
				case DIK_F1:
					//	We have a bug here, for some reason this gets double triggered without the Ctrl in effect,
					//	so it will also toggle normal F1 behaviour. TODO: ROTATORS PLS FIX
					if (Keyb::CtrlDwn)
						LegacyMouseCursor = !LegacyMouseCursor;
					break;
                case DIK_F5:
                    if( Keyb::ShiftDwn && !Keyb::CtrlDwn && !Keyb::AltDwn )
                    {
                        IntAddMess = !IntAddMess;
                        MessBoxGenerate();
                    }
                    break;
                case DIK_F9:
                    if( GameOpt.DebugInfo && Keyb::ShiftDwn && !Keyb::CtrlDwn && !Keyb::AltDwn )
                        HexMngr.SwitchShowTrack();
                    break;
                case DIK_F6:
                    if( GameOpt.DebugInfo && Keyb::CtrlDwn )
                        GameOpt.ShowCritId = !GameOpt.ShowCritId;
                    break;
                case DIK_F7:
                    if( GameOpt.DebugInfo && Keyb::CtrlDwn )
                        GameOpt.ShowCritId = !GameOpt.ShowCritId;
                    break;
                case DIK_F11:
                    if( GameOpt.DebugInfo && Keyb::ShiftDwn )
                        SprMngr.SaveSufaces();
                    break;

                // Num Pad
                case DIK_EQUALS:
                case DIK_ADD:
                    if( ConsoleActive )
                        break;
                    if( Keyb::CtrlDwn )
                        SndMngr.SetSoundVolume( SndMngr.GetSoundVolume() + 2 );
                    else if( Keyb::ShiftDwn )
                        SndMngr.SetMusicVolume( SndMngr.GetMusicVolume() + 2 );
                    else if( Keyb::AltDwn && GameOpt.FixedFPS < 10000 )
                        GameOpt.FixedFPS++;
                    break;
                case DIK_MINUS:
                case DIK_SUBTRACT:
                    if( ConsoleActive )
                        break;
                    if( Keyb::CtrlDwn )
                        SndMngr.SetSoundVolume( SndMngr.GetSoundVolume() - 2 );
                    else if( Keyb::ShiftDwn )
                        SndMngr.SetMusicVolume( SndMngr.GetMusicVolume() - 2 );
                    else if( Keyb::AltDwn && GameOpt.FixedFPS > -10000 )
                        GameOpt.FixedFPS--;
                    break;
                // Escape
                case DIK_ESCAPE:
                    if( Keyb::ShiftDwn )
                        GameOpt.Quit = true;
                    break;
                default:
                    break;
            }
        }

        // Wait mode
        if( IsCurMode( CURSOR_WAIT ) )
        {
            ConsoleKeyDown( dikdw, event_text );
            continue;
        }

        // Cursor steps
        if( HexMngr.IsMapLoaded() && (dikdw == DIK_RCONTROL || dikdw == DIK_LCONTROL || dikup == DIK_RCONTROL || dikup == DIK_LCONTROL) )
			//    To check if smart cursor is activated, if so, may not redraw to keep move-hex outline on clicked position.
			if (!LegacyMouseCursor && !SmartMouseLastClick)
				HexMngr.SetCursorPos( GameOpt.MouseX, GameOpt.MouseY, Keyb::CtrlDwn, true );

        // Other by screens
        // Key down
        if( dikdw )
        {
            int active = GetActiveScreen();
            if( active != CLIENT_SCREEN_NONE )
            {
                switch( active )
                {
                    case CLIENT_SCREEN_SPLIT:
                        SplitKeyDown( dikdw, event_text );
                        break;
                    case CLIENT_SCREEN_TIMER:
                        TimerKeyDown( dikdw, event_text );
                        break;
                    case CLIENT_SCREEN_CHAR_NAME:
                        ChaNameKeyDown( dikdw, event_text );
                        break;
                    case CLIENT_SCREEN_SAY:
                        SayKeyDown( dikdw, event_text );
                        break;
                    case CLIENT_SCREEN_INPUTBOX:
                        IboxKeyDown( dikdw, event_text );
                        break;
                    case CLIENT_SCREEN_DIALOG:
                        DlgKeyDown( true, dikdw, event_text );
                        ConsoleKeyDown( dikdw, event_text );
                        break;
                    case CLIENT_SCREEN_BARTER:
                        DlgKeyDown( false, dikdw, event_text );
                        ConsoleKeyDown( dikdw, event_text );
                        break;
                    default:
                        ConsoleKeyDown( dikdw, event_text );
                        break;
                }
            }
            else
            {
                switch( GetMainScreen() )
                {
                    case CLIENT_MAIN_SCREEN_LOGIN:
                        LogKeyDown( dikdw, event_text );
                        break;
                    case CLIENT_MAIN_SCREEN_CREDITS:
                        TryExit();
                        break;
                    case CLIENT_MAIN_SCREEN_GAME:
                        GameKeyDown( dikdw, event_text );
                        break;
                    case CLIENT_MAIN_SCREEN_WORLDMAP:
                        GmapKeyDown( dikdw, event_text );
                        break;
                    default:
                        break;
                }
                ConsoleKeyDown( dikdw, event_text );
            }

            ProcessKeybScroll( true, dikdw );
        }

        // Key up
        if( dikup )
        {
            if( GetActiveScreen() == CLIENT_SCREEN_INPUTBOX )
                IboxKeyUp( dikup );
            ConsoleKeyUp( dikup );
            ProcessKeybScroll( false, dikup );
            Timer::StartAccelerator( ACCELERATE_NONE );
        }
    }
}
