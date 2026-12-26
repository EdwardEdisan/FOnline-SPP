#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "ResourceManager.h"
#include "Script.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void FOClient::ElevatorDraw()
{
    if( ElevatorMainPic )
        SprMngr.DrawSprite( ElevatorMainPic, ElevatorMain[0] + ElevatorX, ElevatorMain[1] + ElevatorY );
    if( ElevatorExtPic )
        SprMngr.DrawSprite( ElevatorExtPic, ElevatorExt[0] + ElevatorX, ElevatorExt[1] + ElevatorY );
    if( ElevatorIndicatorAnim )
        SprMngr.DrawSprite( AnimGetCurSpr( ElevatorIndicatorAnim ), ElevatorIndicator[0] + ElevatorX, ElevatorIndicator[1] + ElevatorY );

    if( IfaceHold == IFACE_ELEVATOR_BTN || ElevatorAnswerDone )
    {
        for( uint i = 0; i < ElevatorButtonsCount; i++ )
        {
            Rect& r = ElevatorButtons[i];
            if( i == (uint)ElevatorSelectedButton && ElevatorButtonPicDown )
                SprMngr.DrawSprite( ElevatorButtonPicDown, r[0] + ElevatorX, r[1] + ElevatorY );
        }
    }
}

void FOClient::ElevatorLMouseDown()
{
    IfaceHold = IFACE_NONE;

    if( !ElevatorAnswerDone && (ElevatorSelectedButton = ElevatorGetCurButton() ) != -1 )
    {
        IfaceHold = IFACE_ELEVATOR_BTN;
    }
    else if( IsCurInRect( ElevatorMain, ElevatorX, ElevatorY ) )
    {
        ElevatorVectX = GameOpt.MouseX - ElevatorX;
        ElevatorVectY = GameOpt.MouseY - ElevatorY;
        IfaceHold = IFACE_ELEVATOR_MAIN;
    }
}

void FOClient::ElevatorLMouseUp()
{
    switch( IfaceHold )
    {
        case IFACE_ELEVATOR_BTN:
            if( ElevatorAnswerDone )
                break;
            if( ElevatorSelectedButton != ElevatorGetCurButton() )
                break;
            if( ElevatorStartLevel + ElevatorSelectedButton != ElevatorCurrentLevel && ShowScreenType && ShowScreenNeedAnswer )
            {
                ElevatorAnswerDone = true;
                ElevatorSendAnswerTick = Timer::GameTick();
                int diff = abs( (int)ElevatorCurrentLevel - int(ElevatorStartLevel + ElevatorSelectedButton) );
                AnyFrames* anim = AnimGetFrames( ElevatorIndicatorAnim );
                if( anim )
                    ElevatorSendAnswerTick += anim->Ticks / anim->GetCnt() * (anim->GetCnt() * Procent( ElevatorLevelsCount - 1, diff ) / 100);
                AnimRun( ElevatorIndicatorAnim, ElevatorStartLevel + ElevatorSelectedButton < ElevatorCurrentLevel ? ANIMRUN_FROM_END : ANIMRUN_TO_END );
                return;
            }
            ShowScreen( CLIENT_SCREEN_NONE );
            break;
        default:
            break;
    }

    if( !ElevatorAnswerDone )
        ElevatorSelectedButton = -1;
    IfaceHold = IFACE_NONE;
}

void FOClient::ElevatorMouseMove()
{
    if( IfaceHold == IFACE_ELEVATOR_MAIN )
    {
        ElevatorX = GameOpt.MouseX - ElevatorVectX;
        ElevatorY = GameOpt.MouseY - ElevatorVectY;

        if( ElevatorX < 0 )
            ElevatorX = 0;
        if( ElevatorX + ElevatorMain[2] > MODE_WIDTH )
            ElevatorX = MODE_WIDTH - ElevatorMain[2];
        if( ElevatorY < 0 )
            ElevatorY = 0;
        if( ElevatorY + ElevatorMain[3] > MODE_HEIGHT )
            ElevatorY = MODE_HEIGHT - ElevatorMain[3];
    }
}

