#include "Core.h"

#include "Client.h"
#include "CritterType.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "ResourceManager.h"
#include "Utils.h"

using namespace std;

void FOClient::AimDraw()
{
    SprMngr.DrawSprite( AimPWMain, AimWMain[0] + AimX, AimWMain[1] + AimY );

    if( AimPic )
        SprMngr.DrawSprite( AimPic, AimWMain[0] + AimPicX + AimX, AimWMain[1] + AimPicY + AimY );
    if( IfaceHold == IFACE_AIM_CANCEL )
        SprMngr.DrawSprite( AimPBCancelDn, AimBCancel[0] + AimX, AimBCancel[1] + AimY );

    SprMngr.Flush();

    CritterCl* cr = GetCritter( AimTargetId );
    if( !Chosen || !cr )
        return;

    if( GameOpt.ApCostAimArms == GameOpt.ApCostAimTorso && GameOpt.ApCostAimTorso == GameOpt.ApCostAimLegs && GameOpt.ApCostAimLegs == GameOpt.ApCostAimGroin && GameOpt.ApCostAimGroin == GameOpt.ApCostAimEyes && GameOpt.ApCostAimEyes == GameOpt.ApCostAimHead )
    {
        SprMngr.DrawStr( Rect( AimWHeadT, AimX, AimY ), Str::FormatBuf( "%s", MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_HEAD - 1 ) ), FONT_FLAG_NOBREAK, IfaceHold == IFACE_AIM_HEAD ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWLArmT, AimX, AimY ), Str::FormatBuf( "%s", MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_LEFT_ARM - 1 ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERR, IfaceHold == IFACE_AIM_LARM ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWRArmT, AimX, AimY ), Str::FormatBuf( "%s", MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_RIGHT_ARM - 1 ) ), FONT_FLAG_NOBREAK, IfaceHold == IFACE_AIM_RARM ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWTorsoT, AimX, AimY ), Str::FormatBuf( "%s", MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_TORSO - 1 ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERR, IfaceHold == IFACE_AIM_TORSO ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWRLegT, AimX, AimY ), Str::FormatBuf( "%s", MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_RIGHT_LEG - 1 ) ), FONT_FLAG_NOBREAK, IfaceHold == IFACE_AIM_RLEG ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWLLegT, AimX, AimY ), Str::FormatBuf( "%s", MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_LEFT_LEG - 1 ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERR, IfaceHold == IFACE_AIM_LLEG ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWEyesT, AimX, AimY ), Str::FormatBuf( "%s", MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_EYES - 1 ) ), FONT_FLAG_NOBREAK, IfaceHold == IFACE_AIM_EYES ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWGroinT, AimX, AimY ), Str::FormatBuf( "%s", MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_GROIN - 1 ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERR, IfaceHold == IFACE_AIM_GROIN ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
    }
    else
    {
        SprMngr.DrawStr( Rect( AimWHeadT, AimX, AimY ), Str::FormatBuf( "%s (%u)", MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_HEAD - 1 ), GameOpt.ApCostAimHead ), FONT_FLAG_NOBREAK, IfaceHold == IFACE_AIM_HEAD ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWLArmT, AimX, AimY ), Str::FormatBuf( "(%u) %s", GameOpt.ApCostAimArms, MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_LEFT_ARM - 1 ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERR, IfaceHold == IFACE_AIM_LARM ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWRArmT, AimX, AimY ), Str::FormatBuf( "%s (%u)", MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_RIGHT_ARM - 1 ), GameOpt.ApCostAimArms ), FONT_FLAG_NOBREAK, IfaceHold == IFACE_AIM_RARM ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWTorsoT, AimX, AimY ), Str::FormatBuf( "(%u) %s", GameOpt.ApCostAimTorso, MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_TORSO - 1 ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERR, IfaceHold == IFACE_AIM_TORSO ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWRLegT, AimX, AimY ), Str::FormatBuf( "%s (%u)", MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_RIGHT_LEG - 1 ), GameOpt.ApCostAimLegs ), FONT_FLAG_NOBREAK, IfaceHold == IFACE_AIM_RLEG ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWLLegT, AimX, AimY ), Str::FormatBuf( "(%u) %s", GameOpt.ApCostAimLegs, MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_LEFT_LEG - 1 ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERR, IfaceHold == IFACE_AIM_LLEG ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWEyesT, AimX, AimY ), Str::FormatBuf( "%s (%u)", MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_EYES - 1 ), GameOpt.ApCostAimEyes ), FONT_FLAG_NOBREAK, IfaceHold == IFACE_AIM_EYES ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
        SprMngr.DrawStr( Rect( AimWGroinT, AimX, AimY ), Str::FormatBuf( "(%u) %s", GameOpt.ApCostAimGroin, MsgCombat->GetStr( 1000 + cr->GetCrTypeAlias() * 10 + HIT_LOCATION_GROIN - 1 ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERR, IfaceHold == IFACE_AIM_GROIN ? COLOR_TEXT_RED : COLOR_TEXT, characterFont);
    }

    bool zero = !HexMngr.TraceBullet( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY(), Chosen->GetAttackDist(), 0.0f, cr, false, NULL, 0, NULL, NULL, NULL, true );
    SprMngr.DrawStr( Rect( AimWHeadP, AimX, AimY ), Str::ItoA( zero ? 0 : ScriptGetHitProc( cr, HIT_LOCATION_HEAD ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX, 0U, characterFont);
    SprMngr.DrawStr( Rect( AimWLArmP, AimX, AimY ), Str::ItoA( zero ? 0 : ScriptGetHitProc( cr, HIT_LOCATION_LEFT_ARM ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX, 0U, characterFont);
    SprMngr.DrawStr( Rect( AimWRArmP, AimX, AimY ), Str::ItoA( zero ? 0 : ScriptGetHitProc( cr, HIT_LOCATION_RIGHT_ARM ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX, 0U, characterFont);
    SprMngr.DrawStr( Rect( AimWTorsoP, AimX, AimY ), Str::ItoA( zero ? 0 : ScriptGetHitProc( cr, HIT_LOCATION_TORSO ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX, 0U, characterFont);
    SprMngr.DrawStr( Rect( AimWRLegP, AimX, AimY ), Str::ItoA( zero ? 0 : ScriptGetHitProc( cr, HIT_LOCATION_RIGHT_LEG ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX, 0U, characterFont);
    SprMngr.DrawStr( Rect( AimWLLegP, AimX, AimY ), Str::ItoA( zero ? 0 : ScriptGetHitProc( cr, HIT_LOCATION_LEFT_LEG ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX, 0U, characterFont);
    SprMngr.DrawStr( Rect( AimWEyesP, AimX, AimY ), Str::ItoA( zero ? 0 : ScriptGetHitProc( cr, HIT_LOCATION_EYES ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX, 0U, characterFont);
    SprMngr.DrawStr( Rect( AimWGroinP, AimX, AimY ), Str::ItoA( zero ? 0 : ScriptGetHitProc( cr, HIT_LOCATION_GROIN ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX, 0U, characterFont);
}

void FOClient::AimLMouseDown()
{
    IfaceHold = IFACE_NONE;

    if( IsCurInRect( AimBCancel, AimX, AimY ) )
        IfaceHold = IFACE_AIM_CANCEL;
    else if( IsCurInRect( AimWHeadT, AimX, AimY ) )
        IfaceHold = IFACE_AIM_HEAD;
    else if( IsCurInRect( AimWLArmT, AimX, AimY ) )
        IfaceHold = IFACE_AIM_LARM;
    else if( IsCurInRect( AimWRArmT, AimX, AimY ) )
        IfaceHold = IFACE_AIM_RARM;
    else if( IsCurInRect( AimWTorsoT, AimX, AimY ) )
        IfaceHold = IFACE_AIM_TORSO;
    else if( IsCurInRect( AimWRLegT, AimX, AimY ) )
        IfaceHold = IFACE_AIM_RLEG;
    else if( IsCurInRect( AimWLLegT, AimX, AimY ) )
        IfaceHold = IFACE_AIM_LLEG;
    else if( IsCurInRect( AimWEyesT, AimX, AimY ) )
        IfaceHold = IFACE_AIM_EYES;
    else if( IsCurInRect( AimWGroinT, AimX, AimY ) )
        IfaceHold = IFACE_AIM_GROIN;
    else if( IsCurInRect( AimWMain, AimX, AimY ) )
    {
        AimVectX = GameOpt.MouseX - AimX;
        AimVectY = GameOpt.MouseY - AimY;
        IfaceHold = IFACE_AIM_MAIN;
    }
}

void FOClient::AimLMouseUp()
{
    if( !Chosen )
        return;

    switch( IfaceHold )
    {
        case IFACE_AIM_CANCEL:
            if( !IsCurInRect( AimBCancel, AimX, AimY ) )
                break;
            ShowScreen( CLIENT_SCREEN_NONE );
            break;
        case IFACE_AIM_HEAD:
            if( !IsCurInRect( AimWHeadT, AimX, AimY ) )
                break;
            Chosen->SetAim( HIT_LOCATION_HEAD );
            goto Label_Attack;
            break;
        case IFACE_AIM_LARM:
            if( !IsCurInRect( AimWLArmT, AimX, AimY ) )
                break;
            Chosen->SetAim( HIT_LOCATION_LEFT_ARM );
            goto Label_Attack;
            break;
        case IFACE_AIM_RARM:
            if( !IsCurInRect( AimWRArmT, AimX, AimY ) )
                break;
            Chosen->SetAim( HIT_LOCATION_RIGHT_ARM );
            goto Label_Attack;
            break;
        case IFACE_AIM_TORSO:
            if( !IsCurInRect( AimWTorsoT, AimX, AimY ) )
                break;
            Chosen->SetAim( HIT_LOCATION_TORSO );
            goto Label_Attack;
            break;
        case IFACE_AIM_RLEG:
            if( !IsCurInRect( AimWRLegT, AimX, AimY ) )
                break;
            Chosen->SetAim( HIT_LOCATION_RIGHT_LEG );
            goto Label_Attack;
            break;
        case IFACE_AIM_LLEG:
            if( !IsCurInRect( AimWLLegT, AimX, AimY ) )
                break;
            Chosen->SetAim( HIT_LOCATION_LEFT_LEG );
            goto Label_Attack;
            break;
        case IFACE_AIM_EYES:
            if( !IsCurInRect( AimWEyesT, AimX, AimY ) )
                break;
            Chosen->SetAim( HIT_LOCATION_EYES );
            goto Label_Attack;
            break;
        case IFACE_AIM_GROIN:
            if( !IsCurInRect( AimWGroinT, AimX, AimY ) )
                break;
            Chosen->SetAim( HIT_LOCATION_GROIN );
            goto Label_Attack;
            break;
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
    return;

Label_Attack:
    CritterCl * cr = GetCritter( AimTargetId );
    if( cr )
        SetAction( CHOSEN_USE_ITEM, Chosen->ItemSlotMain->GetId(), Chosen->ItemSlotMain->GetProtoId(), TARGET_CRITTER, AimTargetId, Chosen->GetFullRate() );

    IfaceHold = IFACE_NONE;
    if( !Keyb::ShiftDwn )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
        SetCurMode( CURSOR_USE_WEAPON );
    }
}

void FOClient::AimMouseMove()
{
    if( IfaceHold == IFACE_AIM_MAIN )
    {
        AimX = GameOpt.MouseX - AimVectX;
        AimY = GameOpt.MouseY - AimVectY;

        if( AimX < 0 )
            AimX = 0;
        if( AimX + AimWMain[2] > MODE_WIDTH )
            AimX = MODE_WIDTH - AimWMain[2];
        if( AimY < 0 )
            AimY = 0;
        if( AimY + AimWMain[3] > MODE_HEIGHT )
            AimY = MODE_HEIGHT - AimWMain[3];
    }
}

AnyFrames* FOClient::AimGetPic( CritterCl* cr, const char* ext )
{
    // Make names
    char aim_name[MAX_FOPATH];
    char aim_name_alias[MAX_FOPATH];
    Str::Format( aim_name, "%s%sna.%s", FileManager::GetPath( PATH_ART_CRITTERS ), CritType::GetName( cr->GetCrType() ), ext );
    Str::Format( aim_name_alias, "%s%sna.%s", FileManager::GetPath( PATH_ART_CRITTERS ), CritType::GetName( cr->GetCrTypeAlias() ), ext );

    // Load
    AnyFrames* anim = ResMngr.GetAnim( Str::GetHash( aim_name ), 0, RES_IFACE_EXT );
    if( !anim )
        anim = ResMngr.GetAnim( Str::GetHash( aim_name_alias ), 0, RES_IFACE_EXT );
    return anim;
}
