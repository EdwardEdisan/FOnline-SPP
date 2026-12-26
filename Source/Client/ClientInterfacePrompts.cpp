#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "MsgStr.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void FOClient::DlgboxDraw()
{
    // Check for end time
    if( DlgboxWait && Timer::GameTick() > DlgboxWait )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
        return;
    }

    SprMngr.DrawSprite( DlgboxWTopPicNone, DlgboxWTop[0] + DlgboxX, DlgboxWTop[1] + DlgboxY );
    SprMngr.DrawStr( Rect( DlgboxWText, DlgboxX, DlgboxY ), DlgboxText, 0, 0U, dialogFont);
    uint y_offs = DlgboxWTop.H();
    for( uint i = 0; i < DlgboxButtonsCount; i++ )
    {
        SprMngr.DrawSprite( DlgboxWMiddlePicNone, DlgboxWMiddle[0] + DlgboxX, DlgboxWMiddle[1] + DlgboxY + y_offs );
        if( IfaceHold == IFACE_DIALOG_BTN && i == DlgboxSelectedButton )
            SprMngr.DrawSprite( DlgboxBButtonPicDown, DlgboxBButton[0] + DlgboxX, DlgboxBButton[1] + DlgboxY + y_offs );
        SprMngr.DrawStr( Rect( DlgboxBButtonText, DlgboxX, DlgboxY + y_offs ), DlgboxButtonText[i].c_str(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT);
        y_offs += DlgboxWMiddle.H();
    }
    SprMngr.DrawSprite( DlgboxWBottomPicNone, DlgboxWTop[0] + DlgboxX, DlgboxWTop[1] + DlgboxY + y_offs );
}

void FOClient::DlgboxLMouseDown()
{
    IfaceHold = IFACE_NONE;

    uint y_offs = DlgboxWTop.H();
    for( uint i = 0; i < DlgboxButtonsCount; i++ )
    {
        if( IsCurInRect( DlgboxBButton, DlgboxX, DlgboxY + y_offs ) )
        {
            DlgboxSelectedButton = i;
            IfaceHold = IFACE_DIALOG_BTN;
            return;
        }
        if( IsCurInRect( DlgboxWMiddle, DlgboxX, DlgboxY + y_offs ) )
        {
            DlgboxVectX = GameOpt.MouseX - DlgboxX;
            DlgboxVectY = GameOpt.MouseY - DlgboxY;
            IfaceHold = IFACE_DIALOG_MAIN;
            return;
        }
        y_offs += DlgboxWMiddle.H();
    }

    if( IsCurInRect( DlgboxWTop, DlgboxX, DlgboxY ) || IsCurInRect( DlgboxWBottom, DlgboxX, DlgboxY + y_offs ) )
    {
        DlgboxVectX = GameOpt.MouseX - DlgboxX;
        DlgboxVectY = GameOpt.MouseY - DlgboxY;
        IfaceHold = IFACE_DIALOG_MAIN;
    }
}