void FOClient::ElevatorGenerate( uint param )
{
    ElevatorMainPic = NULL;
    ElevatorExtPic = NULL;
    ElevatorButtonPicDown = NULL;
    ElevatorIndicatorAnim = 0;
    ElevatorButtonsCount = 0;
    ElevatorLevelsCount = 0;
    ElevatorStartLevel = 0;
    ElevatorCurrentLevel = 0;

    if( !Script::PrepareContext( ClientFunctions.GetElevator, _FUNC_, "Game" ) )
        return;
    ScriptArray* arr = Script::CreateArray( "int[]" );
    if( !arr )
        return;
    Script::SetArgUInt( param );
    Script::SetArgObject( arr );
    if( !Script::RunPrepared() || !Script::GetReturnedBool() )
    {
        arr->Release();
        return;
    }

    uint added_buttons = 0;
    uint main_pic = 0, ext_pic = 0, button_pic = 0;
    for( int i = 0, j = arr->GetSize(); i < j; i++ )
    {
        if( i > 100 )
            break;

        uint val = *(uint*)arr->At( i );
        switch( i )
        {
            case 0:
                ElevatorCurrentLevel = val;
                break;
            case 1:
                ElevatorStartLevel = val;
                break;
            case 2:
                ElevatorLevelsCount = val;
                break;
            case 3:
                main_pic = val;
                break;
            case 4:
                ElevatorMain.R = val;
                break;
            case 5:
                ElevatorMain.B = val;
                break;
            case 6:
                ext_pic = val;
                break;
            case 7:
                ElevatorExt.L = val;
                break;
            case 8:
                ElevatorExt.T = val;
                break;
            case 9:
                ElevatorIndicatorAnim = val;
                break;
            case 10:
                ElevatorIndicator.L = val;
                break;
            case 11:
                ElevatorIndicator.T = val;
                break;
            case 12:
                button_pic = val;
                break;
            case 13:
                ElevatorButtonsCount = val;
                break;
            default:
                ElevatorButtons[(i - 14) / 4][(i - 14) % 4] = val;
                if( (i - 14) % 4 == 3 )
                    added_buttons++;
                break;
        }
    }

    arr->Release();
    if( !ElevatorLevelsCount || ElevatorLevelsCount > MAX_DLGBOX_BUTTONS )
        return;
    if( ElevatorCurrentLevel < ElevatorStartLevel || ElevatorCurrentLevel >= ElevatorStartLevel + ElevatorLevelsCount )
        return;
    if( ElevatorButtonsCount > MAX_DLGBOX_BUTTONS || ElevatorButtonsCount != added_buttons )
        return;
    if( main_pic && !(ElevatorMainPic = ResMngr.GetIfaceAnim( main_pic ) ) )
        return;
    if( ext_pic && !(ElevatorExtPic = ResMngr.GetIfaceAnim( ext_pic ) ) )
        return;
    if( button_pic && !(ElevatorButtonPicDown = ResMngr.GetIfaceAnim( button_pic ) ) )
        return;
    if( ElevatorIndicatorAnim && !(ElevatorIndicatorAnim = AnimLoad( ElevatorIndicatorAnim, 0, RES_IFACE ) ) )
        return;

    AnimRun( ElevatorIndicatorAnim, ANIMRUN_SET_FRM( AnimGetSprCount( ElevatorIndicatorAnim ) * Procent( ElevatorLevelsCount - 1, ElevatorCurrentLevel - ElevatorStartLevel ) / 100 ) | ANIMRUN_STOP );
    ElevatorX = (MODE_WIDTH - ElevatorMain.W() ) / 2;
    ElevatorY = (MODE_HEIGHT - ElevatorMain.H() ) / 2;
    ElevatorAnswerDone = false;
    ElevatorSendAnswerTick = 0;
    ShowScreen( CLIENT_SCREEN_ELEVATOR );
}

void FOClient::ElevatorProcess()
{
    if( ElevatorAnswerDone && Timer::GameTick() >= ElevatorSendAnswerTick )
    {
        AnimRun( ElevatorIndicatorAnim, ANIMRUN_SET_FRM( AnimGetSprCount( ElevatorIndicatorAnim ) * Procent( ElevatorLevelsCount - 1, ElevatorSelectedButton ) / 100 ) | ANIMRUN_STOP );
        if( ShowScreenNeedAnswer )
        {
            Net_SendScreenAnswer( ElevatorStartLevel + ElevatorSelectedButton, "" );
            ShowScreenNeedAnswer = false;
            ElevatorSendAnswerTick += 1000;
            WaitPing();
        }
        else
        {
            ShowScreen( CLIENT_SCREEN_NONE );
        }
    }
}

int FOClient::ElevatorGetCurButton()
{
    if( ElevatorButtonPicDown )
    {
        for( uint i = 0; i < ElevatorButtonsCount; i++ )
            if( IsCurInRectNoTransp( ElevatorButtonPicDown->GetCurSprId(), ElevatorButtons[i], ElevatorX, ElevatorY ) )
                return i;
    }
    return -1;
}
