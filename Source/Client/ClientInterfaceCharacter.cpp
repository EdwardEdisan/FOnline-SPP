#include "Core.h"

#include "Client.h"
#include "ConstantsManager.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Script.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void FOClient::SboxDraw()
{
    SprMngr.DrawSprite( SboxPMain, SboxWMain[0] + SboxX, SboxWMain[1] + SboxY );

    if( IfaceHold == IFACE_SBOX_CANCEL )
        SprMngr.DrawSprite( SboxPBCancelDn, SboxBCancel[0] + SboxX, SboxBCancel[1] + SboxY );
    if( IfaceHold == IFACE_SBOX_SNEAK )
        SprMngr.DrawSprite( SboxPBSneakDn, SboxBSneak[0] + SboxX, SboxBSneak[1] + SboxY );
    if( IfaceHold == IFACE_SBOX_LOCKPICK )
        SprMngr.DrawSprite( SboxPBLockPickDn, SboxBLockpick[0] + SboxX, SboxBLockpick[1] + SboxY );
    if( IfaceHold == IFACE_SBOX_STEAL )
        SprMngr.DrawSprite( SboxPBStealDn, SboxBSteal[0] + SboxX, SboxBSteal[1] + SboxY );
    if( IfaceHold == IFACE_SBOX_TRAP )
        SprMngr.DrawSprite( SboxPBTrapsDn, SboxBTrap[0] + SboxX, SboxBTrap[1] + SboxY );
    if( IfaceHold == IFACE_SBOX_FIRSTAID )
        SprMngr.DrawSprite( SboxPBFirstaidDn, SboxBFirstAid[0] + SboxX, SboxBFirstAid[1] + SboxY );
    if( IfaceHold == IFACE_SBOX_DOCTOR )
        SprMngr.DrawSprite( SboxPBDoctorDn, SboxBDoctor[0] + SboxX, SboxBDoctor[1] + SboxY );
    if( IfaceHold == IFACE_SBOX_SCIENCE )
        SprMngr.DrawSprite( SboxPBScienceDn, SboxBScience[0] + SboxX, SboxBScience[1] + SboxY );
    if( IfaceHold == IFACE_SBOX_REPAIR )
        SprMngr.DrawSprite( SboxPBRepairDn, SboxBRepair[0] + SboxX, SboxBRepair[1] + SboxY );

    SprMngr.Flush();

    // Cancel, title
    SprMngr.DrawStr( Rect( SboxWMainText, SboxX, SboxY ), MsgGame->GetStr( STR_SKILLDEX_NAME ), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY | FONT_FLAG_NOBREAK, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( SboxBCancelText, SboxX, SboxY ), MsgGame->GetStr( STR_SKILLDEX_CANCEL ), FONT_FLAG_CENTERY | FONT_FLAG_NOBREAK, COLOR_TEXT_SAND, FONT_TYPE_FAT );

    // Skills
    #define SBOX_DRAW_SKILL( comp, skill )                                                                                                                                                                                                        \
        do { SprMngr.DrawStr( Rect( SboxB ## comp, SboxX, SboxY - (IfaceHold == skill ? 1 : 0) ), MsgGame->GetStr( STR_PARAM_NAME_SHORT_( skill ) ), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY | FONT_FLAG_NOBREAK, COLOR_TEXT_SAND, FONT_TYPE_FAT ); \
             int sk_val = (Chosen ? Chosen->GetRawParam( skill ) : 0); if( sk_val < 0 )                                                                                                                                                           \
                 sk_val = -sk_val; sk_val = CLAMP( sk_val, 0, MAX_SKILL_VAL ); char str[16]; Str::Format( str, "%03d", sk_val ); if( Chosen && Chosen->GetRawParam( skill ) < 0 )                                                                 \
                 Str::ChangeValue( str, 0x10 );                                                                                                                                                                                                   \
             SprMngr.DrawStr( Rect( SboxT ## comp, SboxX, SboxY ), str, 0, COLOR_IFACE, FONT_TYPE_BIG_NUM ); } while( 0 )

    SBOX_DRAW_SKILL( Sneak, SK_SNEAK );
    SBOX_DRAW_SKILL( Lockpick, SK_LOCKPICK );
    SBOX_DRAW_SKILL( Steal, SK_STEAL );
    SBOX_DRAW_SKILL( Trap, SK_TRAPS );
    SBOX_DRAW_SKILL( FirstAid, SK_FIRST_AID );
    SBOX_DRAW_SKILL( Doctor, SK_DOCTOR );
    SBOX_DRAW_SKILL( Science, SK_SCIENCE );
    SBOX_DRAW_SKILL( Repair, SK_REPAIR );
}

void FOClient::SboxLMouseDown()
{
    IfaceHold = IFACE_NONE;
    if( IsCurInRect( SboxBCancel, SboxX, SboxY ) )
        IfaceHold = IFACE_SBOX_CANCEL;
    else if( IsCurInRect( SboxBSneak, SboxX, SboxY ) )
        IfaceHold = IFACE_SBOX_SNEAK;
    else if( IsCurInRect( SboxBLockpick, SboxX, SboxY ) )
        IfaceHold = IFACE_SBOX_LOCKPICK;
    else if( IsCurInRect( SboxBSteal, SboxX, SboxY ) )
        IfaceHold = IFACE_SBOX_STEAL;
    else if( IsCurInRect( SboxBTrap, SboxX, SboxY ) )
        IfaceHold = IFACE_SBOX_TRAP;
    else if( IsCurInRect( SboxBFirstAid, SboxX, SboxY ) )
        IfaceHold = IFACE_SBOX_FIRSTAID;
    else if( IsCurInRect( SboxBDoctor, SboxX, SboxY ) )
        IfaceHold = IFACE_SBOX_DOCTOR;
    else if( IsCurInRect( SboxBScience, SboxX, SboxY ) )
        IfaceHold = IFACE_SBOX_SCIENCE;
    else if( IsCurInRect( SboxBRepair, SboxX, SboxY ) )
        IfaceHold = IFACE_SBOX_REPAIR;
    else if( IsCurInRect( SboxWMain, SboxX, SboxY ) )
    {
        SboxVectX = GameOpt.MouseX - SboxX;
        SboxVectY = GameOpt.MouseY - SboxY;
        IfaceHold = IFACE_SBOX_MAIN;
    }
}

void FOClient::SboxLMouseUp()
{
    if( !Chosen || (IfaceHold == IFACE_SBOX_CANCEL && IsCurInRect( SboxBCancel, SboxX, SboxY ) ) )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
    }
    else
    {
        uint16 cur_skill;
        if( IfaceHold == IFACE_SBOX_SNEAK && IsCurInRect( SboxBSneak, SboxX, SboxY ) )
            cur_skill = SK_SNEAK;
        else if( IfaceHold == IFACE_SBOX_LOCKPICK && IsCurInRect( SboxBLockpick, SboxX, SboxY ) )
            cur_skill = SK_LOCKPICK;
        else if( IfaceHold == IFACE_SBOX_STEAL && IsCurInRect( SboxBSteal, SboxX, SboxY ) )
            cur_skill = SK_STEAL;
        else if( IfaceHold == IFACE_SBOX_TRAP && IsCurInRect( SboxBTrap, SboxX, SboxY ) )
            cur_skill = SK_TRAPS;
        else if( IfaceHold == IFACE_SBOX_FIRSTAID && IsCurInRect( SboxBFirstAid, SboxX, SboxY ) )
            cur_skill = SK_FIRST_AID;
        else if( IfaceHold == IFACE_SBOX_DOCTOR && IsCurInRect( SboxBDoctor, SboxX, SboxY ) )
            cur_skill = SK_DOCTOR;
        else if( IfaceHold == IFACE_SBOX_SCIENCE && IsCurInRect( SboxBScience, SboxX, SboxY ) )
            cur_skill = SK_SCIENCE;
        else if( IfaceHold == IFACE_SBOX_REPAIR && IsCurInRect( SboxBRepair, SboxX, SboxY ) )
            cur_skill = SK_REPAIR;
        else
        {
            IfaceHold = IFACE_NONE;
            return;
        }

        if( ShowScreenType )
        {
            if( ShowScreenNeedAnswer )
                Net_SendScreenAnswer( cur_skill, "" );
            ShowScreen( CLIENT_SCREEN_NONE );
            return;
        }
        else
        {
            if( cur_skill == SK_SNEAK )
            {
                if( !SboxUseOn.IsSmth() || (SboxUseOn.IsCritter() && SboxUseOn.GetId() == Chosen->GetId() ) )
                {
                    SetAction( CHOSEN_USE_SKILL_ON_CRITTER, SK_SNEAK );
                    ShowScreen( CLIENT_SCREEN_NONE );
                }
                IfaceHold = IFACE_NONE;
                return;
            }

            CurSkill = cur_skill;
            if( SboxUseOn.IsSmth() )
            {
                if( SboxUseOn.IsCritter() )
                {
                    CritterCl* cr = GetCritter( SboxUseOn.GetId() );
                    if( cr )
                        SetAction( CHOSEN_USE_SKILL_ON_CRITTER, CurSkill, cr->GetId(), Chosen->GetFullRate() );
                }
                else if( SboxUseOn.IsItem() )
                {
                    ItemHex* item = GetItem( SboxUseOn.GetId() );
                    if( item && item->IsCanUseSkill() )
                    {
                        if( item->IsScenOrGrid() )
                            SetAction( CHOSEN_USE_SKILL_ON_SCENERY, CurSkill, item->GetProtoId(), item->GetHexX(), item->GetHexY() );
                        else
                            SetAction( CHOSEN_USE_SKILL_ON_ITEM, false, CurSkill, item->GetId() );
                    }
                }
                else if( SboxUseOn.IsContItem() )
                {
                    Item* item = Chosen->GetItem( SboxUseOn.GetId() );
                    if( item )
                        SetAction( CHOSEN_USE_SKILL_ON_ITEM, true, CurSkill, item->GetId() );
                }

                SboxUseOn.Clear();
                ShowScreen( CLIENT_SCREEN_NONE );
            }
            else
            {
                ShowScreen( CLIENT_SCREEN_NONE );
                SetCurMode( CURSOR_USE_SKILL );
            }
        }
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::SboxMouseMove()
{
    if( IfaceHold == IFACE_SBOX_MAIN )
    {
        SboxX = GameOpt.MouseX - SboxVectX;
        SboxY = GameOpt.MouseY - SboxVectY;

        if( SboxX < 0 )
            SboxX = 0;
        if( SboxX + SboxWMain[2] > MODE_WIDTH )
            SboxX = MODE_WIDTH - SboxWMain[2];
        if( SboxY < 0 )
            SboxY = 0;
        if( SboxY + SboxWMain[3] > MODE_HEIGHT )
            SboxY = MODE_HEIGHT - SboxWMain[3];
    }
}

const int ShowStats[] =
{
    ST_ARMOR_CLASS, ST_ACTION_POINTS, ST_CARRY_WEIGHT, ST_MELEE_DAMAGE, ST_NORMAL_RESIST,
    ST_POISON_RESISTANCE, ST_RADIATION_RESISTANCE, ST_SEQUENCE, ST_HEALING_RATE, ST_CRITICAL_CHANCE
};
const int ShowStatsCnt = sizeof(ShowStats) / sizeof(ShowStats[0]);

void FOClient::ChaPrepareSwitch()
{
    ChaSwitchText[CHA_SWITCH_PERKS].clear();
    ChaSwitchText[CHA_SWITCH_KARMA].clear();
    ChaSwitchText[CHA_SWITCH_KILLS].clear();

    if( !Chosen )
        return;

    SwitchElementVec& perks = ChaSwitchText[CHA_SWITCH_PERKS];
    SwitchElementVec& karma = ChaSwitchText[CHA_SWITCH_KARMA];
    SwitchElementVec& kills = ChaSwitchText[CHA_SWITCH_KILLS];

    // Perks
    // Traits
    for( uint i = TRAIT_BEGIN; i <= TRAIT_END; i++ )
    {
        if( !Chosen->IsRawParam( i ) )
            continue;
        if( perks.empty() )
            perks.push_back( SwitchElement( STR_TRAITS_NAME, STR_TRAITS_DESC, SKILLDEX_TRAITS, FONT_FLAG_CENTERX ) );
        perks.push_back( SwitchElement( STR_PARAM_NAME_( i ), STR_PARAM_DESC_( i ), SKILLDEX_PARAM( i ), 0 ) );
    }

    // Perks
    bool is_add = false;
    for( uint i = PERK_BEGIN; i <= PERK_END; i++ )
    {
        if( !Chosen->IsRawParam( i ) )
            continue;

        // Title
        if( !is_add )
        {
            perks.push_back( SwitchElement( STR_PERKS_NAME, STR_PERKS_DESC, SKILLDEX_PERKS, FONT_FLAG_CENTERX ) );
            is_add = true;
        }

        // Perk info
        perks.push_back( SwitchElement( STR_PARAM_NAME_( i ), STR_PARAM_DESC_( i ), SKILLDEX_PARAM( i ), 0 ) );

        // Perk count
        if( Chosen->GetParam( i ) > 1 )
            Str::Copy( perks[perks.size() - 1].Addon, Str::FormatBuf( " (%u)", Chosen->GetParam( i ) ) );
    }

    // Karma
    // General karma
    karma.push_back( SwitchElement( STR_KARMA_GEN_GEN_NAME, STR_KARMA_GEN_GEN_DESC, SKILLDEX_KARMA, 0 ) );
    int karma_gen_count = MsgGame->GetInt( STR_KARMA_GEN_COUNT );
    for( int i = 0; i < karma_gen_count; i++ )
    {
        int val = MsgGame->GetInt( STR_KARMA_GEN_VAL_( i ) );
        if( Chosen->GetParam( ST_KARMA ) < val )
            continue;
        string karma_info = MsgGame->GetStr( STR_KARMA_GEN_NAME_( i ) );
        Str::Copy( karma[karma.size() - 1].Addon, FmtGameText( STR_KARMA_GEN_GEN_NAME2, Chosen->GetParam( ST_KARMA ), karma_info.c_str() ) );
        karma[karma.size() - 1].PictureId = MsgGame->GetInt( STR_KARMA_GEN_SKILLDEX_( i ) );
        break;
    }

    // Karma perks
    for( uint i = KARMA_BEGIN; i <= KARMA_END; i++ )
    {
        if( !Chosen->IsRawParam( i ) )
            continue;

        // Karma perks info
        karma.push_back( SwitchElement( STR_PARAM_NAME_( i ), STR_PARAM_DESC_( i ), SKILLDEX_PARAM( i ), 0 ) );
    }

    // Town reputation
    is_add = false;
    for( uint i = REPUTATION_BEGIN; i <= REPUTATION_END; i++ )
    {
        int val = Chosen->Params[i];
        if( (uint)val == 0x80000000 )
            continue;

        // Title
        if( !is_add )
        {
            karma.push_back( SwitchElement( STR_TOWNREP_TITLE_NAME, STR_TOWNREP_TITLE_DESC, SKILLDEX_REPUTATION, FONT_FLAG_CENTERX ) );
            is_add = true;
        }

        // Reputation
        karma.push_back( SwitchElement( STR_PARAM_NAME_( i ), STR_TOWNREP_RATIO_DESC_( val ), SKILLDEX_REPUTATION_RATIO( val ), 0 ) );

        // Perk count
        Str::Copy( karma[karma.size() - 1].Addon, Str::FormatBuf( ": %s %d", MsgGame->GetStr( STR_TOWNREP_RATIO_NAME_( val ) ), val ) );
    }

    // Addiction
    is_add = false;
    for( uint i = ADDICTION_BEGIN; i <= ADDICTION_END; i++ )
    {
        if( !Chosen->IsRawParam( i ) )
            continue;

        // Addiction title
        if( !is_add )
        {
            karma.push_back( SwitchElement( STR_ADDICT_TITLE_NAME, STR_ADDICT_TITLE_DESC, SKILLDEX_DRUG_ADDICT, FONT_FLAG_CENTERX ) );
            is_add = true;
        }

        // Addiction info
        karma.push_back( SwitchElement( STR_PARAM_NAME_( i ), STR_PARAM_DESC_( i ), SKILLDEX_PARAM( i ), 0 ) );
    }

    // Kills
    for( uint i = KILL_BEGIN; i <= KILL_END; i++ )
    {
        if( !Chosen->GetParam( i ) )
            continue;

        kills.push_back( SwitchElement( STR_PARAM_NAME_( i ), STR_PARAM_DESC_( i ), SKILLDEX_PARAM( i ), 0 ) );
        Str::Copy( kills[kills.size() - 1].Addon, Str::UItoA( Chosen->GetParam( i ) ) );
    }
}

#define CHA_PARAM( index )    (is_reg ? cr->Params[index] : cr->GetParam( index ) )
void FOClient::ChaDraw( bool is_reg )
{
    CritterCl* cr = (is_reg ? RegNewCr : Chosen);
    if( !cr )
        return;

    if( is_reg )
        SprMngr.DrawSprite( RegPMain, RegWMain[0] + ChaX, RegWMain[1] + ChaY );
    else
        SprMngr.DrawSprite( ChaPMain, ChaWMain[0] + ChaX, ChaWMain[1] + ChaY );

    switch( IfaceHold )
    {
        case IFACE_CHA_PRINT:
            SprMngr.DrawSprite( ChaPBPrintDn, ChaBPrint[0] + ChaX, ChaBPrint[1] + ChaY );
            break;
        case IFACE_CHA_OK:
            SprMngr.DrawSprite( ChaPBOkDn, ChaBOk[0] + ChaX, ChaBOk[1] + ChaY );
            break;
        case IFACE_CHA_CANCEL:
            SprMngr.DrawSprite( ChaPBCancelDn, ChaBCancel[0] + ChaX, ChaBCancel[1] + ChaY );
            break;
        case IFACE_CHA_NAME:
            SprMngr.DrawSprite( ChaPBNameDn, ChaBName[0] + ChaX, ChaBName[1] + ChaY );
            break;
        case IFACE_CHA_AGE:
            SprMngr.DrawSprite( ChaPBAgeDn, ChaBAge[0] + ChaX, ChaBAge[1] + ChaY );
            break;
        case IFACE_CHA_SEX:
            SprMngr.DrawSprite( ChaPBSexDn, ChaBSex[0] + ChaX, ChaBSex[1] + ChaY );
            break;
        default:
            break;
    }

    if( ChaSkilldexPic >= 0 )
    {
        AnyFrames* anim = ResMngr.GetSkDxAnim( Str::GetHash( ConstantsManager::GetPictureName( ChaSkilldexPic ) ) );
        if( anim )
            SprMngr.DrawSprite( anim, ChaWPic[0] + ChaX, ChaWPic[1] + ChaY );
        else
            ChaSkilldexPic = -1;
    }

    // Traits button
    if( is_reg )
    {
        if( IfaceHold == IFACE_REG_TRAIT_L && IsCurInRect( RegBTraitL, RegTraitNum * RegTraitNextX + ChaX, RegTraitNum * RegTraitNextY + ChaY ) )
            SprMngr.DrawSprite( RegPBTraitDn, RegBTraitL[0] + RegTraitNum * RegTraitNextX + ChaX, RegBTraitL[1] + RegTraitNum * RegTraitNextY + ChaY );

        if( IfaceHold == IFACE_REG_TRAIT_R && IsCurInRect( RegBTraitR, RegTraitNum * RegTraitNextX + ChaX, RegTraitNum * RegTraitNextY + ChaY ) )
            SprMngr.DrawSprite( RegPBTraitDn, RegBTraitR[0] + RegTraitNum * RegTraitNextX + ChaX, RegBTraitR[1] + RegTraitNum * RegTraitNextY + ChaY );
    }

    // Switch
    if( !is_reg )
    {
        switch( ChaCurSwitch )
        {
            case CHA_SWITCH_PERKS:
                SprMngr.DrawSprite( ChaPBSwitchPerks, ChaBSwitch[0] + ChaX, ChaBSwitch[1] + ChaY );
                break;
            case CHA_SWITCH_KARMA:
                SprMngr.DrawSprite( ChaPBSwitchKarma, ChaBSwitch[0] + ChaX, ChaBSwitch[1] + ChaY );
                break;
            case CHA_SWITCH_KILLS:
                SprMngr.DrawSprite( ChaPBSwitchKills, ChaBSwitch[0] + ChaX, ChaBSwitch[1] + ChaY );
                break;
            default:
                break;
        }

        if( IfaceHold == IFACE_CHA_SW_SCRUP )
            SprMngr.DrawSprite( ChaPBSwitchScrUpDn, ChaBSwitchScrUp[0] + ChaX, ChaBSwitchScrUp[1] + ChaY );
        else
            SprMngr.DrawSprite( ChaPBSwitchScrUpUp, ChaBSwitchScrUp[0] + ChaX, ChaBSwitchScrUp[1] + ChaY );
        if( IfaceHold == IFACE_CHA_SW_SCRDN )
            SprMngr.DrawSprite( ChaPBSwitchScrDnDn, ChaBSwitchScrDn[0] + ChaX, ChaBSwitchScrDn[1] + ChaY );
        else
            SprMngr.DrawSprite( ChaPBSwitchScrDnUp, ChaBSwitchScrDn[0] + ChaX, ChaBSwitchScrDn[1] + ChaY );
    }

    // Print, Ok, Cancel button texts
    SprMngr.DrawStr( Rect( ChaBPrintText, ChaX, ChaY ), MsgGame->GetStr( STR_CHA_PRINT ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( ChaBOkText, ChaX, ChaY ), MsgGame->GetStr( STR_CHA_OK ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( ChaBCancelText, ChaX, ChaY ), MsgGame->GetStr( STR_CHA_CANCEL ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );

    // Switch
    if( !is_reg )
    {
        int sw = (ChaBSwitch[2] - ChaBSwitch[0]) / 3;

        SprMngr.DrawStr( Rect( Rect( ChaBSwitch[0], ChaBSwitch[1], ChaBSwitch[0] + sw, ChaBSwitch[3] ), ChaX, ChaY - (ChaCurSwitch == CHA_SWITCH_PERKS ? 2 : 0) ), MsgGame->GetStr( STR_SWITCH_PERKS_NAME ), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
        SprMngr.DrawStr( Rect( Rect( ChaBSwitch[0] + sw, ChaBSwitch[1], ChaBSwitch[0] + sw + sw, ChaBSwitch[3] ), ChaX, ChaY - (ChaCurSwitch == CHA_SWITCH_KARMA ? 2 : 0) ), MsgGame->GetStr( STR_SWITCH_KARMA_NAME ), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
        SprMngr.DrawStr( Rect( Rect( ChaBSwitch[0] + sw + sw, ChaBSwitch[1], ChaBSwitch[2], ChaBSwitch[3] ), ChaX, ChaY - (ChaCurSwitch == CHA_SWITCH_KILLS ? 2 : 0) ), MsgGame->GetStr( STR_SWITCH_KILLS_NAME ), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );

        SwitchElementVec& text = ChaSwitchText[ChaCurSwitch];
        int scroll = ChaSwitchScroll[ChaCurSwitch];
        int end_line = (ChaTSwitch[3] - ChaTSwitch[1]) / 11 + scroll;

        // Perks, Karma
        if( ChaCurSwitch == CHA_SWITCH_PERKS || ChaCurSwitch == CHA_SWITCH_KARMA )
        {
            for( int i = 0; i < (int)text.size(); i++ )
            {
                if( i >= end_line )
                    break;
                if( i < scroll )
                    continue;
                SwitchElement& e = text[i];
                SprMngr.DrawStr( Rect( ChaTSwitch, ChaX, ChaY + (i - scroll) * 11 ), Str::FormatBuf( "%s%s", MsgGame->GetStr( e.NameStrNum ), e.Addon ), e.DrawFlags, 0U, characterFont );
            }
        }
        // Kills
        else if( ChaCurSwitch == CHA_SWITCH_KILLS )
        {
            for( int i = 0; i < (int)text.size(); i++ )
            {
                if( i >= end_line )
                    break;
                if( i < scroll )
                    continue;

                SwitchElement& e = text[i];
                SprMngr.DrawStr( Rect( ChaTSwitch, ChaX, ChaY + (i - scroll) * 11 ), MsgGame->GetStr( e.NameStrNum ), e.DrawFlags, 0U, characterFont );
                SprMngr.DrawStr( Rect( Rect( ChaTSwitch[2] - 35, ChaTSwitch[1], ChaTSwitch[2], ChaTSwitch[3] ), ChaX, ChaY + (i - scroll) * 11 ), e.Addon, 0, 0U, characterFont );
            }
        }
    }

    // Special
    for( uint i = 0, j = (uint)ChaSpecialParams.size(); i < j; i++ )
    {
        int param = ChaSpecialParams[i];

        // Text
        SprMngr.DrawStr( Rect( ChaWSpecialText, ChaX + ChaWSpecialNextX * i, ChaY + ChaWSpecialNextY * i ), MsgGame->GetStr( STR_INV_SHORT_SPECIAL_( param ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX, COLOR_TEXT_SAND, FONT_TYPE_BIG );

        // Value
        int val = CHA_PARAM( param );
        val = CLAMP( val, 0, 99 );
        char str[32];
        Str::Format( str, "%02d", val );
        if( val < 1 || val > 10 )
            Str::ChangeValue( str, 0x10 );
		uint specialColor = COLOR_IFACE;
		if (!is_reg) {
			int specialDif = CHA_PARAM(32 + param);
			specialColor = specialDif > 0 ? COLOR_IFACE_GREEN: (specialDif < 0 ? COLOR_IFACE_RED : COLOR_IFACE);
		}
        SprMngr.DrawStr( Rect( ChaWSpecialValue, ChaX + ChaWSpecialNextX * i, ChaY + ChaWSpecialNextY * i ), str, FONT_FLAG_NOBREAK, specialColor, FONT_TYPE_BIG_NUM );

        // Str level
        if( is_reg )
            SprMngr.DrawStr( Rect( ChaWSpecialLevel, ChaX + ChaWSpecialNextX * i, ChaY + ChaWSpecialNextY * i ), MsgGame->GetStr( STR_STAT_LEVEL_ABB_( val ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, 0U, characterFont );
        else
            SprMngr.DrawStr( Rect( ChaWSpecialLevel, ChaX + ChaWSpecialNextX * i, ChaY + ChaWSpecialNextY * i ), MsgGame->GetStr( STR_STAT_LEVEL_( val ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, 0U, characterFont );
    }

    // Unspent
    if( is_reg )
    {
        int unspent = GameOpt.StartSpecialPoints;
        for( uint i = 0, j = (uint)ChaSpecialParams.size(); i < j; i++ )
            unspent -= cr->ParamsReg[ChaSpecialParams[i]];
        SprMngr.DrawStr( Rect( RegWUnspentSpecial, ChaX, ChaY ), Str::FormatBuf( "%02d", unspent ), FONT_FLAG_NOBREAK, COLOR_IFACE, FONT_TYPE_BIG_NUM );
        SprMngr.DrawStr( Rect( RegWUnspentSpecialText, ChaX, ChaY ), MsgGame->GetStr( STR_REG_SPECIAL_SUM ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    }

    // Skill
    SprMngr.DrawStr( Rect( ChaWSkillText, ChaX, ChaY ), MsgGame->GetStr( STR_CHA_SKILLS ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );

    for( uint i = SKILL_BEGIN; i <= SKILL_END; i++ )
    {
        int offs = i - SKILL_BEGIN;
        // Name
        SprMngr.DrawStr( Rect( ChaWSkillName, ChaX + ChaWSkillNextX * offs, ChaY + ChaWSkillNextY * offs ), MsgGame->GetStr( STR_PARAM_NAME_( i ) ), FONT_FLAG_NOBREAK, cr->IsTagSkill( i ) ? 0xFFAAAAAA : COLOR_TEXT, characterFont );
        // Value
        SprMngr.DrawStr( Rect( ChaWSkillValue, ChaX + ChaWSkillNextX * offs, ChaY + ChaWSkillNextY * offs ), Str::FormatBuf( "%d%%", CLAMP( CHA_PARAM( i ) + (is_reg ? 0 : ChaSkillUp[offs]), -MAX_SKILL_VAL, MAX_SKILL_VAL ) ), FONT_FLAG_NOBREAK, cr->IsTagSkill( i ) ? 0xFFAAAAAA : COLOR_TEXT, characterFont );
    }

    if( is_reg )
    {
        SprMngr.DrawStr( Rect( ChaWUnspentSPText, ChaX, ChaY ), MsgGame->GetStr( STR_REG_UNSPENT_TAGS ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
        int free_tag_skill = GameOpt.StartTagSkillPoints - (cr->Params[TAG_SKILL1] ? 1 : 0) - (cr->Params[TAG_SKILL2] ? 1 : 0) - (cr->Params[TAG_SKILL3] ? 1 : 0) - (cr->Params[TAG_SKILL4] ? 1 : 0);
        SprMngr.DrawStr( Rect( ChaWUnspentSP, ChaX, ChaY ), Str::FormatBuf( "%02d", free_tag_skill ), FONT_FLAG_NOBREAK, COLOR_IFACE, FONT_TYPE_BIG_NUM );
    }
    else
    {
        SprMngr.DrawStr( Rect( ChaWUnspentSPText, ChaX, ChaY ), MsgGame->GetStr( STR_CHA_UNSPENT_SP ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
        SprMngr.DrawStr( Rect( ChaWUnspentSP, ChaX, ChaY ), Str::FormatBuf( "%02d", ChaUnspentSkillPoints ), FONT_FLAG_NOBREAK, COLOR_IFACE, FONT_TYPE_BIG_NUM );
    }

    // Tips
    SprMngr.DrawStr( Rect( ChaWName, ChaX, ChaY ), ChaName, 0, COLOR_TEXT_BLACK, FONT_TYPE_THIN );
    SprMngr.DrawStr( Rect( ChaWDesc, ChaX, ChaY ), ChaDesc, 0, COLOR_TEXT_BLACK, characterFont );

    // Level
    if( !is_reg )
    {
        SprMngr.DrawStr( Rect( ChaWLevel, ChaX, ChaY ), FmtGameText( STR_CHA_LEVEL, cr->GetParam( ST_LEVEL ) ), 0, 0U, characterFont);
        SprMngr.DrawStr( Rect( ChaWExp, ChaX, ChaY ), FmtGameText( STR_CHA_EXPERIENCE, cr->GetParam( ST_EXPERIENCE ) ), 0, 0U, characterFont);
        SprMngr.DrawStr( Rect( ChaWNextLevel, ChaX, ChaY ), FmtGameText( STR_CHA_NEXT_LEVEL, NumericalNumber( cr->GetParam( ST_LEVEL ) ) * 1000 ), 0, 0U, characterFont);
    }

    // Name
    SprMngr.DrawStr( Rect( ChaBName, ChaX, ChaY - (IfaceHold == IFACE_CHA_NAME ? 1 : 0) ), cr->GetName(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );

    // Age
    SprMngr.DrawStr( Rect( ChaBAge, ChaX, ChaY - (IfaceHold == IFACE_CHA_AGE ? 1 : 0) ), Str::FormatBuf( "%02d", (is_reg ? cr->ParamsReg[ST_AGE] : cr->GetParam( ST_AGE ) ) ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );

    // Sex
    if( (is_reg ? cr->ParamsReg[ST_GENDER] : cr->GetParam( ST_GENDER ) ) == GENDER_MALE )
        SprMngr.DrawStr( Rect( ChaBSex, ChaX, ChaY - (IfaceHold == IFACE_CHA_SEX ? 1 : 0) ), MsgGame->GetStr( STR_MALE_NAME ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    else
        SprMngr.DrawStr( Rect( ChaBSex, ChaX, ChaY - (IfaceHold == IFACE_CHA_SEX ? 1 : 0) ), MsgGame->GetStr( STR_FEMALE_NAME ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );

    // Damage
    // Life
    if( is_reg )
        SprMngr.DrawStr( Rect( ChaWDmgLife, ChaX, ChaY ), FmtGameText( STR_DMG_LIFE, cr->Params[ST_MAX_LIFE], cr->Params[ST_MAX_LIFE] ), FONT_FLAG_NOBREAK, 0U, characterFont);
    else
        SprMngr.DrawStr( Rect( ChaWDmgLife, ChaX, ChaY ), FmtGameText( STR_DMG_LIFE, cr->GetParam( ST_CURRENT_HP ), cr->GetParam( ST_MAX_LIFE ) ), FONT_FLAG_NOBREAK, 0U, characterFont);

    // Body damages
    for( uint i = DAMAGE_BEGIN; i <= DAMAGE_END; ++i )
    {
        int offs = i - DAMAGE_BEGIN;
        uint color;
        if( i == DAMAGE_RADIATED )
            color = (CHA_PARAM( ST_RADIATION_LEVEL ) ? COLOR_TEXT : COLOR_TEXT_DARK);
        else if( i == DAMAGE_POISONED )
            color = (CHA_PARAM( ST_POISONING_LEVEL ) ? COLOR_TEXT : COLOR_TEXT_DARK);
        else
            color = (CHA_PARAM( i ) ? COLOR_TEXT : COLOR_TEXT_DARK);
        SprMngr.DrawStr( Rect( ChaWDmg, ChaX + ChaWDmgNextX * offs, ChaY + ChaWDmgNextY * offs ), MsgGame->GetStr( STR_PARAM_NAME_( i ) ), FONT_FLAG_NOBREAK, color, characterFont);
    }

    // Secondary stats
    for( int i = 0; i < ShowStatsCnt; ++i )
    {
        // Name
        SprMngr.DrawStr( Rect( ChaWStatsName, ChaX + ChaWStatsNextX * i, ChaY + ChaWStatsNextY * i ), MsgGame->GetStr( STR_PARAM_NAME_SHORT_( ShowStats[i] ) ), FONT_FLAG_NOBREAK, COLOR_TEXT, characterFont);
        // Value
        int val = CHA_PARAM( ShowStats[i] );
        const char* str;
        switch( ShowStats[i] )
        {
            case ST_CARRY_WEIGHT:
                str = Str::FormatBuf( "%d", val / 1000 );
                break;
            case ST_NORMAL_RESIST:
            case ST_CRITICAL_CHANCE:
                str = Str::FormatBuf( "%d%%", val );
                break;
            default:
                str = Str::FormatBuf( "%d", val );
                break;
        }
        SprMngr.DrawStr( Rect( ChaWStatsValue, ChaX + ChaWStatsNextX * i, ChaY + ChaWStatsNextY * i ), str, FONT_FLAG_NOBREAK, COLOR_TEXT, characterFont);
    }

    // Traits text
    if( is_reg )
    {
        // Left
        for( uint i = TRAIT_BEGIN, k = 0; i < TRAIT_BEGIN + TRAIT_COUNT / 2; ++i, ++k )
            SprMngr.DrawStr( Rect( RegWTraitL, RegTraitNextX * k + ChaX, RegTraitNextY * k + ChaY ), MsgGame->GetStr( STR_PARAM_NAME_( i ) ), FONT_FLAG_NOBREAK, CHA_PARAM( i ) ? 0xFFAAAAAA : COLOR_TEXT, characterFont);

        // Right
        for( uint i = TRAIT_BEGIN + TRAIT_COUNT / 2, k = 0; i <= TRAIT_END; ++i, ++k )
            SprMngr.DrawStr( Rect( RegWTraitR, RegTraitNextX * k + ChaX, RegTraitNextY * k + ChaY ), MsgGame->GetStr( STR_PARAM_NAME_( i ) ), FONT_FLAG_NOBREAK, CHA_PARAM( i ) ? 0xFFAAAAAA : COLOR_TEXT, characterFont);
    }

    // Slider
    if( !is_reg )
    {
        SprMngr.DrawSprite( ChaPWSlider, ChaCurSkill * ChaWSkillNextX + ChaWSliderX + ChaX, ChaCurSkill * ChaWSkillNextY + ChaWSliderY + ChaY );

        switch( IfaceHold )
        {
            case IFACE_CHA_PLUS:
                SprMngr.DrawSprite( ChaPBSliderPlusDn, ChaBSliderPlus[0] + ChaCurSkill * ChaWSkillNextX + ChaX, ChaBSliderPlus[1] + ChaCurSkill * ChaWSkillNextY + ChaY );
                break;
            case IFACE_CHA_MINUS:
                SprMngr.DrawSprite( ChaPBSliderMinusDn, ChaBSliderMinus[0] + ChaCurSkill * ChaWSkillNextX + ChaX, ChaBSliderMinus[1] + ChaCurSkill * ChaWSkillNextY + ChaY );
                break;
            default:
                break;
        }
    }
    else
    {
        switch( IfaceHold )
        {
            case IFACE_REG_SPEC_PL:
                SprMngr.DrawSprite( RegPBSpecialPlusDn, RegBSpecialPlus[0] + RegCurSpecial * RegBSpecialNextX + ChaX, RegBSpecialPlus[1] + RegCurSpecial * RegBSpecialNextY + ChaY );
                break;
            case IFACE_REG_SPEC_MN:
                SprMngr.DrawSprite( RegPBSpecialMinusDn, RegBSpecialMinus[0] + RegCurSpecial * RegBSpecialNextX + ChaX, RegBSpecialMinus[1] + RegCurSpecial * RegBSpecialNextY + ChaY );
                break;
            case IFACE_REG_TAGSKILL:
                SprMngr.DrawSprite( RegPBTagSkillDn, RegBTagSkill[0] + (RegCurTagSkill - SKILL_BEGIN) * RegBTagSkillNextX + ChaX, RegBTagSkill[1] + (RegCurTagSkill - SKILL_BEGIN) * RegBTagSkillNextY + ChaY );
                break;
            default:
                break;
        }
    }
}

void FOClient::ChaRMouseDown(bool is_reg) {
	CritterCl* cr = (is_reg ? RegNewCr : Chosen);
	if (!cr)
		return;
}

void FOClient::ChaLMouseDown( bool is_reg )
{
    IfaceHold = IFACE_NONE;

    CritterCl* cr = (is_reg ? RegNewCr : Chosen);
    if( !cr )
        return;

    // Special
    for( uint i = 0, j = (uint)ChaSpecialParams.size(); i < j; i++ )
    {
        int param = ChaSpecialParams[i];
        if( is_reg )
        {
            if( IsCurInRect( RegBSpecialPlus, RegBSpecialNextX * i + ChaX, RegBSpecialNextY * i + ChaY ) )
                IfaceHold = IFACE_REG_SPEC_PL;
            if( IsCurInRect( RegBSpecialMinus, RegBSpecialNextX * i + ChaX, RegBSpecialNextY * i + ChaY ) )
                IfaceHold = IFACE_REG_SPEC_MN;
            if( IfaceHold )
            {
                RegCurSpecial = i;
                goto label_DrawSpecial;
            }
        }

        if( IsCurInRect( ChaWSpecialValue, ChaX + ChaWSpecialNextX * i, ChaY + ChaWSpecialNextY * i ) ||
            IsCurInRect( ChaWSpecialLevel, ChaX + ChaWSpecialNextX * i, ChaY + ChaWSpecialNextY * i ) ||
            IsCurInRect( ChaWSpecialText, ChaX + ChaWSpecialNextX * i, ChaY + ChaWSpecialNextY * i ) )
        {
label_DrawSpecial:
            ChaSkilldexPic = SKILLDEX_PARAM( param );
            Str::Copy( ChaName, MsgGame->GetStr( STR_PARAM_NAME_( param ) ) );
            Str::Copy( ChaDesc, MsgGame->GetStr( STR_PARAM_DESC_( param ) ) );
            return;
        }
    }

    // Skills
    for( uint i = SKILL_BEGIN; i <= SKILL_END; i++ )
    {
        int offs = i - SKILL_BEGIN;
        if( is_reg && IsCurInRect( RegBTagSkill, offs * RegBTagSkillNextX + ChaX, offs * RegBTagSkillNextY + ChaY ) )
        {
            RegCurTagSkill = i;
            IfaceHold = IFACE_REG_TAGSKILL;
            goto label_DrawSkill;
        }

        if( IsCurInRect( ChaWSkillName, ChaX + ChaWSkillNextX * offs, ChaY + ChaWSkillNextY * offs ) || IsCurInRect( ChaWSkillValue, ChaX + ChaWSkillNextX * offs, ChaY + ChaWSkillNextY * offs ) )
        {
label_DrawSkill:
            ChaSkilldexPic = SKILLDEX_PARAM( i );
            Str::Copy( ChaName, MsgGame->GetStr( STR_PARAM_NAME_( i ) ) );
            Str::Copy( ChaDesc, MsgGame->GetStr( STR_PARAM_DESC_( i ) ) );
            ChaCurSkill = offs;
            return;
        }
    }

    // Damage
    // Life
    if( IsCurInRect( ChaWDmgLife, ChaX, ChaY ) )
    {
        ChaSkilldexPic = SKILLDEX_PARAM( ST_MAX_LIFE );
        Str::Copy( ChaName, MsgGame->GetStr( STR_PARAM_NAME_( ST_MAX_LIFE ) ) );
        Str::Copy( ChaDesc, MsgGame->GetStr( STR_PARAM_DESC_( ST_MAX_LIFE ) ) );
        return;
    }

    // Body damages
    for( uint i = DAMAGE_BEGIN; i <= DAMAGE_END; ++i )
    {
        int offs = i - DAMAGE_BEGIN;
        if( IsCurInRect( ChaWDmg, ChaX + ChaWDmgNextX * offs, ChaY + ChaWDmgNextY * offs ) )
        {
            ChaSkilldexPic = SKILLDEX_PARAM( i );
            Str::Copy( ChaName, MsgGame->GetStr( STR_PARAM_NAME_( i ) ) );
            Str::Copy( ChaDesc, MsgGame->GetStr( STR_PARAM_DESC_( i ) ) );
            return;
        }
    }

    // Sec. Stats
    for( int i = 0; i < ShowStatsCnt; ++i )
    {
        if( IsCurInRect( ChaWStatsName, ChaX + ChaWStatsNextX * i, ChaY + ChaWStatsNextY * i ) ||
            IsCurInRect( ChaWStatsValue, ChaX + ChaWStatsNextX * i, ChaY + ChaWStatsNextY * i ) )
        {
            ChaSkilldexPic = SKILLDEX_PARAM( ShowStats[i] );
            Str::Copy( ChaName, MsgGame->GetStr( STR_PARAM_NAME_( ShowStats[i] ) ) );
            Str::Copy( ChaDesc, MsgGame->GetStr( STR_PARAM_DESC_( ShowStats[i] ) ) );
            return;
        }
    }

    // Traits
    if( is_reg )
    {
        uint i, k;
        // Left button
        for( i = TRAIT_BEGIN, k = 0; i < TRAIT_BEGIN + TRAIT_COUNT / 2; ++i, ++k )
            if( IsCurInRect( RegBTraitL, RegTraitNextX * k + ChaX, RegTraitNextY * k + ChaY ) )
            {
                IfaceHold = IFACE_REG_TRAIT_L;
                goto label_DrawTrait;
            }
        // Right button
        for( i = TRAIT_BEGIN + TRAIT_COUNT / 2, k = 0; i <= TRAIT_END; ++i, ++k )
            if( IsCurInRect( RegBTraitR, RegTraitNextX * k + ChaX, RegTraitNextY * k + ChaY ) )
            {
                IfaceHold = IFACE_REG_TRAIT_R;
                goto label_DrawTrait;
            }
        // Left text
        for( i = TRAIT_BEGIN, k = 0; i < TRAIT_BEGIN + TRAIT_COUNT / 2; ++i, ++k )
            if( IsCurInRect( RegWTraitL, RegTraitNextX * k + ChaX, RegTraitNextY * k + ChaY ) )
                goto label_DrawTrait;
        // Right text
        for( i = TRAIT_BEGIN + TRAIT_COUNT / 2, k = 0; i <= TRAIT_END; ++i, ++k )
            if( IsCurInRect( RegWTraitR, RegTraitNextX * k + ChaX, RegTraitNextY * k + ChaY ) )
                goto label_DrawTrait;

        if( 0 )
        {
label_DrawTrait:
            RegTraitNum = k;
            ChaSkilldexPic = SKILLDEX_PARAM( i );
            Str::Copy( ChaName, MsgGame->GetStr( STR_PARAM_NAME_( i ) ) );
            Str::Copy( ChaDesc, MsgGame->GetStr( STR_PARAM_DESC_( i ) ) );
            return;
        }
    }

    // Switch
    if( !is_reg )
    {
        // 3 Buttons
        if( IsCurInRect( ChaBSwitch, ChaX, ChaY ) && SprMngr.IsPixNoTransp( ChaPBSwitchMask->GetCurSprId(), GameOpt.MouseX - ChaX - ChaBSwitch[0], GameOpt.MouseY - ChaY - ChaBSwitch[1], false ) )
        {
            int sw = (GameOpt.MouseX - ChaX - ChaBSwitch[0]) / ( (ChaBSwitch[2] - ChaBSwitch[0]) / 3 );
            switch( sw )
            {
                case 0:
                    ChaCurSwitch = CHA_SWITCH_PERKS;
                    Str::Copy( ChaName, MsgGame->GetStr( STR_SWITCH_PERKS_NAME ) );
                    Str::Copy( ChaDesc, MsgGame->GetStr( STR_PERKS_DESC ) );
                    ChaSkilldexPic = SKILLDEX_PERKS;
                    break;
                case 1:
                    ChaCurSwitch = CHA_SWITCH_KARMA;
                    Str::Copy( ChaName, MsgGame->GetStr( STR_SWITCH_KARMA_NAME ) );
                    Str::Copy( ChaDesc, MsgGame->GetStr( STR_KARMA_DESC ) );
                    ChaSkilldexPic = SKILLDEX_KARMA;
                    break;
                case 2:
                    ChaCurSwitch = CHA_SWITCH_KILLS;
                    Str::Copy( ChaName, MsgGame->GetStr( STR_SWITCH_KILLS_NAME ) );
                    Str::Copy( ChaDesc, MsgGame->GetStr( STR_KILLS_DESC ) );
                    ChaSkilldexPic = SKILLDEX_KILLS;
                    break;
                default:
                    break;
            }
            return;
        }

        if( IsCurInRect( ChaTSwitch, ChaX, ChaY ) )
        {
            SwitchElementVec& text = ChaSwitchText[ChaCurSwitch];
            int scroll = ChaSwitchScroll[ChaCurSwitch];
            int cur_line = scroll + (GameOpt.MouseY - ChaTSwitch[1] - ChaY) / 11;
            if( cur_line < (int)text.size() )
            {
                SwitchElement& e = text[cur_line];
                ChaSkilldexPic = e.PictureId;
                Str::Copy( ChaName, MsgGame->GetStr( e.NameStrNum ) );
                if( ChaCurSwitch == CHA_SWITCH_PERKS )
                    Str::Append( ChaName, e.Addon );
                Str::Copy( ChaDesc, MsgGame->GetStr( e.DescStrNum ) );
                return;
            }
        }
    }

    // Holds
    if( !is_reg && IsCurInRect( ChaWLevel, ChaX, ChaY ) )
    {
        ChaSkilldexPic = SKILLDEX_PARAM( ST_LEVEL );
        Str::Copy( ChaName, MsgGame->GetStr( STR_PARAM_NAME_( ST_LEVEL ) ) );
        Str::Copy( ChaDesc, MsgGame->GetStr( STR_PARAM_DESC_( ST_LEVEL ) ) );
    }
    else if( !is_reg && IsCurInRect( ChaWExp, ChaX, ChaY ) )
    {
        ChaSkilldexPic = SKILLDEX_PARAM( ST_EXPERIENCE );
        Str::Copy( ChaName, MsgGame->GetStr( STR_PARAM_NAME_( ST_EXPERIENCE ) ) );
        Str::Copy( ChaDesc, MsgGame->GetStr( STR_PARAM_DESC_( ST_EXPERIENCE ) ) );
    }
    else if( !is_reg && IsCurInRect( ChaWNextLevel, ChaX, ChaY ) )
    {
        ChaSkilldexPic = SKILLDEX_NEXT_LEVEL;
        Str::Copy( ChaName, MsgGame->GetStr( STR_NEXT_LEVEL_NAME ) );
        Str::Copy( ChaDesc, MsgGame->GetStr( STR_NEXT_LEVEL_DESC ) );
    }
    else if( IsCurInRect( ChaBPrint, ChaX, ChaY ) )
        IfaceHold = IFACE_CHA_PRINT;
    else if( IsCurInRect( ChaBOk, ChaX, ChaY ) )
        IfaceHold = IFACE_CHA_OK;
    else if( IsCurInRect( ChaBCancel, ChaX, ChaY ) )
        IfaceHold = IFACE_CHA_CANCEL;
    else if( !is_reg && IsCurInRect( ChaBSwitchScrUp, ChaX, ChaY ) )
    {
        Timer::StartAccelerator( ACCELERATE_CHA_SW_SCRUP );
        IfaceHold = IFACE_CHA_SW_SCRUP;
    }
    else if( !is_reg && IsCurInRect( ChaBSwitchScrDn, ChaX, ChaY ) )
    {
        Timer::StartAccelerator( ACCELERATE_CHA_SW_SCRDOWN );
        IfaceHold = IFACE_CHA_SW_SCRDN;
    }
    else if( !is_reg && IsCurInRect( ChaBSliderPlus, ChaCurSkill * ChaWSkillNextX + ChaX, ChaCurSkill * ChaWSkillNextY + ChaY ) )
    {
        Timer::StartAccelerator( ACCELERATE_CHA_PLUS );
        IfaceHold = IFACE_CHA_PLUS;
    }
    else if( !is_reg && IsCurInRect( ChaBSliderMinus, ChaCurSkill * ChaWSkillNextX + ChaX, ChaCurSkill * ChaWSkillNextY + ChaY ) )
    {
        Timer::StartAccelerator( ACCELERATE_CHA_MINUS );
        IfaceHold = IFACE_CHA_MINUS;
    }
    else if( is_reg && IsCurInRect( ChaBName, ChaX, ChaY ) )
        IfaceHold = IFACE_CHA_NAME;
    else if( is_reg && IsCurInRect( ChaBAge, ChaX, ChaY ) )
        IfaceHold = IFACE_CHA_AGE;
    else if( is_reg && IsCurInRect( ChaBSex, ChaX, ChaY ) )
        IfaceHold = IFACE_CHA_SEX;
    else if( !is_reg && IsCurInRect( ChaWMain, ChaX, ChaY ) )
    {
        ChaVectX = GameOpt.MouseX - ChaX;
        ChaVectY = GameOpt.MouseY - ChaY;
        IfaceHold = IFACE_CHA_MAIN;
    }
}

void FOClient::ChaRMouseUp(bool is_reg) {
	CritterCl* cr = (is_reg ? RegNewCr : Chosen);
	if (!cr)
		return;
}

void FOClient::ChaLMouseUp( bool is_reg )
{
	CritterCl* cr = (is_reg ? RegNewCr : Chosen);
	if (!cr)
		return;

    switch( IfaceHold )
    {
        case IFACE_CHA_PRINT:
            if( !IsCurInRect( ChaBPrint, ChaX, ChaY ) )
                break;
            break;
        case IFACE_CHA_OK:
            if( !IsCurInRect( ChaBOk, ChaX, ChaY ) )
                break;
            if( is_reg )
            {
                if( RegCheckData( RegNewCr ) )
                {
                    InitNetReason = INIT_NET_REASON_REG;
                    SetCurMode( CURSOR_WAIT );
                }
            }
            else
            {
                if( ChaUnspentSkillPoints < cr->Params[ST_UNSPENT_SKILL_POINTS] )
                    Net_SendLevelUp( 0xFFFF );
                ShowScreen( CLIENT_SCREEN_NONE );
            }
            break;
        case IFACE_CHA_CANCEL:
        {
            if( !IsCurInRect( ChaBCancel, ChaX, ChaY ) )
                break;
            if( is_reg )
                ShowMainScreen( CLIENT_MAIN_SCREEN_LOGIN );
            else
                ShowScreen( CLIENT_SCREEN_NONE );
            break;
        }
        case IFACE_CHA_SW_SCRUP:
        {
            if( is_reg )
                break;
            if( !IsCurInRect( ChaBSwitchScrUp, ChaX, ChaY ) )
                break;
            if( ChaSwitchScroll[ChaCurSwitch] > 0 )
                ChaSwitchScroll[ChaCurSwitch]--;
            break;
        }
        case IFACE_CHA_SW_SCRDN:
        {
            if( is_reg )
                break;
            if( !IsCurInRect( ChaBSwitchScrDn, ChaX, ChaY ) )
                break;
            int max_lines = (ChaTSwitch[3] - ChaTSwitch[1]) / 11;
            SwitchElementVec& text = ChaSwitchText[ChaCurSwitch];
            int& scroll = ChaSwitchScroll[ChaCurSwitch];
            if( scroll + max_lines < (int)text.size() )
                scroll++;
            break;
        }
        case IFACE_CHA_PLUS:
        {
            if( is_reg )
                break;
            if( !IsCurInRect( ChaBSliderPlus, ChaCurSkill * ChaWSkillNextX + ChaX, ChaCurSkill * ChaWSkillNextY + ChaY ) )
                break;
            if( !ChaUnspentSkillPoints )
                break;

            int skill_val = cr->GetRawParam( ChaCurSkill + SKILL_BEGIN ) + ChaSkillUp[ChaCurSkill];
            if( skill_val >= MAX_SKILL_VAL )
                break;

            int need_sp = 1;
            if( skill_val > GameOpt.SkillModAdd6 )
                need_sp = 6;
            else if( skill_val > GameOpt.SkillModAdd5 )
                need_sp = 5;
            else if( skill_val > GameOpt.SkillModAdd4 )
                need_sp = 4;
            else if( skill_val > GameOpt.SkillModAdd3 )
                need_sp = 3;
            else if( skill_val > GameOpt.SkillModAdd2 )
                need_sp = 2;

            if( ChaUnspentSkillPoints < need_sp )
                break;

            ChaUnspentSkillPoints -= need_sp;
            ChaSkillUp[ChaCurSkill]++;
            if( cr->IsTagSkill( ChaCurSkill + SKILL_BEGIN ) )
                ChaSkillUp[ChaCurSkill]++;
            break;
        }
        case IFACE_CHA_MINUS:
        {
            if( is_reg )
                break;
            if( !IsCurInRect( ChaBSliderMinus, ChaCurSkill * ChaWSkillNextX + ChaX, ChaCurSkill * ChaWSkillNextY + ChaY ) )
                break;
            if( !ChaSkillUp[ChaCurSkill] )
                break;

            ChaSkillUp[ChaCurSkill]--;
            if( cr->IsTagSkill( ChaCurSkill + SKILL_BEGIN ) )
                ChaSkillUp[ChaCurSkill]--;
            int skill_val = cr->GetRawParam( ChaCurSkill + SKILL_BEGIN ) + ChaSkillUp[ChaCurSkill];

            if( skill_val > GameOpt.SkillModAdd6 )
                ChaUnspentSkillPoints += 6;
            else if( skill_val > GameOpt.SkillModAdd5 )
                ChaUnspentSkillPoints += 5;
            else if( skill_val > GameOpt.SkillModAdd4 )
                ChaUnspentSkillPoints += 4;
            else if( skill_val > GameOpt.SkillModAdd3 )
                ChaUnspentSkillPoints += 3;
            else if( skill_val > GameOpt.SkillModAdd2 )
                ChaUnspentSkillPoints += 2;
            else
                ChaUnspentSkillPoints += 1;
            break;
        }
        case IFACE_REG_SPEC_PL:
        {
            if( !is_reg )
                break;
            if( !IsCurInRect( RegBSpecialPlus, RegCurSpecial * RegBSpecialNextX + ChaX, RegCurSpecial * RegBSpecialNextY + ChaY ) )
                break;
            int cur_count = cr->Params[ChaSpecialParams[RegCurSpecial]];
            int unspent = GameOpt.StartSpecialPoints;
            for( uint i = 0, j = (uint)ChaSpecialParams.size(); i < j; i++ )
                unspent -= cr->ParamsReg[ChaSpecialParams[i]];
            if( unspent <= 0 || cur_count >= 10 )
                break;
            cr->ParamsReg[ChaSpecialParams[RegCurSpecial]]++;
            cr->GenParams();
            break;
        }
        case IFACE_REG_SPEC_MN:
        {
            if( !is_reg )
                break;
            if( !IsCurInRect( RegBSpecialMinus, RegCurSpecial * RegBSpecialNextX + ChaX, RegCurSpecial * RegBSpecialNextY + ChaY ) )
                break;
            int cur_count = cr->Params[ChaSpecialParams[RegCurSpecial]];
            if( cur_count <= 1 )
                break;
            cr->ParamsReg[ChaSpecialParams[RegCurSpecial]]--;
            cr->GenParams();
            break;
        }
        case IFACE_REG_TAGSKILL:
        {
            if( !is_reg )
                break;
            int offs = RegCurTagSkill - SKILL_BEGIN;
            if( !IsCurInRect( RegBTagSkill, offs * RegBTagSkillNextX + ChaX, offs * RegBTagSkillNextY + ChaY ) )
                break;

            int free_tag_skill = GameOpt.StartTagSkillPoints - (cr->ParamsReg[TAG_SKILL1] ? 1 : 0) - (cr->ParamsReg[TAG_SKILL2] ? 1 : 0) - (cr->ParamsReg[TAG_SKILL3] ? 1 : 0) - (cr->ParamsReg[TAG_SKILL4] ? 1 : 0);

            if( cr->ParamsReg[TAG_SKILL1] == RegCurTagSkill )
                cr->ParamsReg[TAG_SKILL1] = 0;
            else if( cr->ParamsReg[TAG_SKILL2] == RegCurTagSkill )
                cr->ParamsReg[TAG_SKILL2] = 0;
            else if( cr->ParamsReg[TAG_SKILL3] == RegCurTagSkill )
                cr->ParamsReg[TAG_SKILL3] = 0;
            else if( cr->ParamsReg[TAG_SKILL4] == RegCurTagSkill )
                cr->ParamsReg[TAG_SKILL4] = 0;
            else if( !cr->ParamsReg[TAG_SKILL1] && free_tag_skill > 0 )
                cr->ParamsReg[TAG_SKILL1] = RegCurTagSkill;
            else if( !cr->ParamsReg[TAG_SKILL2] && free_tag_skill > 0 )
                cr->ParamsReg[TAG_SKILL2] = RegCurTagSkill;
            else if( !cr->ParamsReg[TAG_SKILL3] && free_tag_skill > 0 )
                cr->ParamsReg[TAG_SKILL3] = RegCurTagSkill;
            else if( !cr->ParamsReg[TAG_SKILL4] && free_tag_skill > 0 )
                cr->ParamsReg[TAG_SKILL4] = RegCurTagSkill;

            cr->GenParams();
            break;
        }
        case IFACE_REG_TRAIT_L:
        case IFACE_REG_TRAIT_R:
        {
            if( !is_reg )
                break;
            if( IfaceHold == IFACE_REG_TRAIT_L && !IsCurInRect( RegBTraitL, RegTraitNum * RegTraitNextX + ChaX, RegTraitNum * RegTraitNextY + ChaY ) )
                break;
            if( IfaceHold == IFACE_REG_TRAIT_R && !IsCurInRect( RegBTraitR, RegTraitNum * RegTraitNextX + ChaX, RegTraitNum * RegTraitNextY + ChaY ) )
                break;

            int trait = RegTraitNum + TRAIT_BEGIN;
            if( IfaceHold == IFACE_REG_TRAIT_R )
                trait += TRAIT_COUNT / 2;

            if( cr->Params[trait] )
            {
                cr->ParamsReg[trait] = 0;
            }
            else
            {
                uint j = 0;
                for( uint i = TRAIT_BEGIN; i <= TRAIT_END; ++i )
                    if( cr->Params[i] )
                        j++;
                if( j < 2 )
                    cr->ParamsReg[trait] = 1;
            }

            cr->GenParams();
            break;
        }
        case IFACE_CHA_NAME:
            if( !is_reg || !IsCurInRect( ChaBName, ChaX, ChaY ) )
                break;
            ShowScreen( CLIENT_SCREEN_CHAR_NAME );
            return;
        case IFACE_CHA_AGE:
            if( !is_reg || !IsCurInRect( ChaBAge, ChaX, ChaY ) )
                break;
            ShowScreen( CLIENT_SCREEN_CHAR_AGE );
            return;
        case IFACE_CHA_SEX:
            if( !is_reg || !IsCurInRect( ChaBSex, ChaX, ChaY ) )
                break;
            ShowScreen( CLIENT_SCREEN_CHAR_SEX );
            return;
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::ChaMouseMove( bool is_reg )
{
	bool tooltipFound = false;
	// Special
	if (!tooltipFound) {
		for (uint i = 0, j = (uint)ChaSpecialParams.size(); i < j; i++) {
			int param = ChaSpecialParams[i];

			if (IsCurInRect(ChaWSpecialValue, ChaX + ChaWSpecialNextX * i, ChaY + ChaWSpecialNextY * i) ||
				IsCurInRect(ChaWSpecialLevel, ChaX + ChaWSpecialNextX * i, ChaY + ChaWSpecialNextY * i) ||
				IsCurInRect(ChaWSpecialText, ChaX + ChaWSpecialNextX * i, ChaY + ChaWSpecialNextY * i))
			{
				ChaSkilldexPic = SKILLDEX_PARAM(param);
				Str::Copy(ChaName, MsgGame->GetStr(STR_PARAM_NAME_(param)));
				Str::Copy(ChaDesc, MsgGame->GetStr(STR_PARAM_DESC_(param)));
				if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
					Script::SetArgUInt(i);
					Script::SetArgUInt(ChaWSpecialLevel.R + ChaX + ChaWSpecialNextX * i);
					Script::SetArgUInt(ChaWSpecialText.T + ChaY + ChaWSpecialNextY * i);
					Script::RunPrepared();
				}
				tooltipFound = true;
			}
		}
	}

	// Skills
	if (!tooltipFound) {
		for (uint i = SKILL_BEGIN; i <= SKILL_END; i++) {
			int offs = i - SKILL_BEGIN;
			if (IsCurInRect(ChaWSkillName, ChaX + ChaWSkillNextX * offs, ChaY + ChaWSkillNextY * offs)
				|| IsCurInRect(ChaWSkillValue, ChaX + ChaWSkillNextX * offs, ChaY + ChaWSkillNextY * offs))
			{
				ChaSkilldexPic = SKILLDEX_PARAM(i);
				Str::Copy(ChaName, MsgGame->GetStr(STR_PARAM_NAME_(i)));
				Str::Copy(ChaDesc, MsgGame->GetStr(STR_PARAM_DESC_(i)));
				ChaCurSkill = offs;
				if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
					Script::SetArgUInt(i);
					Script::SetArgUInt(ChaWSkillName.L + ChaX + ChaWSkillNextX * offs);
					Script::SetArgUInt(ChaWSkillName.T + ChaY + ChaWSkillNextY * offs);
					Script::RunPrepared();
				}
				tooltipFound = true;
			}
		}
	}

	// Damage
	// Life
	if (!tooltipFound) {
		if (IsCurInRect(ChaWDmgLife, ChaX, ChaY)) {
			ChaSkilldexPic = SKILLDEX_PARAM(ST_MAX_LIFE);
			Str::Copy(ChaName, MsgGame->GetStr(STR_PARAM_NAME_(ST_MAX_LIFE)));
			Str::Copy(ChaDesc, MsgGame->GetStr(STR_PARAM_DESC_(ST_MAX_LIFE)));
			if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
				Script::SetArgUInt(ST_MAX_LIFE);
				Script::SetArgUInt(ChaWDmgLife.R + ChaX);
				Script::SetArgUInt(ChaWDmgLife.T + ChaY);
				Script::RunPrepared();
			}
			tooltipFound = true;
		}
	}

	// Body damages
	if (!tooltipFound) {
		for (uint i = DAMAGE_BEGIN; i <= DAMAGE_END; ++i) {
			int offs = i - DAMAGE_BEGIN;
			if (IsCurInRect(ChaWDmg, ChaX + ChaWDmgNextX * offs, ChaY + ChaWDmgNextY * offs)) {
				ChaSkilldexPic = SKILLDEX_PARAM(i);
				Str::Copy(ChaName, MsgGame->GetStr(STR_PARAM_NAME_(i)));
				Str::Copy(ChaDesc, MsgGame->GetStr(STR_PARAM_DESC_(i)));
				if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
					Script::SetArgUInt(i);
					Script::SetArgUInt(ChaWDmg.R + ChaX + ChaWDmgNextX * offs);
					Script::SetArgUInt(ChaWDmg.T + ChaY + ChaWDmgNextY * offs);
					Script::RunPrepared();
				}
				tooltipFound = true;
			}
		}
	}

	// Sec. Stats
	if (!tooltipFound) {
		for (int i = 0; i < ShowStatsCnt; ++i) {
			if (IsCurInRect(ChaWStatsName, ChaX + ChaWStatsNextX * i, ChaY + ChaWStatsNextY * i) ||
				IsCurInRect(ChaWStatsValue, ChaX + ChaWStatsNextX * i, ChaY + ChaWStatsNextY * i))
			{
				ChaSkilldexPic = SKILLDEX_PARAM(ShowStats[i]);
				Str::Copy(ChaName, MsgGame->GetStr(STR_PARAM_NAME_(ShowStats[i])));
				Str::Copy(ChaDesc, MsgGame->GetStr(STR_PARAM_DESC_(ShowStats[i])));
				if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
					Script::SetArgUInt(ShowStats[i]);
					Script::SetArgUInt(ChaWStatsValue.R + ChaX + ChaWStatsNextX * i);
					Script::SetArgUInt(ChaWStatsName.T + ChaY + ChaWStatsNextY * i);
					Script::RunPrepared();
				}
				tooltipFound = true;
			}
		}
	}

	// Traits
	if (is_reg) {
		uint i, k;
		// Left button
		if (!tooltipFound) {
			for (i = TRAIT_BEGIN, k = 0; i < TRAIT_BEGIN + TRAIT_COUNT / 2; ++i, ++k) {
				if (IsCurInRect(RegBTraitL, RegTraitNextX * k + ChaX, RegTraitNextY * k + ChaY)) {
					RegTraitNum = k;
					ChaSkilldexPic = SKILLDEX_PARAM(i);
					Str::Copy(ChaName, MsgGame->GetStr(STR_PARAM_NAME_(i)));
					Str::Copy(ChaDesc, MsgGame->GetStr(STR_PARAM_DESC_(i)));
					if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
						Script::SetArgUInt(i);
						Script::SetArgUInt(RegBTraitR.R + ChaX + RegTraitNextX * k);
						Script::SetArgUInt(RegBTraitR.T + ChaY + RegTraitNextY * k);
						Script::RunPrepared();
					}
					tooltipFound = true;
				}
			}
		}
		// Right button
		if (!tooltipFound) {
			for (i = TRAIT_BEGIN + TRAIT_COUNT / 2, k = 0; i <= TRAIT_END; ++i, ++k) {
				if (IsCurInRect(RegBTraitR, RegTraitNextX * k + ChaX, RegTraitNextY * k + ChaY)) {
					RegTraitNum = k;
					ChaSkilldexPic = SKILLDEX_PARAM(i);
					Str::Copy(ChaName, MsgGame->GetStr(STR_PARAM_NAME_(i)));
					Str::Copy(ChaDesc, MsgGame->GetStr(STR_PARAM_DESC_(i)));
					if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
						Script::SetArgUInt(i);
						Script::SetArgUInt(RegBTraitR.R + ChaX + RegTraitNextX * k);
						Script::SetArgUInt(RegBTraitR.T + ChaY + RegTraitNextY * k);
						Script::RunPrepared();
					}
					tooltipFound = true;
				}
			}
		}
		// Left text
		if (!tooltipFound) {
			for (i = TRAIT_BEGIN, k = 0; i < TRAIT_BEGIN + TRAIT_COUNT / 2; ++i, ++k) {
				if (IsCurInRect(RegWTraitL, RegTraitNextX * k + ChaX, RegTraitNextY * k + ChaY)) {
					RegTraitNum = k;
					ChaSkilldexPic = SKILLDEX_PARAM(i);
					Str::Copy(ChaName, MsgGame->GetStr(STR_PARAM_NAME_(i)));
					Str::Copy(ChaDesc, MsgGame->GetStr(STR_PARAM_DESC_(i)));
					if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
						Script::SetArgUInt(i);
						Script::SetArgUInt(RegBTraitR.R + ChaX + RegTraitNextX * k);
						Script::SetArgUInt(RegBTraitR.T + ChaY + RegTraitNextY * k);
						Script::RunPrepared();
					}
					tooltipFound = true;
				}
			}
		}
		// Right text
		if (!tooltipFound) {
			for (i = TRAIT_BEGIN + TRAIT_COUNT / 2, k = 0; i <= TRAIT_END; ++i, ++k) {
				if (IsCurInRect(RegWTraitR, RegTraitNextX * k + ChaX, RegTraitNextY * k + ChaY)) {
					RegTraitNum = k;
					ChaSkilldexPic = SKILLDEX_PARAM(i);
					Str::Copy(ChaName, MsgGame->GetStr(STR_PARAM_NAME_(i)));
					Str::Copy(ChaDesc, MsgGame->GetStr(STR_PARAM_DESC_(i)));
					if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
						Script::SetArgUInt(i);
						Script::SetArgUInt(RegBTraitR.R + ChaX + RegTraitNextX * k);
						Script::SetArgUInt(RegBTraitR.T + ChaY + RegTraitNextY * k);
						Script::RunPrepared();
					}
					tooltipFound = true;
				}
			}
		}
	}

	// Switch (Perks/Karma/Kills)
	if (!is_reg) {
		if (!tooltipFound) {
			// 3 Buttons
			if (IsCurInRect(ChaTSwitch, ChaX, ChaY)) {
				SwitchElementVec& text = ChaSwitchText[ChaCurSwitch];
				int scroll = ChaSwitchScroll[ChaCurSwitch];
				int cur_line = scroll + (GameOpt.MouseY - ChaTSwitch[1] - ChaY) / 11;
				if (cur_line < (int)text.size()) {
					SwitchElement& e = text[cur_line];
					int perkId = e.NameStrNum > 10000 ? (e.NameStrNum / 10) % 10000 : e.NameStrNum;
					ChaSkilldexPic = e.PictureId;
					Str::Copy(ChaName, MsgGame->GetStr(e.NameStrNum));
					if (ChaCurSwitch == CHA_SWITCH_PERKS)
						Str::Append(ChaName, e.Addon);
					Str::Copy(ChaDesc, MsgGame->GetStr(e.DescStrNum));
					if (ChaCurSwitch == CHA_SWITCH_PERKS) {
						if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
							Script::SetArgUInt(perkId);
							Script::SetArgUInt(ChaTSwitch.R + ChaX);
							Script::SetArgUInt(ChaTSwitch.T + ChaY + ((GameOpt.MouseY - ChaTSwitch.T - ChaY)/11)*11);
							Script::RunPrepared();
						}
						tooltipFound = true;
					}
				}
			}
		}
	}

	if (!tooltipFound) {
		if (!is_reg && IsCurInRect(ChaWLevel, ChaX, ChaY)) {
			ChaSkilldexPic = SKILLDEX_PARAM(ST_LEVEL);
			Str::Copy(ChaName, MsgGame->GetStr(STR_PARAM_NAME_(ST_LEVEL)));
			Str::Copy(ChaDesc, MsgGame->GetStr(STR_PARAM_DESC_(ST_LEVEL)));
			if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
				Script::SetArgUInt(ST_LEVEL);
				Script::SetArgUInt(ChaWLevel.R + ChaX);
				Script::SetArgUInt(ChaWLevel.T + ChaY);
				Script::RunPrepared();
			}
			tooltipFound = true;
		} else if (!is_reg && IsCurInRect(ChaWExp, ChaX, ChaY)) {
			ChaSkilldexPic = SKILLDEX_PARAM(ST_EXPERIENCE);
			Str::Copy(ChaName, MsgGame->GetStr(STR_PARAM_NAME_(ST_EXPERIENCE)));
			Str::Copy(ChaDesc, MsgGame->GetStr(STR_PARAM_DESC_(ST_EXPERIENCE)));
			if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
				Script::SetArgUInt(ST_EXPERIENCE);
				Script::SetArgUInt(ChaWExp.R + ChaX);
				Script::SetArgUInt(ChaWExp.T + ChaY);
				Script::RunPrepared();
			}
			tooltipFound = true;
		} else if (!is_reg && IsCurInRect(ChaWNextLevel, ChaX, ChaY)) {
			ChaSkilldexPic = SKILLDEX_NEXT_LEVEL;
			Str::Copy(ChaName, MsgGame->GetStr(STR_NEXT_LEVEL_NAME));
			Str::Copy(ChaDesc, MsgGame->GetStr(STR_NEXT_LEVEL_DESC));
			if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
				Script::SetArgUInt(SKILLDEX_NEXT_LEVEL);
				Script::SetArgUInt(ChaWNextLevel.R + ChaX);
				Script::SetArgUInt(ChaWNextLevel.T + ChaY);
				Script::RunPrepared();
			}
			tooltipFound = true;
		}
	}


	//	disable active tooltip when mouse not over anything interesting
	if (!tooltipFound) {
		if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
			Script::SetArgUInt(UINT_MAX);
			Script::SetArgUInt(0);
			Script::SetArgUInt(0);
			Script::RunPrepared();
		}
	}

	if( IfaceHold != IFACE_CHA_MAIN )
        return;

    ChaX = GameOpt.MouseX - ChaVectX;
    ChaY = GameOpt.MouseY - ChaVectY;

    if( ChaX < 0 )
        ChaX = 0;
    if( ChaX + ChaWMain[2] > MODE_WIDTH )
        ChaX = MODE_WIDTH - ChaWMain[2];
    if( ChaY < 0 )
        ChaY = 0;
    if( ChaY + ChaWMain[3] > MODE_HEIGHT )
        ChaY = MODE_HEIGHT - ChaWMain[3];
}

// ==============================================================================================================================
// ******************************************************************************************************************************
// ==============================================================================================================================

void FOClient::ChaNameDraw()
{
    bool is_reg = IsMainScreen( CLIENT_MAIN_SCREEN_REGISTRATION );
    CritterCl* cr = (is_reg ? RegNewCr : Chosen);
    if( !cr )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
        return;
    }

    SprMngr.DrawSprite( ChaNameMainPic, ChaNameX, ChaNameY );

    SprMngr.DrawStr( Rect( ChaNameWNameText, ChaNameX, ChaNameY ), MsgGame->GetStr( STR_CHA_NAME_NAME ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( ChaNameWName, ChaNameX, ChaNameY ), cr->GetName(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, IfaceHold == IFACE_CHA_NAME_NAME ? COLOR_TEXT_LGREEN : COLOR_TEXT_DGREEN, characterFont);

    {
        SprMngr.DrawStr( Rect( ChaNameWPassText, ChaNameX, ChaNameY ), MsgGame->GetStr( STR_CHA_NAME_PASS ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
        SprMngr.DrawStr( Rect( ChaNameWPass, ChaNameX, ChaNameY ), cr->GetPass(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, IfaceHold == IFACE_CHA_NAME_PASS ? COLOR_TEXT_LGREEN : COLOR_TEXT_DGREEN, characterFont);
    }
}

void FOClient::ChaNameLMouseDown()
{
    IfaceHold = IFACE_NONE;

    AnyFrames* anim = (ChaNameMainPic);
    if( !IsCurInRectNoTransp( anim->GetCurSprId(), ChaNameWMain, ChaX, ChaY ) )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
        return;
    }

    if( !IsMainScreen( CLIENT_MAIN_SCREEN_REGISTRATION ) )
        return;

    if( IsCurInRect( ChaNameWName, ChaNameX, ChaNameY ) )
        IfaceHold = IFACE_CHA_NAME_NAME;
    else if( IsCurInRect( ChaNameWPass, ChaNameX, ChaNameY ) )
        IfaceHold = IFACE_CHA_NAME_PASS;
}

void FOClient::ChaNameKeyDown( uint8 dik, const char* dik_text )
{
    if( !IsMainScreen( CLIENT_MAIN_SCREEN_REGISTRATION ) || !RegNewCr )
        return;

    if( dik == DIK_TAB )
    {
        switch( IfaceHold )
        {
            case IFACE_CHA_NAME_NAME:
                IfaceHold = IFACE_CHA_NAME_PASS;
                return;
            case IFACE_CHA_NAME_PASS:
                IfaceHold = IFACE_CHA_NAME_NAME;
                return;
            default:
                IfaceHold = IFACE_CHA_NAME_NAME;
                return;
        }
    }

    if( dik == DIK_RETURN || dik == DIK_NUMPADENTER )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
        return;
    }

    switch( IfaceHold )
    {
        case IFACE_CHA_NAME_NAME:
        {
            string tmp_str = RegNewCr->Name.c_std_str();
            Keyb::GetChar( dik, dik_text, tmp_str, NULL, min( GameOpt.MaxNameLength, (uint)MAX_NAME ), KIF_NO_SPEC_SYMBOLS );
            RegNewCr->Name = tmp_str;
            break;
        }
        case IFACE_CHA_NAME_PASS:
        {
            Keyb::GetChar( dik, dik_text, RegNewCr->Pass, NULL, min( GameOpt.MaxNameLength, (uint)MAX_NAME ), KIF_NO_SPEC_SYMBOLS );
            break;
        }
        default:
            break;
    }
}

// ==============================================================================================================================
// ******************************************************************************************************************************
// ==============================================================================================================================

void FOClient::ChaAgeDraw()
{
    SprMngr.DrawSprite( ChaAgePic, ChaAgeX, ChaAgeY );

    switch( IfaceHold )
    {
        case IFACE_CHA_AGE_UP:
            SprMngr.DrawSprite( ChaAgeBUpDn, ChaAgeBUp[0] + ChaAgeX, ChaAgeBUp[1] + ChaAgeY );
            break;
        case IFACE_CHA_AGE_DOWN:
            SprMngr.DrawSprite( ChaAgeBDownDn, ChaAgeBDown[0] + ChaAgeX, ChaAgeBDown[1] + ChaAgeY );
            break;
        default:
            break;
    }

    if( !IsMainScreen( CLIENT_MAIN_SCREEN_REGISTRATION ) || !RegNewCr )
        return;
    char str[16];
    Str::Format( str, "%02d", RegNewCr->ParamsReg[ST_AGE] );
    SprMngr.DrawStr( Rect( ChaAgeWAge, ChaAgeX, ChaAgeY ), str, FONT_FLAG_NOBREAK, COLOR_IFACE, FONT_TYPE_BIG_NUM );
}

void FOClient::ChaAgeLMouseDown()
{
    IfaceHold = IFACE_NONE;

    if( !IsCurInRect( ChaAgeWMain, ChaX, ChaY ) )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
        return;
    }

    if( IsCurInRect( ChaAgeBUp, ChaAgeX, ChaAgeY ) )
    {
        Timer::StartAccelerator( ACCELERATE_CHA_AGE_UP );
        IfaceHold = IFACE_CHA_AGE_UP;
    }
    else if( IsCurInRect( ChaAgeBDown, ChaAgeX, ChaAgeY ) )
    {
        Timer::StartAccelerator( ACCELERATE_CHA_AGE_DOWN );
        IfaceHold = IFACE_CHA_AGE_DOWN;
    }
}

void FOClient::ChaAgeLMouseUp()
{
    switch( IfaceHold )
    {
        case IFACE_CHA_AGE_UP:
            if( !IsCurInRect( ChaAgeBUp, ChaAgeX, ChaAgeY ) )
                break;
            if( !RegNewCr )
                break;
            if( RegNewCr->ParamsReg[ST_AGE] >= MAX_AGE )
                RegNewCr->ParamsReg[ST_AGE] = MIN_AGE;
            else
                RegNewCr->ParamsReg[ST_AGE]++;
            RegNewCr->GenParams();
        case IFACE_CHA_AGE_DOWN:
            if( !IsCurInRect( ChaAgeBDown, ChaAgeX, ChaAgeY ) )
                break;
            if( !RegNewCr )
                break;
            if( RegNewCr->ParamsReg[ST_AGE] <= MIN_AGE )
                RegNewCr->ParamsReg[ST_AGE] = MAX_AGE;
            else
                RegNewCr->ParamsReg[ST_AGE]--;
            RegNewCr->GenParams();
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
}

// ==============================================================================================================================
// ******************************************************************************************************************************
// ==============================================================================================================================

void FOClient::ChaSexDraw()
{
    SprMngr.DrawSprite( ChaSexPic, ChaSexX, ChaSexY );

    if( !RegNewCr )
        return;

    if( RegNewCr->ParamsReg[ST_GENDER] == GENDER_MALE || IfaceHold == IFACE_CHA_SEX_MALE )
        SprMngr.DrawSprite( ChaSexBMaleDn, ChaSexBMale[0] + ChaSexX, ChaSexBMale[1] + ChaSexY );
    if( RegNewCr->ParamsReg[ST_GENDER] == GENDER_FEMALE  || IfaceHold == IFACE_CHA_SEX_FEMALE )
        SprMngr.DrawSprite( ChaSexBFemaleDn, ChaSexBFemale[0] + ChaSexX, ChaSexBFemale[1] + ChaSexY );
}

void FOClient::ChaSexLMouseDown()
{
    IfaceHold = IFACE_NONE;

    if( !IsCurInRect( ChaSexWMain, ChaX, ChaY ) )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
        return;
    }

    if( IsCurInRect( ChaSexBMale, ChaSexX, ChaSexY ) )
        IfaceHold = IFACE_CHA_SEX_MALE;
    if( IsCurInRect( ChaSexBFemale, ChaSexX, ChaSexY ) )
        IfaceHold = IFACE_CHA_SEX_FEMALE;
}

void FOClient::ChaSexLMouseUp()
{
    switch( IfaceHold )
    {
        case IFACE_CHA_SEX_MALE:
            if( !IsCurInRect( ChaSexBMale, ChaSexX, ChaSexY ) )
                break;
            if( RegNewCr )
            {
                RegNewCr->ParamsReg[ST_GENDER] = GENDER_MALE;
                RegNewCr->GenParams();
            }
        case IFACE_CHA_SEX_FEMALE:
            if( !IsCurInRect( ChaSexBFemale, ChaSexX, ChaSexY ) )
                break;
            if( RegNewCr )
            {
                RegNewCr->ParamsReg[ST_GENDER] = GENDER_FEMALE;
                RegNewCr->GenParams();
            }
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
}

// ==============================================================================================================================
// ******************************************************************************************************************************
// ==============================================================================================================================

void FOClient::PerkPrepare()
{
    PerkCollection.clear();
    if( !Chosen )
        return;

    for( uint i = PERK_BEGIN; i <= PERK_END; i++ )
    {
        if( Script::PrepareContext( ClientFunctions.PerkCheck, _FUNC_, "Perk" ) )
        {
            Script::SetArgObject( Chosen );
            Script::SetArgUInt( i - (GameOpt.AbsoluteOffsets ? 0 : PERK_BEGIN) );
            if( Script::RunPrepared() && Script::GetReturnedBool() && i <= UINT16_MAX )
                PerkCollection.push_back( static_cast<uint16>( i ) );
        }
    }
}

void FOClient::PerkDraw()
{
    SprMngr.DrawSprite( PerkPMain, PerkWMain[0] + PerkX, PerkWMain[1] + PerkY );

    switch( IfaceHold )
    {
        case IFACE_PERK_SCRUP:
            SprMngr.DrawSprite( PerkPBScrUpDn, PerkBScrUp[0] + PerkX, PerkBScrUp[1] + PerkY );
            break;
        case IFACE_PERK_SCRDN:
            SprMngr.DrawSprite( PerkPBScrDnDn, PerkBScrDn[0] + PerkX, PerkBScrDn[1] + PerkY );
            break;
        case IFACE_PERK_OK:
            SprMngr.DrawSprite( PerkPBOkDn, PerkBOk[0] + PerkX, PerkBOk[1] + PerkY );
            break;
        case IFACE_PERK_CANCEL:
            SprMngr.DrawSprite( PerkPBCancelDn, PerkBCancel[0] + PerkX, PerkBCancel[1] + PerkY );
            break;
        default:
            break;
    }

    if( PerkCurPerk >= 0 )
    {
        const char* name = ConstantsManager::GetPictureName( SKILLDEX_PARAM( PerkCurPerk ) );
        if( name )
        {
            AnyFrames* anim = ResMngr.GetSkDxAnim( Str::GetHash( name ) );
            if( anim )
                SprMngr.DrawSprite( anim, PerkWPic[0] + PerkX, PerkWPic[1] + PerkY );
        }
    }

    SprMngr.DrawStr( Rect( PerkBOkText, PerkX, PerkY ), MsgGame->GetStr( STR_PERK_TAKE ), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( PerkBCancelText, PerkX, PerkY ), MsgGame->GetStr( STR_PERK_CANCEL ), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );

    for( int i = PerkScroll, j = (int)PerkCollection.size(), k = 0; i < j; i++, k++ )
    {
        if( PerkNextX && PerkNextX * (k + 1) >= PerkWPerks[2] - PerkWPerks[0] )
            break;
        if( PerkNextY && PerkNextY * (k + 1) >= PerkWPerks[3] - PerkWPerks[1] )
            break;

        uint col = COLOR_TEXT;
        if( PerkCollection[i] == PerkCurPerk )
            col = COLOR_TEXT_DGREEN;
        SprMngr.DrawStr( Rect( PerkWPerks, PerkX + PerkNextX * k, PerkY + PerkNextY * k ), MsgGame->GetStr( STR_PARAM_NAME_( PerkCollection[i] ) ), 0, col, characterFont);
    }

    if( PerkCurPerk >= 0 )
        SprMngr.DrawStr( Rect( PerkWText, PerkX, PerkY ), MsgGame->GetStr( STR_PARAM_DESC_( PerkCurPerk ) ), 0, COLOR_TEXT_BLACK, characterFont);
}

void FOClient::PerkLMouseDown()
{
    IfaceHold = IFACE_NONE;
    if( !IsCurInRect( PerkWMain, PerkX, PerkY ) )
        return;

    if( IsCurInRect( PerkWPerks, PerkX, PerkY ) )
    {
        IfaceHold = IFACE_PERK_PERKS;
        int cur_perk = -1;

        if( PerkNextX )
            cur_perk = PerkScroll + (GameOpt.MouseX - PerkWPerks[0] - PerkX) / PerkNextX;
        if( PerkNextY )
            cur_perk = PerkScroll + (GameOpt.MouseY - PerkWPerks[1] - PerkY) / PerkNextY;

        if( cur_perk >= 0 && cur_perk < (int)PerkCollection.size() )
            PerkCurPerk = PerkCollection[cur_perk];
        else
            PerkCurPerk = -1;
    }
    else if( IsCurInRect( PerkBScrUp, PerkX, PerkY ) )
    {
        Timer::StartAccelerator( ACCELERATE_PERK_SCRUP );
        IfaceHold = IFACE_PERK_SCRUP;
    }
    else if( IsCurInRect( PerkBScrDn, PerkX, PerkY ) )
    {
        Timer::StartAccelerator( ACCELERATE_PERK_SCRDOWN );
        IfaceHold = IFACE_PERK_SCRDN;
    }
    else if( IsCurInRect( PerkBOk, PerkX, PerkY ) )
        IfaceHold = IFACE_PERK_OK;
    else if( IsCurInRect( PerkBCancel, PerkX, PerkY ) )
        IfaceHold = IFACE_PERK_CANCEL;
    else
    {
        PerkVectX = GameOpt.MouseX - PerkX;
        PerkVectY = GameOpt.MouseY - PerkY;
        IfaceHold = IFACE_PERK_MAIN;
    }
}

void FOClient::PerkLMouseUp()
{
    switch( IfaceHold )
    {
        case IFACE_PERK_SCRUP:
            if( !IsCurInRect( PerkBScrUp, PerkX, PerkY ) )
                break;
            if( PerkScroll > 0 )
                PerkScroll--;
            break;
        case IFACE_PERK_SCRDN:
            if( !IsCurInRect( PerkBScrDn, PerkX, PerkY ) )
                break;
            if( PerkScroll < (int)PerkCollection.size() - 1 )
                PerkScroll++;
            break;
        case IFACE_PERK_OK:
            if( !IsCurInRect( PerkBOk, PerkX, PerkY ) )
                break;
            ShowScreen( CLIENT_SCREEN_NONE );
            if( PerkCurPerk >= 0 && PerkCurPerk <= UINT16_MAX )
                Net_SendLevelUp( static_cast<uint16>( PerkCurPerk ) );
            break;
        case IFACE_PERK_CANCEL:
            if( !IsCurInRect( PerkBCancel, PerkX, PerkY ) )
                break;
            ShowScreen( CLIENT_SCREEN_NONE );
            break;
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::PerkMouseMove()
{
	bool tooltipFound = false;
	// Perks tooltips
	if (!tooltipFound) {
		if (IsCurInRect(PerkWPerks, PerkX, PerkY)) 	{
			int cur_perk = -1;
			if (PerkNextX) {
				cur_perk = PerkScroll + (GameOpt.MouseX - PerkWPerks[0] - PerkX) / PerkNextX;
			}
			if (PerkNextY) {
				cur_perk = PerkScroll + (GameOpt.MouseY - PerkWPerks[1] - PerkY) / PerkNextY;
			}
			if (cur_perk >= 0 && cur_perk < (int)PerkCollection.size()) {
				int currentPerk = PerkCollection[cur_perk];
				ChaSkilldexPic = SKILLDEX_PARAM(currentPerk);
				Str::Copy(ChaName, MsgGame->GetStr(STR_PARAM_NAME_(currentPerk)));
				Str::Copy(ChaDesc, MsgGame->GetStr(STR_PARAM_DESC_(currentPerk)));
				if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
					Script::SetArgUInt(currentPerk);
					Script::SetArgUInt(PerkWPerks.L + PerkX + (GameOpt.MouseX - PerkWPerks[0] - PerkX) / ((PerkNextX != 0) ? PerkNextX : 1) * PerkNextX);
					Script::SetArgUInt(PerkWPerks.T + PerkY + (GameOpt.MouseY - PerkWPerks[1] - PerkY) / ((PerkNextY != 0) ? PerkNextY : 1) * PerkNextY);
					Script::RunPrepared();
				}
				tooltipFound = true;

			}
		}
	}

	//	disable active tooltip when mouse not over anything interesting
	if (!tooltipFound) {
		if (Script::PrepareContext(ClientFunctions.IfaceShowCharacterDetail, _FUNC_, "Game")) {
			Script::SetArgUInt(UINT_MAX);
			Script::SetArgUInt(0);
			Script::SetArgUInt(0);
			Script::RunPrepared();
		}
	}

    if( IfaceHold == IFACE_PERK_MAIN )
    {
        PerkX = GameOpt.MouseX - PerkVectX;
        PerkY = GameOpt.MouseY - PerkVectY;

        if( PerkX < 0 )
            PerkX = 0;
        if( PerkX + PerkWMain[2] > MODE_WIDTH )
            PerkX = MODE_WIDTH - PerkWMain[2];
        if( PerkY < 0 )
            PerkY = 0;
        if( PerkY + PerkWMain[3] > MODE_HEIGHT )
            PerkY = MODE_HEIGHT - PerkWMain[3];
    }
}
