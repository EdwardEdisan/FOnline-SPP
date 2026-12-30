#include "Core.h"

#include "Client.h"
#include "LocalSession.h"
#include "Crypt.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "Log.h"
#include "MsgStr.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void FOClient::LogDraw()
{
    SprMngr.DrawSprite( LogPMain, LogX, LogY );

    if( IfaceHold == IFACE_LOG_PLAY )
        SprMngr.DrawSprite( LogPBLogin, LogBOk[0], LogBOk[1] );
    if( IfaceHold == IFACE_LOG_REG )
        SprMngr.DrawSprite( LogPBReg, LogBReg[0], LogBReg[1] );
    if( IfaceHold == IFACE_LOG_OPTIONS )
        SprMngr.DrawSprite( LogPBOptions, LogBOptions[0], LogBOptions[1] );
    if( IfaceHold == IFACE_LOG_CREDITS )
        SprMngr.DrawSprite( LogPBCredits, LogBCredits[0], LogBCredits[1] );
    if( IfaceHold == IFACE_LOG_EXIT )
        SprMngr.DrawSprite( LogPBExit, LogBExit[0], LogBExit[1] );

    SprMngr.DrawStr( LogBOkText, MsgGame->GetStr( STR_LOGIN_PLAY ), FONT_FLAG_CENTERY | FONT_FLAG_NOBREAK, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( LogBRegText, MsgGame->GetStr( STR_LOGIN_REGISTRATION ), FONT_FLAG_CENTERY | FONT_FLAG_NOBREAK, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( LogBOptionsText, MsgGame->GetStr( STR_LOGIN_OPTIONS ), FONT_FLAG_CENTERY | FONT_FLAG_NOBREAK, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( LogBCreditsText, MsgGame->GetStr( STR_LOGIN_CREDITS ), FONT_FLAG_CENTERY | FONT_FLAG_NOBREAK, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( LogBExitText, MsgGame->GetStr( STR_LOGIN_EXIT ), FONT_FLAG_CENTERY | FONT_FLAG_NOBREAK, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( LogWVersion, MsgGame->GetStr( STR_VERSION_INFO ), FONT_FLAG_CENTERY, COLOR_TEXT_WHITE, loginFont);

    {
        SprMngr.DrawStr( LogWName, GameOpt.Name.c_str(), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY | FONT_FLAG_NOBREAK, LogFocus == IFACE_LOG_NAME ? COLOR_TEXT_LGREEN : COLOR_TEXT_DGREEN, loginFont);

        if( Keyb::CtrlDwn || !GameOpt.HidePassword )
        {
            SprMngr.DrawStr( LogWPass, Password.c_str(), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY | FONT_FLAG_NOBREAK, LogFocus == IFACE_LOG_PASS ? COLOR_TEXT_LGREEN : COLOR_TEXT_DGREEN, loginFont);
        }
        else
        {
            char mask[UTF8_BUF_SIZE( MAX_NAME )];
            uint pass_len = (uint)Str::LengthUTF8( Password.c_str() );
            for( uint i = 0, j = min( (uint)MAX_NAME, pass_len ); i < j; i++ )
                mask[i] = '#';
            mask[min( (uint)MAX_NAME, pass_len )] = '\0';
            SprMngr.DrawStr( LogWPass, mask, FONT_FLAG_CENTERX | FONT_FLAG_CENTERY | FONT_FLAG_NOBREAK, LogFocus == IFACE_LOG_PASS ? COLOR_TEXT_LGREEN : COLOR_TEXT_DGREEN, loginFont);
        }
    }
}

void FOClient::LogKeyDown( uint8 dik, const char* dik_text )
{
    if( dik == DIK_ESCAPE && (LocalSession::enabled || LocalSession::guest) )
    {
        TryExit();
        return;
    }
    if( dik == DIK_RETURN || dik == DIK_NUMPADENTER )
    {
        LogTryConnect();
        return;
    }

    if( dik == DIK_TAB )
    {
        if( LogFocus == IFACE_LOG_NAME )
            LogFocus = IFACE_LOG_PASS;
        else if( LogFocus == IFACE_LOG_PASS )
            LogFocus = IFACE_LOG_NAME;
        return;
    }

    if( LogFocus == IFACE_LOG_NAME )
    {
        string tmp_str = GameOpt.Name.c_std_str();
        Keyb::GetChar( dik, dik_text, tmp_str, NULL, min( GameOpt.MaxNameLength, (uint)MAX_NAME ), KIF_NO_SPEC_SYMBOLS );
        GameOpt.Name = tmp_str;
    }
    else if( LogFocus == IFACE_LOG_PASS )
    {
        Keyb::GetChar( dik, dik_text, Password, NULL, min( GameOpt.MaxNameLength, (uint)MAX_NAME ), KIF_NO_SPEC_SYMBOLS );
    }
}

void FOClient::LogLMouseDown()
{
    IfaceHold = IFACE_NONE;
    LogFocus = IFACE_NONE;

    if( IsCurInRect( LogWName ) )
        IfaceHold = (LogFocus = IFACE_LOG_NAME);
    else if( IsCurInRect( LogWPass ) )
        IfaceHold = (LogFocus = IFACE_LOG_PASS);
    else if( IsCurInRect( LogBOk ) )
        IfaceHold = IFACE_LOG_PLAY;
    else if( IsCurInRect( LogBReg ) )
        IfaceHold = IFACE_LOG_REG;
    else if( IsCurInRect( LogBOptions ) )
        IfaceHold = IFACE_LOG_OPTIONS;
    else if( IsCurInRect( LogBCredits ) )
        IfaceHold = IFACE_LOG_CREDITS;
    else if( IsCurInRect( LogBExit ) )
        IfaceHold = IFACE_LOG_EXIT;
}

void FOClient::LogLMouseUp()
{
    if( IfaceHold == IFACE_LOG_PLAY && IsCurInRect( LogBOk ) )
    {
        LogTryConnect();
    }
    else if( IfaceHold == IFACE_LOG_REG && IsCurInRect( LogBReg ) )
    {
        ShowMainScreen( CLIENT_MAIN_SCREEN_REGISTRATION );
    }
    else if( IfaceHold == IFACE_LOG_OPTIONS && IsCurInRect( LogBOptions ) )
    {
        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_OPTIONS_NOT_AVIABLE ) );
    }
    else if( IfaceHold == IFACE_LOG_CREDITS && IsCurInRect( LogBCredits ) )
    {
        ShowMainScreen( CLIENT_MAIN_SCREEN_CREDITS );
    }
    else if( IfaceHold == IFACE_LOG_EXIT && IsCurInRect( LogBExit ) )
    {
        TryExit();
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::LogTryConnect()
{
    {
        string tmp_str = GameOpt.Name.c_std_str();
        while( !tmp_str.empty() && tmp_str[0] == ' ' )
            tmp_str.erase( 0, 1 );
        while( !tmp_str.empty() && tmp_str[tmp_str.length() - 1] == ' ' )
            tmp_str.erase( tmp_str.length() - 1, 1 );
        GameOpt.Name = tmp_str;

        uint name_len_utf8 = Str::LengthUTF8( GameOpt.Name.c_str() );
        if( name_len_utf8 < MIN_NAME || name_len_utf8 < GameOpt.MinNameLength ||
            name_len_utf8 > MAX_NAME || name_len_utf8 > GameOpt.MaxNameLength )
        {
            AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_WRONG_LOGIN ) );
            return;
        }

        if( !Str::IsValidUTF8( GameOpt.Name.c_str() ) || Str::Substring( GameOpt.Name.c_str(), "*" ) )
        {
            AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_NAME_WRONG_CHARS ) );
            return;
        }

        uint pass_len_utf8 = Str::LengthUTF8( Password.c_str() );
        if( pass_len_utf8 < MIN_NAME || pass_len_utf8 < GameOpt.MinNameLength ||
            pass_len_utf8 > MAX_NAME || pass_len_utf8 > GameOpt.MaxNameLength )
        {
            AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_WRONG_PASS ) );
            return;
        }

        if( !Str::IsValidUTF8( Password.c_str() ) || Str::Substring( Password.c_str(), "*" ) )
        {
            AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_PASS_WRONG_CHARS ) );
            return;
        }

        // Save login and password
        Crypt.SetCache( "__name", (uint8*)GameOpt.Name.c_str(), (uint)GameOpt.Name.length() + 1 );
        Crypt.SetCache( "__pass", (uint8*)Password.c_str(), (uint)Password.length() + 1 );

        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_CONNECTION ) );
    }

    // Connect to server
    InitNetReason = INIT_NET_REASON_LOGIN;
    SAFEDEL( RegNewCr );
    ScreenEffects.clear();
}

