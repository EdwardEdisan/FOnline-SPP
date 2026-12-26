#include "Core.h"

#include "FL/Fl.H"

#include "GameOptions.h"
#include "Keyboard.h"
#include "Mapper.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "Window.h"

using namespace std;

void FOMapper::ParseKeyboard()
{
    if( MainWindow->ConsumeFocusLoss() )
    {
        Keyb::Lost();
        IntHold = INT_NONE;
        if( MapperFunctions.InputLost && Script::PrepareContext( MapperFunctions.InputLost, _FUNC_, "Mapper" ) )
            Script::RunPrepared();
    }
    if( !MainWindow->Focused )
    {
        MainWindow->KeyboardEvents.clear();
        MainWindow->KeyboardEventsText.clear();
        return;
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

        // Avoid repeating
        if( dikdw && Keyb::KeyPressed[dikdw] )
            continue;
        if( dikup && !Keyb::KeyPressed[dikup] )
            continue;

        // Keyboard states, to know outside function
        Keyb::KeyPressed[dikup] = false;
        Keyb::KeyPressed[dikdw] = true;

        // Key script event
        bool script_result = false;
        if( dikdw && MapperFunctions.KeyDown && Script::PrepareContext( MapperFunctions.KeyDown, _FUNC_, "Mapper" ) )
        {
            ScriptString* event_text_script = new ScriptString( event_text );
            Script::SetArgUChar( dikdw );
            Script::SetArgObject( event_text_script );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
            event_text_script->Release();
        }
        if( dikup && MapperFunctions.KeyUp && Script::PrepareContext( MapperFunctions.KeyUp, _FUNC_, "Mapper" ) )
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
        if( !Keyb::AltDwn && !Keyb::CtrlDwn && !Keyb::ShiftDwn )
        {
            switch( dikdw )
            {
                case DIK_F1:
                    GameOpt.ShowItem = !GameOpt.ShowItem;
                    HexMngr.RefreshMap();
                    break;
                case DIK_F2:
                    GameOpt.ShowScen = !GameOpt.ShowScen;
                    HexMngr.RefreshMap();
                    break;
                case DIK_F3:
                    GameOpt.ShowWall = !GameOpt.ShowWall;
                    HexMngr.RefreshMap();
                    break;
                case DIK_F4:
                    GameOpt.ShowCrit = !GameOpt.ShowCrit;
                    HexMngr.RefreshMap();
                    break;
                case DIK_F5:
                    GameOpt.ShowTile = !GameOpt.ShowTile;
                    HexMngr.RefreshMap();
                    break;
                case DIK_F6:
                    GameOpt.ShowFast = !GameOpt.ShowFast;
                    HexMngr.RefreshMap();
                    break;
                case DIK_F7:
                    IntVisible = !IntVisible;
                    break;
                case DIK_F8:
                    GameOpt.MouseScroll = !GameOpt.MouseScroll;
                    break;
                case DIK_F9:
                    ObjVisible = !ObjVisible;
                    break;
                case DIK_F10:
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

                case DIK_DELETE:
                    SelectDelete();
                    break;
                case DIK_ADD:
                    if( !ConsoleEdit && SelectedObj.empty() )
                    {
                        DayTime += 60;
                        ChangeGameTime();
                    }
                    break;
                case DIK_SUBTRACT:
                    if( !ConsoleEdit && SelectedObj.empty() )
                    {
                        DayTime -= 60;
                        ChangeGameTime();
                    }
                    break;
                case DIK_TAB:
                    SelectType = (SelectType == SELECT_TYPE_OLD ? SELECT_TYPE_NEW : SELECT_TYPE_OLD);
                    break;
                default:
                    break;
            }
        }

        if( Keyb::ShiftDwn )
        {
            switch( dikdw )
            {
                case DIK_F7:
                    IntFix = !IntFix;
                    break;
                case DIK_F9:
                    ObjFix = !ObjFix;
                    break;
                case DIK_F10:
                    HexMngr.SwitchShowRain();
                    break;
                case DIK_F11:
                    SprMngr.SaveSufaces();
                    break;
                case DIK_ESCAPE:
                    ExitProcess( 0 );
                    break;
                case DIK_ADD:
                    if( !ConsoleEdit && SelectedObj.empty() )
                    {
                        DayTime += 1;
                        ChangeGameTime();
                    }
                    break;
                case DIK_SUBTRACT:
                    if( !ConsoleEdit && SelectedObj.empty() )
                    {
                        DayTime -= 1;
                        ChangeGameTime();
                    }
                    break;
                case DIK_0:
                case DIK_NUMPAD0:
                    TileLayer = 0;
                    break;
                case DIK_1:
                case DIK_NUMPAD1:
                    TileLayer = 1;
                    break;
                case DIK_2:
                case DIK_NUMPAD2:
                    TileLayer = 2;
                    break;
                case DIK_3:
                case DIK_NUMPAD3:
                    TileLayer = 3;
                    break;
                case DIK_4:
                case DIK_NUMPAD4:
                    TileLayer = 4;
                    break;
                default:
                    break;
            }
        }

        if( Keyb::CtrlDwn )
        {
            switch( dikdw )
            {
                case DIK_X:
                    BufferCut();
                    break;
                case DIK_C:
                    BufferCopy();
                    break;
                case DIK_V:
                    BufferPaste( 50, 50 );
                    break;
                case DIK_A:
                    SelectAll();
                    break;
                case DIK_S:
                    GameOpt.ScrollCheck = !GameOpt.ScrollCheck;
                    break;
                case DIK_B:
                    HexMngr.MarkPassedHexes();
                    break;
                case DIK_Q:
                    GameOpt.ShowCorners = !GameOpt.ShowCorners;
                    break;
                case DIK_W:
                    GameOpt.ShowSpriteCuts = !GameOpt.ShowSpriteCuts;
                    break;
                case DIK_E:
                    GameOpt.ShowDrawOrder = !GameOpt.ShowDrawOrder;
                    break;
                case DIK_M:
                    DrawCrExtInfo++;
                    if( DrawCrExtInfo > DRAW_CR_INFO_MAX )
                        DrawCrExtInfo = 0;
                    break;
                case DIK_L:
                    SaveLogFile();
                    break;
                default:
                    break;
            }
        }


        // Key down
        if( dikdw )
        {
            ConsoleKeyDown( dikdw, event_text );

            if( !ConsoleEdit )
            {
                switch( dikdw )
                {
                    case DIK_LEFT:
                        GameOpt.ScrollKeybLeft = true;
                        break;
                    case DIK_RIGHT:
                        GameOpt.ScrollKeybRight = true;
                        break;
                    case DIK_UP:
                        GameOpt.ScrollKeybUp = true;
                        break;
                    case DIK_DOWN:
                        GameOpt.ScrollKeybDown = true;
                        break;
                    default:
                        break;
                }

                ObjKeyDown( dikdw, event_text );
            }
        }

        // Key up
        if( dikup )
        {
            ConsoleKeyUp( dikup );

            switch( dikup )
            {
                case DIK_LEFT:
                    GameOpt.ScrollKeybLeft = false;
                    break;
                case DIK_RIGHT:
                    GameOpt.ScrollKeybRight = false;
                    break;
                case DIK_UP:
                    GameOpt.ScrollKeybUp = false;
                    break;
                case DIK_DOWN:
                    GameOpt.ScrollKeybDown = false;
                    break;
                default:
                    break;
            }
        }
    }
}
