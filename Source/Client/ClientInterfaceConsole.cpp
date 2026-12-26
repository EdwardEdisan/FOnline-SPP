#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "SoundManager.h"
#include "Timer.h"
#include "Utils.h"
#include "Version.h"

using namespace std;

bool FOClient::ConsoleActive;

void FOClient::ConsoleDraw()
{
    bool is_game_screen = (IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) || IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ) );

    // Pause indicator
    if( Timer::IsGamePaused() && is_game_screen && !IsScreenPresent( CLIENT_SCREEN_MENU ) )
        SprMngr.DrawStr( Rect( 0, 20, MODE_WIDTH, MODE_HEIGHT ), MsgGame->GetStr( STR_GAME_PAUSED ), FONT_FLAG_CENTERX, COLOR_TEXT_DRED, FONT_TYPE_BIG );

    // Console
    if( ConsoleActive && is_game_screen )
    {
        if( IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) )
            SprMngr.DrawSprite( ConsolePic, IntX + ConsolePicX, (IntVisible ? (IntAddMess ? IntWAddMess[1] : IntY) : MODE_HEIGHT) + ConsolePicY );

        Rect rect( IntX + ConsoleTextX, (IntVisible ? (IntAddMess ? IntWAddMess[1] : IntY) : MODE_HEIGHT) + ConsoleTextY, MODE_WIDTH, MODE_HEIGHT );
        if( IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ) )
            rect = WorldmapWPanel;

        char* buf = (char*)Str::FormatBuf( "%s", ConsoleStr.c_str() );
        Str::Insert( &buf[ConsoleCur], Timer::FastTick() % 800 < 400 ? "!" : "." );
        SprMngr.DrawStr( rect, buf, FONT_FLAG_NOBREAK, 0U, messboxFont);
    }

    // Help info
    if( GameOpt.HelpInfo )
    {
        if( !Chosen )
            return;

        // SprMngr.DrawSprite(ResMngr.GetIfaceSprId(297),0,0);

        if( GameOpt.DebugInfo )
        {
            uint16 hx, hy;
            GetCurHex( hx, hy, false );
            PointF p = Animation3d::Convert2dTo3d( GameOpt.MouseX, GameOpt.MouseY );
            SprMngr.DrawStr( Rect( 250, 5, 450, 300 ), Str::FormatBuf(
                                 "cr_hx<%u>, cr_hy<%u>,\nhx<%u>, hy<%u>,\ncur_x<%d>, cur_y<%d>\nCond<%u>\nox<%d>, oy<%d>\nFarDir<%d>\n3dXY<%f,%f>",
                                 Chosen->HexX, Chosen->HexY, hx, hy, GameOpt.MouseX, GameOpt.MouseY, Chosen->Cond, GameOpt.ScrOx, GameOpt.ScrOy,
                                 GetFarDir( Chosen->HexX, Chosen->HexY, hx, hy ), p.X, p.Y
                                 ), FONT_FLAG_CENTERX, COLOR_XRGB( 255, 240, 0 ), messboxFont );

            SprMngr.DrawStr( Rect( 450, 5, 650, 300 ), Str::FormatBuf(
                                 "Anim info: cur_id %d, cur_ox %d, cur_oy %d\nFileld offset: x<%d>, y<%d>",
                                 Chosen->SprId, Chosen->SprOx, Chosen->SprOy, HexMngr.GetField( hx, hy ).ScrX, HexMngr.GetField( hx, hy ).ScrY
                                 ), FONT_FLAG_CENTERX, COLOR_XRGB( 255, 240, 0 ), messboxFont);

            SprMngr.DrawStr( Rect( 650, 5, 800, 300 ), Str::FormatBuf(
                                 "Time:%02d:%02d %02d:%02d:%04d x%02d\nFixedFPS:%d\nSound:%d\nMusic:%d",
                                 GameOpt.Hour, GameOpt.Minute, GameOpt.Day, GameOpt.Month, GameOpt.Year, GameOpt.TimeMultiplier,
                                 GameOpt.FixedFPS, SndMngr.GetSoundVolume(), SndMngr.GetMusicVolume()
                                 ), FONT_FLAG_CENTERX, COLOR_XRGB( 255, 240, 0 ), messboxFont);
        }

        SprMngr.DrawStr( Rect( 10, 10, MODE_WIDTH, MODE_HEIGHT ), Str::FormatBuf(
                     "|0xFFBBBBBB FOClassic\n"
                             "by Gamers for Gamers\n"
                             "version %u\n\n"
                             "Traffic, bytes:\n"
                             "Send: %u\n"
                             "Receive: %u\n"
                             "Sum: %u\n"
                             // "Receive Real: %u\n"
                             "\n"
                             "FPS: %d (%d%s)\n"
                             "Ping: %d\n"
                             "\n"
                             // "sleep: %d\n"
                             "Sound: %d\n"
                             "Music: %d\n",
                             FOCLASSIC_VERSION,
                             BytesSend, BytesReceive, BytesReceive + BytesSend, /*BytesRealReceive,*/
                             GameOpt.FPS, !GameOpt.VSync ? abs( GameOpt.FixedFPS ) : 0, !GameOpt.VSync && GameOpt.FixedFPS < 0 ? ", sleep" : "",
                             GameOpt.Ping, SndMngr.GetSoundVolume(), SndMngr.GetMusicVolume()
                             ), 0, COLOR_XRGB( 255, 248, 0 ), FONT_TYPE_BIG );

        SprMngr.DrawStr( Rect( 0, 0, MODE_WIDTH, MODE_HEIGHT ), MsgGame->GetStr( STR_GAME_HELP ), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_WHITE, FONT_TYPE_DEFAULT );
    }
}