void FOClient::DlgboxLMouseUp()
{
    switch( IfaceHold )
    {
        case IFACE_DIALOG_BTN:
            if( !IsCurInRect( DlgboxBButton, DlgboxX, DlgboxY + DlgboxWTop.H() + DlgboxSelectedButton * DlgboxWMiddle.H() ) )
                break;

            if( DlgboxSelectedButton == DlgboxButtonsCount - 1 )
            {
                if( DlgboxType >= DIALOGBOX_ENCOUNTER_ANY && DlgboxType <= DIALOGBOX_ENCOUNTER_TB )
                    Net_SendRuleGlobal( GM_CMD_ANSWER, UINT_MAX );
                // if(DlgboxType==DIALOGBOX_BARTER) Net_SendPlayersBarter(BARTER_END,PBarterPlayerId,true);
                DlgboxType = DIALOGBOX_NONE;
                ShowScreen( CLIENT_SCREEN_NONE );
                return;
            }

            if( DlgboxType == DIALOGBOX_FOLLOW )
            {
                Net_SendRuleGlobal( GM_CMD_FOLLOW, FollowRuleId );
            }
            else if( DlgboxType == DIALOGBOX_BARTER )
            {
                if( DlgboxSelectedButton == 0 )
                    Net_SendPlayersBarter( BARTER_ACCEPTED, PBarterPlayerId, false );
                else
                    Net_SendPlayersBarter( BARTER_ACCEPTED, PBarterPlayerId, true );
            }
            else if( DlgboxType == DIALOGBOX_ENCOUNTER_ANY )
            {
                if( DlgboxSelectedButton == 0 )
                    Net_SendRuleGlobal( GM_CMD_ANSWER, COMBAT_MODE_REAL_TIME );
                else
                    Net_SendRuleGlobal( GM_CMD_ANSWER, COMBAT_MODE_TURN_BASED );
            }
            else if( DlgboxType == DIALOGBOX_ENCOUNTER_RT )
            {
                Net_SendRuleGlobal( GM_CMD_ANSWER, COMBAT_MODE_REAL_TIME );
            }
            else if( DlgboxType == DIALOGBOX_ENCOUNTER_TB )
            {
                Net_SendRuleGlobal( GM_CMD_ANSWER, COMBAT_MODE_TURN_BASED );
            }
            else if( DlgboxType == DIALOGBOX_MANUAL )
            {
                if( ShowScreenType && ShowScreenNeedAnswer )
                    Net_SendScreenAnswer( DlgboxSelectedButton, "" );
            }
            DlgboxType = DIALOGBOX_NONE;
            ShowScreen( CLIENT_SCREEN_NONE );
            break;
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::DlgboxMouseMove()
{
    if( IfaceHold == IFACE_DIALOG_MAIN )
    {
        DlgboxX = GameOpt.MouseX - DlgboxVectX;
        DlgboxY = GameOpt.MouseY - DlgboxVectY;

        int height = DlgboxWTop.H() + DlgboxButtonsCount * DlgboxWMiddle.H() + DlgboxWBottom.H();
        if( DlgboxX < 0 )
            DlgboxX = 0;
        if( DlgboxX + DlgboxWTop[2] > MODE_WIDTH )
            DlgboxX = MODE_WIDTH - DlgboxWTop[2];
        if( DlgboxY < 0 )
            DlgboxY = 0;
        if( DlgboxY + height > MODE_HEIGHT )
            DlgboxY = MODE_HEIGHT - height;
    }
}

void FOClient::SayDraw()
{
    SprMngr.DrawSprite( SayWMainPicNone, SayWMain[0] + SayX, SayWMain[1] + SayY );
    switch( IfaceHold )
    {
        case IFACE_SAY_OK:
            SprMngr.DrawSprite( SayBOkPicDown, SayBOk[0] + SayX, SayBOk[1] + SayY );
            break;
        case IFACE_SAY_CANCEL:
            SprMngr.DrawSprite( SayBCancelPicDown, SayBCancel[0] + SayX, SayBCancel[1] + SayY );
            break;
        default:
            break;
    }

    SprMngr.DrawStr( Rect( SayWMainText, SayX, SayY ), SayTitle.c_str(), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( SayBOkText, SayX, SayY ), MsgGame->GetStr( STR_SAY_OK ), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( SayBCancelText, SayX, SayY ), MsgGame->GetStr( STR_SAY_CANCEL ), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( SayWSay, SayX, SayY ), SayText.c_str(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, 0U, dialogFont );
}

void FOClient::SayLMouseDown()
{
    IfaceHold = IFACE_NONE;
    if( !IsCurInRect( SayWMain, SayX, SayY ) )
        return;

    if( IsCurInRect( SayBOk, SayX, SayY ) )
        IfaceHold = IFACE_SAY_OK;
    else if( IsCurInRect( SayBCancel, SayX, SayY ) )
        IfaceHold = IFACE_SAY_CANCEL;

    if( IfaceHold != IFACE_NONE )
        return;
    SayVectX = GameOpt.MouseX - SayX;
    SayVectY = GameOpt.MouseY - SayY;
    IfaceHold = IFACE_SAY_MAIN;
}

void FOClient::SayLMouseUp()
{
    switch( IfaceHold )
    {
        case IFACE_SAY_OK:
            if( !IsCurInRect( SayBOk, SayX, SayY ) )
                break;
            if( SayText.empty() )
                break;
            if( ShowScreenType )
            {
                if( ShowScreenNeedAnswer )
                    Net_SendScreenAnswer( 0, SayText.c_str() );
            }
            else
            {
                if( SayType == DIALOGSAY_TEXT )
                    Net_SendSayNpc( DlgIsNpc, DlgNpcId, SayText.c_str() );
            }
            ShowScreen( CLIENT_SCREEN_NONE );
            WaitPing();
            return;
        case IFACE_SAY_CANCEL:
            if( !IsCurInRect( SayBCancel, SayX, SayY ) )
                break;
            ShowScreen( CLIENT_SCREEN_NONE );
            return;
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::SayMouseMove()
{
    if( IfaceHold == IFACE_SAY_MAIN )
    {
        SayX = GameOpt.MouseX - SayVectX;
        SayY = GameOpt.MouseY - SayVectY;

        if( SayX < 0 )
            SayX = 0;
        if( SayX + SayWMain[2] > MODE_WIDTH )
            SayX = MODE_WIDTH - SayWMain[2];
        if( SayY < 0 )
            SayY = 0;
        if( SayY + SayWMain[3] > MODE_HEIGHT )
            SayY = MODE_HEIGHT - SayWMain[3];
    }
}

void FOClient::SayKeyDown( uint8 dik, const char* dik_text )
{
    if( dik == DIK_RETURN || dik == DIK_NUMPADENTER )
    {
        if( SayText.empty() )
            return;
        if( ShowScreenType )
        {
            if( ShowScreenNeedAnswer )
                Net_SendScreenAnswer( 0, SayText.c_str() );
        }
        else
        {
            if( SayType == DIALOGSAY_TEXT )
                Net_SendSayNpc( DlgIsNpc, DlgNpcId, SayText.c_str() );
        }
        ShowScreen( CLIENT_SCREEN_NONE );
        WaitPing();
        return;
    }

    if( SayType == DIALOGSAY_TEXT )
        Keyb::GetChar( dik, dik_text, SayText, NULL, MAX_SAY_NPC_TEXT, SayOnlyNumbers ? KIF_ONLY_NUMBERS : KIF_NO_SPEC_SYMBOLS );
}

void FOClient::IboxDraw()
{
    SprMngr.DrawSprite( IboxWMainPicNone, IboxWMain[0] + IboxX, IboxWMain[1] + IboxY );

    switch( IfaceHold )
    {
        case IFACE_IBOX_DONE:
            SprMngr.DrawSprite( IboxBDonePicDown, IboxBDone[0] + IboxX, IboxBDone[1] + IboxY );
            break;
        case IFACE_IBOX_CANCEL:
            SprMngr.DrawSprite( IboxBCancelPicDown, IboxBCancel[0] + IboxX, IboxBCancel[1] + IboxY );
            break;
        default:
            break;
    }

    char* buf = (char*)Str::FormatBuf( "%s", IboxTitle.c_str() );
    if( IfaceHold == IFACE_IBOX_TITLE )
        Str::Insert( &buf[IboxTitleCur], Timer::FastTick() % 798 < 399 ? "!" : "." );
    SprMngr.DrawStr( Rect( IboxWTitle, IboxX, IboxY ), buf, FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY );
    buf = (char*)Str::FormatBuf( "%s", IboxText.c_str() );
    if( IfaceHold == IFACE_IBOX_TEXT )
        Str::Insert( &buf[IboxTextCur], Timer::FastTick() % 798 < 399 ? "." : "!" );
    SprMngr.DrawStr( Rect( IboxWText, IboxX, IboxY ), buf, 0 );

    SprMngr.DrawStr( Rect( IboxBDoneText, IboxX, IboxY ), MsgGame->GetStr( STR_INPUT_BOX_WRITE ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( IboxBCancelText, IboxX, IboxY ), MsgGame->GetStr( STR_INPUT_BOX_BACK ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
}

void FOClient::IboxLMouseDown()
{
    IfaceHold = IFACE_NONE;
    if( !IsCurInRect( IboxWMain, IboxX, IboxY ) )
        return;

    if( IsCurInRect( IboxWTitle, IboxX, IboxY ) )
        IfaceHold = IFACE_IBOX_TITLE;
    else if( IsCurInRect( IboxWText, IboxX, IboxY ) )
        IfaceHold = IFACE_IBOX_TEXT;
    else if( IsCurInRect( IboxBDone, IboxX, IboxY ) )
        IfaceHold = IFACE_IBOX_DONE;
    else if( IsCurInRect( IboxBCancel, IboxX, IboxY ) )
        IfaceHold = IFACE_IBOX_CANCEL;

    if( IfaceHold == IFACE_NONE )
    {
        IboxVectX = GameOpt.MouseX - IboxX;
        IboxVectY = GameOpt.MouseY - IboxY;
        IfaceHold = IFACE_IBOX_MAIN;
    }
}

void FOClient::IboxLMouseUp()
{
    switch( IfaceHold )
    {
        case IFACE_IBOX_DONE:
        {
            if( !IsCurInRect( IboxBDone, IboxX, IboxY ) )
                break;
            AddActionBack( CHOSEN_WRITE_HOLODISK, IboxHolodiskId );
            ShowScreen( CLIENT_SCREEN_NONE );
            break;
        }
        case IFACE_IBOX_CANCEL:
        {
            if( !IsCurInRect( IboxBCancel, IboxX, IboxY ) )
                break;
            ShowScreen( CLIENT_SCREEN_NONE );
            break;
        }
        case IFACE_IBOX_TITLE:
        case IFACE_IBOX_TEXT:
            return;
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::IboxKeyDown( uint8 dik, const char* dik_text )
{
    if( IfaceHold == IFACE_IBOX_TITLE )
        Keyb::GetChar( dik, dik_text, IboxTitle, &IboxTitleCur, USER_HOLO_MAX_TITLE_LEN, KIF_NO_SPEC_SYMBOLS );
    else if( IfaceHold == IFACE_IBOX_TEXT )
        Keyb::GetChar( dik, dik_text, IboxText, &IboxTextCur, USER_HOLO_MAX_LEN, 0 );
    else
        return;
    if( dik == DIK_PAUSE )
        return;
    IboxLastKey = dik;
    IboxLastKeyText = dik_text;
    Timer::StartAccelerator( ACCELERATE_IBOX );
}

void FOClient::IboxKeyUp( uint8 dik [[maybe_unused]] )
{
    IboxLastKey = 0;
    IboxLastKeyText = "";
}

void FOClient::IboxProcess()
{
    if( IboxLastKey && Timer::ProcessAccelerator( ACCELERATE_IBOX ) )
    {
        if( IfaceHold == IFACE_IBOX_TITLE )
            Keyb::GetChar( IboxLastKey, IboxLastKeyText.c_str(), IboxTitle, &IboxTitleCur, USER_HOLO_MAX_TITLE_LEN, KIF_NO_SPEC_SYMBOLS );
        else if( IfaceHold == IFACE_IBOX_TEXT )
            Keyb::GetChar( IboxLastKey, IboxLastKeyText.c_str(), IboxText, &IboxTextCur, USER_HOLO_MAX_LEN, 0 );
    }
}

void FOClient::IboxMouseMove()
{
    if( IfaceHold == IFACE_IBOX_MAIN )
    {
        IboxX = GameOpt.MouseX - IboxVectX;
        IboxY = GameOpt.MouseY - IboxVectY;

        if( IboxX < 0 )
            IboxX = 0;
        if( IboxX + IboxWMain[2] > MODE_WIDTH )
            IboxX = MODE_WIDTH - IboxWMain[2];
        if( IboxY < 0 )
            IboxY = 0;
        if( IboxY + IboxWMain[3] > MODE_HEIGHT )
            IboxY = MODE_HEIGHT - IboxWMain[3];
    }
}