void FOClient::MoptDraw()
{
    SprMngr.DrawSprite( MoptMainPic, MoptMain[0], MoptMain[1] );

    if( IfaceHold == IFACE_MOPT_OPTIONS )
        SprMngr.DrawSprite( MoptOptionsPicDown, MoptOptions[0], MoptOptions[1] );
    else if( IfaceHold == IFACE_MOPT_EXIT )
        SprMngr.DrawSprite( MoptExitPicDown, MoptExit[0], MoptExit[1] );
    else if( IfaceHold == IFACE_MOPT_RESUME )
        SprMngr.DrawSprite( MoptResumePicDown, MoptResume[0], MoptResume[1] );
    SprMngr.DrawStr( Rect( MoptOptions, 0, IfaceHold == IFACE_MOPT_OPTIONS ? -1 : 0 ), LocalSession::CanEdit() ? "Sandbox" : MsgGame->GetStr( STR_MENUOPT_OPTIONS ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( MoptResume, 0, IfaceHold == IFACE_MOPT_RESUME ? -1 : 0 ), MsgGame->GetStr( STR_MENUOPT_RESUME ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( MoptExit, 0, IfaceHold == IFACE_MOPT_EXIT ? -1 : 0 ), MsgGame->GetStr( STR_MENUOPT_EXIT ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
}

void FOClient::MoptLMouseDown()
{
    IfaceHold = IFACE_NONE;

    if( IsCurInRect( MoptOptions, 0, 0 ) )
        IfaceHold = IFACE_MOPT_OPTIONS;
    else if( IsCurInRect( MoptExit, 0, 0 ) )
        IfaceHold = IFACE_MOPT_EXIT;
    else if( IsCurInRect( MoptResume, 0, 0 ) )
        IfaceHold = IFACE_MOPT_RESUME;
}

void FOClient::MoptLMouseUp()
{
    if( IfaceHold == IFACE_MOPT_OPTIONS && IsCurInRect( MoptOptions, 0, 0 ) )
    {
        if( LocalSession::CanEdit() )
        {
            LocalSession::message.clear();
            LocalSession::liveEditor = true;
            Keyb::Lost();
        }
        else
            AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_OPTIONS_NOT_AVIABLE ) );
    }
	else if (IfaceHold == IFACE_MOPT_EXIT && IsCurInRect(MoptExit, 0, 0)) {
        if( LocalSession::RequestHostExit() )
        {
            IfaceHold = IFACE_NONE;
            return;
        }
        WriteLog("DC: FOClient::MoptLMouseUp()");
		NetDisconnect();
        if( LocalSession::enabled )
            LocalSession::Stop();
        else if( LocalSession::guest )
            GameOpt.Quit = true;
	}
    else if( IfaceHold == IFACE_MOPT_RESUME && IsCurInRect( MoptResume, 0, 0 ) )
        ShowScreen( CLIENT_SCREEN_NONE );

    IfaceHold = IFACE_NONE;
}

// ==============================================================================================================================
// ******************************************************************************************************************************
// ==============================================================================================================================

void FOClient::CreditsDraw()
{
    SprMngr.DrawStr( Rect( 0, CreditsYPos, MODE_WIDTH, MODE_HEIGHT + 50 ),
                     MsgGame->GetStr( CreaditsExt ? STR_GAME_CREDITS_EXT : STR_GAME_CREDITS ), FONT_FLAG_CENTERX, COLOR_TEXT, FONT_TYPE_BIG );

    if( Timer::FastTick() >= CreditsNextTick )
    {
        CreditsYPos--;
        uint wait = MsgGame->GetInt( STR_GAME_CREDITS_SPEED );
        wait = CLAMP( wait, 10, 1000 );
        CreditsNextTick = Timer::FastTick() + wait;
    }
}

void FOClient::WaitDraw()
{
    SprMngr.DrawSpriteSize( WaitPic, 0, 0, (float)MODE_WIDTH, (float)MODE_HEIGHT, true, true );
    SprMngr.Flush();
}