void FOClient::ConsoleKeyDown( uint8 dik, const char* dik_text )
{
    if( !IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) && !IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ) )
        return;

    if( dik == DIK_RETURN || dik == DIK_NUMPADENTER )
    {
        if( !ConsoleActive )
        {
            ConsoleActive = true;
            ConsoleStr = "";
            ConsoleCur = 0;
            ConsoleHistoryCur = (int)ConsoleHistory.size();
            return;
        }

        if( ConsoleStr.empty() )
        {
            ConsoleActive = false;
            return;
        }

        ConsoleHistory.push_back( ConsoleStr );
        for( uint i = 0; i < ConsoleHistory.size() - 1; i++ )
        {
            if( ConsoleHistory[i] == ConsoleHistory[ConsoleHistory.size() - 1] )
            {
                ConsoleHistory.erase( ConsoleHistory.begin() + i );
                i = UINT_MAX;
            }
        }
        ConsoleHistoryCur = (int)ConsoleHistory.size();

        if( Keyb::CtrlDwn )
            Net_SendText( ConsoleStr.c_str(), SAY_SHOUT );
        else if( Keyb::AltDwn )
            Net_SendText( ConsoleStr.c_str(), SAY_WHISP );
        else if( Keyb::ShiftDwn )
            Net_SendText( ConsoleStr.c_str(), SAY_RADIO );
        else
            Net_SendText( ConsoleStr.c_str(), SAY_NORM );

        ConsoleStr = "";
        ConsoleCur = 0;
    }

    if( !ConsoleActive )
        return;

    switch( dik )
    {
        case DIK_UP:
            if( ConsoleHistoryCur - 1 < 0 )
                return;
            ConsoleHistoryCur--;
            ConsoleStr = ConsoleHistory[ConsoleHistoryCur];
            ConsoleCur = (uint)ConsoleStr.length();
            return;
        case DIK_DOWN:
            if( ConsoleHistoryCur + 1 >= (int)ConsoleHistory.size() )
            {
                ConsoleHistoryCur = (int)ConsoleHistory.size();
                ConsoleStr = "";
                ConsoleCur = 0;
                return;
            }
            ConsoleHistoryCur++;
            ConsoleStr = ConsoleHistory[ConsoleHistoryCur];
            ConsoleCur = (uint)ConsoleStr.length();
            return;
        default:
            Keyb::GetChar( dik, dik_text, ConsoleStr, &ConsoleCur, MAX_CHAT_MESSAGE, KIF_NO_SPEC_SYMBOLS );
            if( dik == DIK_PAUSE )
                break;
            ConsoleLastKey = dik;
            ConsoleLastKeyText = dik_text;
            Timer::StartAccelerator( ACCELERATE_CONSOLE );
            return;
    }
}

void FOClient::ConsoleKeyUp( uint8 key [[maybe_unused]] )
{
    ConsoleLastKey = 0;
}

void FOClient::ConsoleProcess()
{
    if( ConsoleLastKey && Timer::ProcessAccelerator( ACCELERATE_CONSOLE ) )
        Keyb::GetChar( ConsoleLastKey, ConsoleLastKeyText.c_str(), ConsoleStr, &ConsoleCur, MAX_CHAT_MESSAGE, KIF_NO_SPEC_SYMBOLS );
}
