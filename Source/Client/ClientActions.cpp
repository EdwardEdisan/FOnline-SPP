#include "Core.h"

#include "Client.h"
#include "CritterType.h"
#include "GameOptions.h"
#include "ItemManager.h"
#include "Keyboard.h"
#include "MsgStr.h"
#include "NetProtocol.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "SoundManager.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

Item* FOClient::GetTargetContItem()
{
    static Item inv_slot;
    #define TRY_SEARCH_IN_CONT( cont )                                                        \
        do { auto it = std::find( cont.begin(), cont.end(), item_id ); if( it != cont.end() ) \
                 return &(*it);                                                               \
        }                                                                                     \
        while( 0 )
    #define TRY_SEARCH_IN_SLOT( target_item )    do { if( target_item->GetId() == item_id ) { inv_slot = *target_item; return &inv_slot; } } while( 0 )

    if( !TargetSmth.IsContItem() )
        return NULL;
    uint item_id = TargetSmth.GetId();

    if( GetActiveScreen() != CLIENT_SCREEN_NONE )
    {
        switch( GetActiveScreen() )
        {
            case CLIENT_SCREEN_USE:
                TRY_SEARCH_IN_CONT( UseCont );
                break;
            case CLIENT_SCREEN_INVENTORY:
                TRY_SEARCH_IN_CONT( InvCont );
                if( Chosen )
                {
                    Item* item = Chosen->GetItem( item_id );
                    if( item )
                        TRY_SEARCH_IN_SLOT( item );
                }
                break;
            case CLIENT_SCREEN_PICKUP:
                TRY_SEARCH_IN_CONT( PupCont1 );
                TRY_SEARCH_IN_CONT( PupCont2 );
                break;
            case CLIENT_SCREEN_BARTER:
                if( TargetSmth.GetParam() == 0 )
                    TRY_SEARCH_IN_CONT( BarterCont1 );
                if( TargetSmth.GetParam() == 0 )
                    TRY_SEARCH_IN_CONT( BarterCont2 );
                if( TargetSmth.GetParam() == 1 )
                    TRY_SEARCH_IN_CONT( BarterCont1o );
                if( TargetSmth.GetParam() == 1 )
                    TRY_SEARCH_IN_CONT( BarterCont2o );
                break;
            default:
                break;
        }
    }
    TargetSmth.Clear();
    return NULL;
}

void FOClient::AddAction( bool to_front, ActionEvent act )
{
    for( auto it = ChosenAction.begin(); it != ChosenAction.end();)
    {
        ActionEvent& a = *it;
        if( a == act )
            it = ChosenAction.erase( it );
        else
            ++it;
    }

    if( to_front )
        ChosenAction.insert( ChosenAction.begin(), act );
    else
        ChosenAction.push_back( act );
}

void FOClient::SetAction( uint type_action, uint param0, uint param1, uint param2, uint param3, uint param4, uint param5 )
{
	//	temp fix, so if right click move is used, the last - not up to date pos - would not show.
	//	TODO: complete code so even on these actions, the position is updated
	if (!LegacyMouseCursor) {
		if (type_action == CHOSEN_MOVE_TO_CRITTER ||
			type_action == CHOSEN_USE_SKILL_ON_CRITTER ||
			type_action == CHOSEN_USE_SKILL_ON_ITEM ||
			type_action == CHOSEN_USE_SKILL_ON_SCENERY ||
			type_action == CHOSEN_TALK_NPC ||
			type_action == CHOSEN_PICK_ITEM ||
			type_action == CHOSEN_PICK_CRITTER)
		{
			HideSmartCursorLastPosition();
		}
	}
    SetAction( ActionEvent( type_action, param0, param1, param2, param3, param4, param5 ) );
}

void FOClient::SetAction( ActionEvent act )
{
    ChosenAction.clear();
    AddActionBack( act );
}

void FOClient::AddActionBack( uint type_action, uint param0, uint param1, uint param2, uint param3, uint param4, uint param5 )
{
    AddActionBack( ActionEvent( type_action, param0, param1, param2, param3, param4, param5 ) );
}

void FOClient::AddActionBack( ActionEvent act )
{
    AddAction( false, act );
}

void FOClient::AddActionFront( uint type_action, uint param0, uint param1, uint param2, uint param3, uint param4, uint param5 )
{
    AddAction( true, ActionEvent( type_action, param0, param1, param2, param3, param4, param5 ) );
}

void FOClient::EraseFrontAction()
{
    if( ChosenAction.size() )
        ChosenAction.erase( ChosenAction.begin() );
}

void FOClient::EraseBackAction()
{
    if( ChosenAction.size() )
        ChosenAction.pop_back();
}

bool FOClient::IsAction( uint type_action )
{
    return ChosenAction.size() && (*ChosenAction.begin() ).Type == type_action;
}

void FOClient::ChosenChangeSlot()
{
    if( !Chosen )
        return;

    if( Chosen->ItemSlotExt->GetId() )
        AddActionBack( CHOSEN_MOVE_ITEM, Chosen->ItemSlotExt->GetId(), Chosen->ItemSlotExt->GetCount(), SLOT_HAND1 );
    else if( Chosen->ItemSlotMain->GetId() )
        AddActionBack( CHOSEN_MOVE_ITEM, Chosen->ItemSlotMain->GetId(), Chosen->ItemSlotMain->GetCount(), SLOT_HAND2 );
    else
    {
        const int tree = Chosen->DefItemSlotHand->Proto->Weapon_UnarmedTree;
        ProtoItem* unarmed = tree >= 0 && tree < UINT8_MAX ? Chosen->GetUnarmedItem( static_cast<uint8>( tree + 1 ), 0 ) : NULL;
        if( !unarmed )
            unarmed = Chosen->GetUnarmedItem( 0, 0 );
        Chosen->DefItemSlotHand->Init( unarmed );
    }
}

void FOClient::WaitPing()
{
    SetCurMode( CURSOR_WAIT );
    Net_SendPing( PING_WAIT );
}

void FOClient::CrittersProcess()
{
/************************************************************************/
/* All critters                                                         */
/************************************************************************/
    for( auto it = HexMngr.GetCritters().begin(); it != HexMngr.GetCritters().end();)
    {
        CritterCl* crit = (*it).second;
        ++it;

        crit->Process();

        if( crit->IsNeedReSet() )
        {
            HexMngr.RemoveCrit( crit );
            HexMngr.SetCrit( crit );
            crit->ReSetOk();
        }

        if( !crit->IsChosen() && crit->IsNeedMove() && HexMngr.TransitCritter( crit, crit->MoveSteps[0].first, crit->MoveSteps[0].second, true, crit->CurMoveStep > 0 ) )
        {
            crit->MoveSteps.erase( crit->MoveSteps.begin() );
            crit->CurMoveStep--;
        }

        if( crit->IsFinish() )
        {
            EraseCritter( crit->GetId() );
        }
    }

/************************************************************************/
/* Chosen                                                               */
/************************************************************************/
    if( !Chosen )
        return;

    if( IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) )
    {
        // Timeout mode
        if( !Chosen->GetParam( TO_BATTLE ) && AnimGetCurSprCnt( IntWCombatAnim ) > 0 )
        {
            AnimRun( IntWCombatAnim, ANIMRUN_FROM_END );
            if( AnimGetCurSprCnt( IntWCombatAnim ) == AnimGetSprCount( IntWCombatAnim ) - 1 )
                SndMngr.PlaySound( SOUND_COMBAT_MODE_OFF );
        }

        // Roof Visible
        static int last_hx = 0;
        static int last_hy = 0;

        if( last_hx != Chosen->GetHexX() || last_hy != Chosen->GetHexY() )
        {
            last_hx = Chosen->GetHexX();
            last_hy = Chosen->GetHexY();
            HexMngr.SetSkipRoof( last_hx, last_hy );
        }

        // Hide Mode
        if( Chosen->IsRawParam( MODE_HIDE ) )
            Chosen->Alpha = 0x82;
        else
            Chosen->Alpha = 0xFF;
    }

	// Actions
	if (!Chosen->IsFree()) {
		return;
	}

    // Game pause
    if( Timer::IsGamePaused() )
        return;

    // Ap regeneration
    if( Chosen->GetParam( ST_CURRENT_AP ) < Chosen->GetParam( ST_ACTION_POINTS ) && !IsTurnBased )
    {
        uint tick = Timer::GameTick();
        if( !Chosen->ApRegenerationTick )
            Chosen->ApRegenerationTick = tick;
        else
        {
            uint delta = tick - Chosen->ApRegenerationTick;
            if( delta >= 500 )
            {
                int max_ap = Chosen->GetParam( ST_ACTION_POINTS ) * AP_DIVIDER;
                Chosen->Params[ST_CURRENT_AP] += max_ap * delta / GameOpt.ApRegeneration;
                if( Chosen->Params[ST_CURRENT_AP] > max_ap )
                    Chosen->Params[ST_CURRENT_AP] = max_ap;
                Chosen->ApRegenerationTick = tick;
            }
        }
    }
    if( Chosen->GetParam( ST_CURRENT_AP ) > Chosen->GetParam( ST_ACTION_POINTS ) )
        Chosen->Params[ST_CURRENT_AP] = Chosen->GetParam( ST_ACTION_POINTS ) * AP_DIVIDER;

    if( ChosenAction.empty() )
        return;

    if( !Chosen->IsLife() || (IsTurnBased && !IsTurnBasedMyTurn() ) )
    {
        ChosenAction.clear();
        Chosen->AnimateStay();
        return;
    }

    ActionEvent act = ChosenAction[0];
    #define CHECK_NEED_AP( need_ap )                                                                                                                                                                                                                                                                                                     \
        { if( IsTurnBased && !IsTurnBasedMyTurn() )                                                                                                                                                                                                                                                                                      \
              break; if( Chosen->GetParam( ST_ACTION_POINTS ) < (int)(need_ap) ) { AddMess( MSGBOX_GAME, FmtCombatText( STR_COMBAT_NEED_AP, need_ap ) ); break; } if( Chosen->GetParam( ST_CURRENT_AP ) < (int)(need_ap) ) { if( IsTurnBased ) { if( Chosen->GetParam( ST_CURRENT_AP ) )                                                 \
                                                                                                                                                                                                                                                     AddMess( MSGBOX_GAME, FmtCombatText( STR_COMBAT_NEED_AP, need_ap ) ); break; } else \
                                                                                                                                                                                                                                 return; }                                                                                               \
        }
    #define CHECK_NEED_REAL_AP( need_ap )                                                                                                                                                                                                                                                                                                                             \
        { if( IsTurnBased && !IsTurnBasedMyTurn() )                                                                                                                                                                                                                                                                                                                   \
              break; if( Chosen->GetParam( ST_ACTION_POINTS ) * AP_DIVIDER < (int)(need_ap) ) { AddMess( MSGBOX_GAME, FmtCombatText( STR_COMBAT_NEED_AP, (need_ap) / AP_DIVIDER ) ); break; } if( Chosen->GetRealAp() < (int)(need_ap) ) { if( IsTurnBased ) { if( Chosen->GetRealAp() )                                                                              \
                                                                                                                                                                                                                                                                   AddMess( MSGBOX_GAME, FmtCombatText( STR_COMBAT_NEED_AP, (need_ap) / AP_DIVIDER ) ); break; } else \
                                                                                                                                                                                                                                               return; } }

    // Force end move
    if( act.Type != CHOSEN_MOVE && act.Type != CHOSEN_MOVE_TO_CRITTER && MoveDirs.size() )
    {
        MoveLastHx = UINT16_MAX;
        MoveLastHy = UINT16_MAX;
        MoveDirs.clear();
        Chosen->MoveSteps.clear();
        if( !Chosen->IsAnim() )
            Chosen->AnimateStay();
        Net_SendMove( MoveDirs );
    }

    switch( act.Type )
    {
        case CHOSEN_NONE:
            break;
        case CHOSEN_MOVE_TO_CRITTER:
        case CHOSEN_MOVE:
        {
            if( act.Param[0] > UINT16_MAX || act.Param[1] > UINT16_MAX )
                break;
            uint16 hx = static_cast<uint16>( act.Param[0] );
            uint16 hy = static_cast<uint16>( act.Param[1] );
            bool   is_run = act.Param[2] != 0;
            int    cut = act.Param[3];
            bool   wait_click = act.Param[4] != 0;
            uint   start_tick = act.Param[5];

            uint16 from_hx = 0;
            uint16 from_hy = 0;
            int    ap_cost_real = 0;
            bool   skip_find = false;

            if( !HexMngr.IsMapLoaded() )
                break;

            if( act.Type == CHOSEN_MOVE_TO_CRITTER )
            {
                CritterCl* cr = GetCritter( act.Param[0] );
                if( !cr )
                    goto label_EndMove;
                hx = cr->GetHexX();
                hy = cr->GetHexY();
            }

            from_hx = Chosen->GetHexX();
            from_hy = Chosen->GetHexY();

            if( Chosen->IsDoubleOverweight() )
            {
                AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_OVERWEIGHT_TITLE ) );
                SetAction( CHOSEN_NONE );
                goto label_EndMove;
            }

            if( CheckDist( from_hx, from_hy, hx, hy, cut ) )
                goto label_EndMove;

            if( !GameOpt.RunOnCombat && Chosen->GetParam( TO_BATTLE ) )
                is_run = false;
            else if( !GameOpt.RunOnTransfer && Chosen->GetParam( TO_TRANSFER ) )
                is_run = false;
            else if( Chosen->IsDmgLeg() || Chosen->IsOverweight() )
                is_run = false;
            else if( wait_click && Timer::GameTick() - start_tick < (GameOpt.DoubleClickTime ? GameOpt.DoubleClickTime : GetDoubleClickTicks() ) )
                return;
            else if( is_run && !IsTurnBased && Chosen->GetApCostCritterMove( is_run ) > 0 && Chosen->GetRealAp() < (GameOpt.RunModMul * Chosen->GetParam( ST_ACTION_POINTS ) * AP_DIVIDER) / GameOpt.RunModDiv + GameOpt.RunModAdd )
                is_run = false;

            if( is_run && !CritType::IsCanRun( Chosen->GetCrType() ) )
                is_run = false;
            if( is_run && Chosen->IsRawParam( MODE_NO_RUN ) )
                is_run = false;

            if( !is_run && (!CritType::IsCanWalk( Chosen->GetCrType() ) || Chosen->IsRawParam( MODE_NO_WALK ) ) )
            {
                AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_CRITTER_CANT_MOVE ) );
                SetAction( CHOSEN_NONE );
                goto label_EndMove;
            }

            ap_cost_real = Chosen->GetApCostCritterMove( is_run );
            if( !(IsTurnBasedMyTurn() && Chosen->GetAllAp() >= ap_cost_real / AP_DIVIDER) )
                CHECK_NEED_REAL_AP( ap_cost_real );
            Chosen->IsRunning = is_run;

            if( hx == MoveLastHx && hy == MoveLastHy && MoveDirs.size() )
            {
                uint16 hx_ = from_hx;
                uint16 hy_ = from_hy;
                MoveHexByDir( hx_, hy_, MoveDirs[0], HexMngr.GetMaxHexX(), HexMngr.GetMaxHexY() );
                if( !HexMngr.GetField( hx_, hy_ ).IsNotPassed )
                    skip_find = true;
            }

            // Find steps
            if( !skip_find )
            {
                // MoveDirs.resize(min(MoveDirs.size(),4)); // TODO:
                MoveDirs.clear();
                if( !IsTurnBased && MoveDirs.size() )
                {
                    uint16 hx_ = from_hx;
                    uint16 hy_ = from_hy;
                    MoveHexByDir( hx_, hy_, MoveDirs[0], HexMngr.GetMaxHexX(), HexMngr.GetMaxHexY() );
                    if( !HexMngr.GetField( hx_, hy_ ).IsNotPassed )
                    {
                        for( uint i = 1; i < MoveDirs.size() && i < 4; i++ )
                            MoveHexByDir( hx_, hy_, MoveDirs[i], HexMngr.GetMaxHexX(), HexMngr.GetMaxHexY() );
                        from_hx = hx_;
                        from_hy = hy_;
                    }
                    else
                        MoveDirs.clear();
                }
                else
                    MoveDirs.clear();

                uint16 hx_ = hx;
                uint16 hy_ = hy;
                bool   result = HexMngr.CutPath( Chosen, from_hx, from_hy, hx_, hy_, cut );
                if( !result )
                {
                    int max_cut = (int)DistGame( from_hx, from_hy, hx_, hy_ );
                    if( max_cut > cut + 1 )
                        result = HexMngr.CutPath( Chosen, from_hx, from_hy, hx_, hy_, ++cut );
                    if( !result )
                        goto label_EndMove;
                }

                ChosenAction[0].Param[3] = cut;
                UInt8Vec steps;
                if( HexMngr.FindPath( Chosen, from_hx, from_hy, hx_, hy_, steps, -1 ) )
                {
                    for( uint i = 0, j = (uint)steps.size(); i < j; i++ )
                        MoveDirs.push_back( steps[i] );
                }
            }

label_EndMove:
            if( IsTurnBased && ap_cost_real > 0 && (int)MoveDirs.size() / (ap_cost_real / AP_DIVIDER) > Chosen->GetParam( ST_CURRENT_AP ) + Chosen->GetParam( ST_MOVE_AP ) )
                MoveDirs.resize( Chosen->GetParam( ST_CURRENT_AP ) + Chosen->GetParam( ST_MOVE_AP ) );
            if( !IsTurnBased && ap_cost_real > 0 && (int)MoveDirs.size() > Chosen->GetRealAp() / ap_cost_real )
                MoveDirs.resize( Chosen->GetRealAp() / ap_cost_real );
            if( MoveDirs.size() > 1 && Chosen->IsDmgTwoLeg() )
                MoveDirs.resize( 1 );

            // Transit
            if( MoveDirs.size() )
            {
                uint16 hx_ = Chosen->GetHexX();
                uint16 hy_ = Chosen->GetHexY();
                MoveHexByDir( hx_, hy_, MoveDirs[0], HexMngr.GetMaxHexX(), HexMngr.GetMaxHexY() );
                HexMngr.TransitCritter( Chosen, hx_, hy_, true, false );
                if( IsTurnBased )
                {
                    int ap_cost = ap_cost_real / AP_DIVIDER;
                    int move_ap = Chosen->GetParam( ST_MOVE_AP );
                    if( move_ap )
                    {
                        if( ap_cost > move_ap )
                        {
                            Chosen->SubMoveAp( move_ap );
                            Chosen->SubAp( ap_cost - move_ap );
                        }
                        else
                            Chosen->SubMoveAp( ap_cost );
                    }
                    else
                    {
                        Chosen->SubAp( ap_cost );
                    }
                }
                else if( Chosen->GetParam( TO_BATTLE ) )
                {
                    Chosen->Params[ST_CURRENT_AP] -= ap_cost_real;
                }
				Chosen->ApRegenerationTick = 0;
				//    To check if smart cursor is activated, if so, may not redraw to keep move-hex outline on clicked position.
				if (!LegacyMouseCursor && !SmartMouseLastClick)
					HexMngr.SetCursorPos(GameOpt.MouseX, GameOpt.MouseY, Keyb::CtrlDwn, true);
                RebuildLookBorders = true;
            }

            // Send about move
            Net_SendMove( MoveDirs );
            if( MoveDirs.size() )
                MoveDirs.erase( MoveDirs.begin() );

            // End move
            if( MoveDirs.empty() )
            {
                MoveLastHx = UINT16_MAX;
                MoveLastHy = UINT16_MAX;
                Chosen->MoveSteps.clear();
                if( !Chosen->IsAnim() )
                    Chosen->AnimateStay();
            }
            // Continue move
            else
            {
                MoveLastHx = hx;
                MoveLastHy = hy;
                Chosen->MoveSteps.resize( 1 );
                return;
            }
            break;
        }
        case CHOSEN_DIR:
        {
            int cw = act.Param[0];

            if( !HexMngr.IsMapLoaded() || (IsTurnBased && !IsTurnBasedMyTurn() ) )
                break;

            int dir = Chosen->GetDir();
            if( cw == 0 )
            {
                dir++;
                if( dir >= DIRS_COUNT )
                    dir = 0;
            }
            else
            {
                dir--;
                if( dir < 0 )
                    dir = DIRS_COUNT - 1;
            }
            Chosen->SetDir( static_cast<uint8>( dir ) );
            Net_SendDir();
			RebuildLookBorders = true;
            break;
        }
        case CHOSEN_USE_ITEM:
        {
            if( act.Param[1] > UINT16_MAX || act.Param[2] > UINT8_MAX || act.Param[4] > UINT8_MAX )
                break;
            uint   item_id = act.Param[0];
            uint16 item_pid = static_cast<uint16>( act.Param[1] );
            uint8  target_type = static_cast<uint8>( act.Param[2] );
            uint   target_id = act.Param[3];
            uint8  rate = static_cast<uint8>( act.Param[4] );
            uint   param = act.Param[5];
            uint8  use = (rate & 0xF);
            uint8  aim = (rate >> 4);

            // Find item
            Item* item = (item_id ? Chosen->GetItem( item_id ) : Chosen->DefItemSlotHand);
            if( !item )
                break;
            bool is_main_item = (item == Chosen->ItemSlotMain);

            // Check proto item
            if( !item_pid )
                item_pid = item->GetProtoId();
            ProtoItem* proto_item = ItemMngr.GetProtoItem( item_pid );
            if( !proto_item )
                break;
            if( item->GetProtoId() != item_pid )         // Unarmed proto
            {
                static Item      temp_item;
                static ProtoItem temp_proto_item;
                temp_item = *item;
                temp_proto_item = *proto_item;
                item = &temp_item;
                proto_item = &temp_proto_item;
                item->Init( proto_item );
            }

            // Find target
            CritterCl* target_cr = NULL;
            ItemHex*   target_item = NULL;
            Item*      target_item_self = NULL;
            if( target_type == TARGET_SELF )
                target_cr = Chosen;
            else if( target_type == TARGET_SELF_ITEM )
                target_item_self = Chosen->GetItem( target_id );
            else if( target_type == TARGET_CRITTER )
                target_cr = GetCritter( target_id );
            else if( target_type == TARGET_ITEM )
                target_item = GetItem( target_id );
            else if( target_type == TARGET_SCENERY )
                target_item = GetItem( target_id );
            else
                break;
            if( target_type == TARGET_CRITTER && Chosen == target_cr )
                target_type = TARGET_SELF;
            if( target_type == TARGET_SELF )
                target_id = Chosen->GetId();

            // Check
            if( target_type == TARGET_CRITTER && !target_cr )
                break;
            else if( target_type == TARGET_ITEM && !target_item )
                break;
            else if( target_type == TARGET_SCENERY && !target_item )
                break;
            if( target_type != TARGET_CRITTER && !item->GetId() )
                break;

            // Parse use
            bool is_attack = (target_type == TARGET_CRITTER && is_main_item && item->IsWeapon() && use < USE_MAX);
            bool is_reload = (target_type == TARGET_SELF_ITEM && use == USE_RELOAD && item->IsWeapon() );
            bool is_self = (target_type == TARGET_SELF || target_type == TARGET_SELF_ITEM);
            if( !is_attack && !is_reload && (IsCurMode( CURSOR_USE_ITEM ) || IsCurMode( CURSOR_USE_WEAPON ) ) )
                SetCurMode( CURSOR_DEFAULT );

            // Aim overriding
            if( is_attack && ClientFunctions.HitAim && Script::PrepareContext( ClientFunctions.HitAim, _FUNC_, "Game" ) )
            {
                uint8 new_aim = aim;
                Script::SetArgAddress( &new_aim );
                if( Script::RunPrepared() && new_aim != aim )
                {
                    aim = new_aim;
                    rate = MAKE_ITEM_MODE( use, aim );
                }
            }

            // Calculate ap cost
            const uint cost = Chosen->GetUseApCost( item, rate );
            if( cost > UINT8_MAX )
                break;
            const auto ap_cost = static_cast<uint8>( cost );

            // Check weapon
            if( is_attack )
            {
                if( !HexMngr.IsMapLoaded() )
                    break;
                if( is_self )
                    break;
                if( !item->IsWeapon() )
                    break;
                if( target_cr->IsDead() )
                    break;
                if( !Chosen->IsRawParam( MODE_UNLIMITED_AMMO ) && item->WeapGetMaxAmmoCount() && item->WeapIsEmpty() )
                {
                    SndMngr.PlaySoundType( 'W', 'O', item->Proto->Weapon_SoundId[use], '1' );
                    break;
                }
                if( item->IsTwoHands() && Chosen->IsDmgArm() )
                {
                    AddMess( MSGBOX_GAME, FmtCombatText( STR_COMBAT_NEED_DMG_ARM ) );
                    break;
                }
                if( Chosen->IsDmgTwoArm() && item->GetId() )
                {
                    AddMess( MSGBOX_GAME, FmtCombatText( STR_COMBAT_NEED_DMG_TWO_ARMS ) );
                    break;
                }
                if( item->IsDeteriorable() && item->IsBroken() )
                {
                    AddMess( MSGBOX_GAME, FmtGameText( STR_INV_WEAR_WEAPON_BROKEN ) );
                    break;
                }
            }
            else if( is_reload )
            {
                if( !is_self )
                    break;

                CHECK_NEED_AP( ap_cost );

                if( is_main_item )
                {
                    item->SetMode( USE_PRIMARY );
                    Net_SendRateItem();
                    if( GetActiveScreen() == CLIENT_SCREEN_NONE )
                        SetCurMode( CURSOR_USE_WEAPON );
                }

                if( !item->WeapGetMaxAmmoCount() )
                    break;                        // No have holder

                if( target_id == uint( -1 ) )     // Unload
                {
                    if( item->WeapIsEmpty() )
                        break;                    // Is empty
                    target_id = 0;
                }
                else if( !target_item_self )      // Reload
                {
                    if( item->WeapIsFull() )
                        break;                    // Is full
                    if( item->WeapGetAmmoCaliber() )
                    {
                        target_item_self = Chosen->GetAmmoAvialble( item );
                        if( !target_item_self )
                            break;
                        target_id = target_item_self->GetId();
                    }
                }
                else            // Load
                {
                    if( item->WeapGetAmmoCaliber() != target_item_self->AmmoGetCaliber() )
                        break;  // Different caliber
                    if( item->WeapGetAmmoPid() == target_item_self->GetProtoId() && item->WeapIsFull() )
                        break;  // Is full
                }
            }
            else                // Use
            {
                if( use != USE_USE )
                    break;
            }

            // Find Target
            if( !is_self && HexMngr.IsMapLoaded() )
            {
                uint16 hx, hy;
                if( target_cr )
                {
                    hx = target_cr->GetHexX();
                    hy = target_cr->GetHexY();
                }
                else
                {
                    hx = target_item->GetHexX();
                    hy = target_item->GetHexY();
                }

                uint max_dist = (is_attack ? Chosen->GetAttackDist() : Chosen->GetUseDist() ) + (target_cr ? target_cr->GetMultihex() : 0);

                // Target find
                bool need_move = false;
                if( is_attack )
                    need_move = !HexMngr.TraceBullet( Chosen->GetHexX(), Chosen->GetHexY(), hx, hy, max_dist, 0.0f, target_cr, false, NULL, 0, NULL, NULL, NULL, true );
                else
                    need_move = !CheckDist( Chosen->GetHexX(), Chosen->GetHexY(), hx, hy, max_dist );
                if( need_move )
                {
                    // If target too far, then move to it
                    uint dist = DistGame( Chosen->GetHexX(), Chosen->GetHexY(), hx, hy );
                    if( dist > max_dist )
                    {
                        if( IsTurnBased )
                            break;
                        bool is_run = (GameOpt.AlwaysRun && dist >= GameOpt.AlwaysRunUseDist);
                        if( target_cr )
                            SetAction( CHOSEN_MOVE_TO_CRITTER, target_cr->GetId(), 0, is_run, max_dist );
                        else
                            SetAction( CHOSEN_MOVE, hx, hy, is_run, max_dist, 0 );
                        if( HexMngr.CutPath( Chosen, Chosen->GetHexX(), Chosen->GetHexY(), hx, hy, max_dist ) )
                            AddActionBack( act );
                        return;
                    }
                    AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_FINDPATH_AIMBLOCK ) );
                    break;
                }

                // Refresh orientation
                CHECK_NEED_AP( ap_cost );
                uint8 dir = static_cast<uint8>( GetFarDir( Chosen->GetHexX(), Chosen->GetHexY(), hx, hy ) );
                if( DistGame( Chosen->GetHexX(), Chosen->GetHexY(), hx, hy ) >= 1 && Chosen->GetDir() != dir )
                {
                    Chosen->SetDir( dir );
                    Net_SendDir();
                }
            }

            // Use
            CHECK_NEED_AP( ap_cost );
			if (target_item && target_item->IsScenOrGrid()) {
				Net_SendUseItem(ap_cost, item_id, item_pid, rate, target_type, (target_item->GetHexX() << 16) | (target_item->GetHexY() & 0xFFFF), target_item->GetProtoId(), param);
			} else {
				Net_SendUseItem(ap_cost, item_id, item_pid, rate, target_type, target_id, 0, param);  // Item or critter
			}

            int usei = use;                                                                             // Avoid 'warning: comparison is always true due to limited range of data type' for GCC
			if (usei >= USE_PRIMARY && use <= USE_THIRD)
                Chosen->Action( CRITTER_ACTION_USE_WEAPON, rate, item );
            else if( use == USE_RELOAD )
                Chosen->Action( CRITTER_ACTION_RELOAD_WEAPON, 0, item );
            else
                Chosen->Action( CRITTER_ACTION_USE_ITEM, 0, item );

			//	 to allow animation canceling, AP cost will be subtracted AS side
			if (!is_attack) {
				Chosen->SubAp(ap_cost);
			}

            if( is_attack && !aim && Keyb::ShiftDwn )           // Continue battle after attack
            {
                AddActionBack( act );
                return;
            }
            break;
        }
        case CHOSEN_MOVE_ITEM:
        {
            if( act.Param[2] > UINT8_MAX )
                break;
            uint  item_id = act.Param[0];
            uint  item_count = act.Param[1];
            uint8 to_slot = static_cast<uint8>( act.Param[2] );
            bool  is_barter_cont = (act.Param[3] != 0);
            bool  is_second_try = (act.Param[4] != 0);

            Item* item = Chosen->GetItem( item_id );
            if( !item )
                break;

            uint8 from_slot = item->AccCritter.Slot;
            if( item->AccCritter.Slot != from_slot || from_slot == to_slot )
                break;
            if( to_slot != SLOT_GROUND && !CritterCl::SlotEnabled[to_slot] )
                break;

            Item* item_swap = ( (to_slot != SLOT_INV && to_slot != SLOT_GROUND) ? Chosen->GetItemSlot( to_slot ) : NULL );
            bool  allow = false;
            if( Script::PrepareContext( ClientFunctions.CritterCheckMoveItem, _FUNC_, "Game" ) )
            {
                Script::SetArgObject( Chosen );
                Script::SetArgObject( item );
                Script::SetArgUChar( to_slot );
                Script::SetArgObject( item_swap );
                if( Script::RunPrepared() )
                    allow = Script::GetReturnedBool();
            }
            if( !allow )
            {
                // Gameplay swap workaround
                if( item_swap && !is_second_try )
                {
                    // Hindering item to inventory
                    bool allow1 = false;
                    if( Script::PrepareContext( ClientFunctions.CritterCheckMoveItem, _FUNC_, "Game" ) )
                    {
                        Script::SetArgObject( Chosen );
                        Script::SetArgObject( item_swap );
                        Script::SetArgUChar( SLOT_INV );
                        Script::SetArgObject( NULL );
                        if( Script::RunPrepared() )
                            allow1 = Script::GetReturnedBool();
                    }

                    // Current item to empty slot
                    bool allow2 = false;
                    if( allow1 && Script::PrepareContext( ClientFunctions.CritterCheckMoveItem, _FUNC_, "Game" ) )
                    {
                        Script::SetArgObject( Chosen );
                        Script::SetArgObject( item );
                        Script::SetArgUChar( to_slot );
                        Script::SetArgObject( NULL );
                        if( Script::RunPrepared() )
                            allow2 = Script::GetReturnedBool();
                    }

                    // Add actions
                    if( allow1 && allow2 )
                    {
                        EraseFrontAction();
                        AddActionFront( CHOSEN_MOVE_ITEM, item_id, item_count, to_slot, is_barter_cont, true );                        // Second
                        AddActionFront( CHOSEN_MOVE_ITEM, item_swap->GetId(), item_swap->GetCount(), SLOT_INV, is_barter_cont, true ); // First
                        return;
                    }
                }
                break;
            }

            // Action points
            bool is_castling = ( (from_slot == SLOT_HAND1 && to_slot == SLOT_HAND2) || (from_slot == SLOT_HAND2 && to_slot == SLOT_HAND1) );
            int cost = (is_castling ? 0 : Chosen->GetApCostMoveItemInventory() );
            if( to_slot == SLOT_GROUND )
                cost = Chosen->GetApCostDropItem();
            if( cost < 0 || cost > UINT8_MAX )
                break;
            const auto ap_cost = static_cast<uint8>( cost );
            CHECK_NEED_AP( ap_cost );

            // Move
            if( to_slot == SLOT_GROUND )
            {
                Chosen->Action( CRITTER_ACTION_DROP_ITEM, from_slot, item );
                if( item_count < item->GetCount() )
                    item->Count_Sub( item_count );
				else {
					removeItemASCallback(item, -(float)(item->GetCount()), "CrittersProcess()");
					Chosen->EraseItem(item, true);
				}
            }
            else
            {
                if( from_slot == SLOT_HAND1 || to_slot == SLOT_HAND1 )
                    Chosen->ItemSlotMain = Chosen->DefItemSlotHand;
                if( from_slot == SLOT_HAND2 || to_slot == SLOT_HAND2 )
                    Chosen->ItemSlotExt = Chosen->DefItemSlotHand;
                if( from_slot == SLOT_ARMOR || to_slot == SLOT_ARMOR )
                    Chosen->ItemSlotArmor = Chosen->DefItemSlotArmor;

                if( to_slot == SLOT_HAND1 )
                    Chosen->ItemSlotMain = item;
                else if( to_slot == SLOT_HAND2 )
                    Chosen->ItemSlotExt = item;
                else if( to_slot == SLOT_ARMOR )
                    Chosen->ItemSlotArmor = item;
                if( item_swap )
                {
                    if( from_slot == SLOT_HAND1 )
                        Chosen->ItemSlotMain = item_swap;
                    else if( from_slot == SLOT_HAND2 )
                        Chosen->ItemSlotExt = item_swap;
                    else if( from_slot == SLOT_ARMOR )
                        Chosen->ItemSlotArmor = item_swap;
                }

                item->AccCritter.Slot = to_slot;
                if( item_swap )
                    item_swap->AccCritter.Slot = from_slot;

                Chosen->Action( CRITTER_ACTION_MOVE_ITEM, from_slot, item );
                if( item_swap )
                    Chosen->Action( CRITTER_ACTION_MOVE_ITEM_SWAP, to_slot, item_swap );
            }

            // Affect barter screen
            if( to_slot == SLOT_GROUND && is_barter_cont && IsScreenPresent( CLIENT_SCREEN_BARTER ) )
            {
                auto it = std::find( BarterCont1oInit.begin(), BarterCont1oInit.end(), item_id );
                if( it != BarterCont1oInit.end() )
                {
                    Item& item_ = *it;
                    if( item_count >= item_.GetCount() )
                        BarterCont1oInit.erase( it );
                    else
                        item_.Count_Sub( item_count );
                }
                CollectContItems();
            }

            // Light
            if( to_slot == SLOT_HAND1 || from_slot == SLOT_HAND1 )
                RebuildLookBorders = true;
            if( item->IsLight() && (to_slot == SLOT_INV || (from_slot == SLOT_INV && to_slot != SLOT_GROUND) ) )
                HexMngr.RebuildLight();

            // Notice server
            Net_SendChangeItem( ap_cost, item_id, from_slot, to_slot, item_count );

            // Spend AP
            Chosen->SubAp( ap_cost );
            break;
        }
        case CHOSEN_MOVE_ITEM_CONTAINER:
        {
            uint item_id = act.Param[0];
            uint cont = act.Param[1];
            uint count = act.Param[2];

            CHECK_NEED_AP( Chosen->GetApCostMoveItemContainer() );

            Item* item = GetContainerItem( cont == IFACE_PUP_CONT1 ? InvContInit : PupCont2Init, item_id );
            if( !item )
                break;
            if( count > item->GetCount() )
                break;

            if( cont == IFACE_PUP_CONT2 )
            {
                if( Chosen->GetFreeWeight() < (int)(item->GetWeight1st() * count) )
                {
                    AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_OVERWEIGHT ) );
                    break;
                }
                if( Chosen->GetFreeVolume() < (int)(item->GetVolume1st() * count) )
                {
                    AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_OVERVOLUME ) );
                    break;
                }
            }

            Chosen->Action( CRITTER_ACTION_OPERATE_CONTAINER, PupTransferType * 10 + (cont == IFACE_PUP_CONT2 ? 0 : 2), item );
            PupTransfer( item_id, cont, count );
            Chosen->SubAp( Chosen->GetApCostMoveItemContainer() );
            break;
        }
        case CHOSEN_TAKE_ALL:
        {
            CHECK_NEED_AP( Chosen->GetApCostMoveItemContainer() );

            if( PupCont2Init.empty() )
                break;

            uint c, w, v;
            ContainerCalcInfo( PupCont2Init, c, w, v, MAX_INT, false );
            if( Chosen->GetFreeWeight() < (int)w )
                AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_BARTER_OVERWEIGHT ) );
            else if( Chosen->GetFreeVolume() < (int)v )
                AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_BARTER_OVERSIZE ) );
            else
            {
                PupCont2Init.clear();
                PupCount = 0;
                Net_SendItemCont( PupTransferType, PupContId, PupHoldId, 0, CONTAINER_GETALL );
                Chosen->Action( CRITTER_ACTION_OPERATE_CONTAINER, PupTransferType * 10 + 1, NULL );
                Chosen->SubAp( Chosen->GetApCostMoveItemContainer() );
                CollectContItems();
            }
            break;
        }
        case CHOSEN_USE_SKILL_ON_CRITTER:
        {
            if( act.Param[0] > UINT16_MAX )
                break;
            uint16     skill = static_cast<uint16>( act.Param[0] );
            uint       crid = act.Param[1];

            CritterCl* cr = (crid ? GetCritter( crid ) : Chosen);
            if( !cr )
                break;

            if( skill == SK_STEAL && cr->IsRawParam( MODE_NO_STEAL ) )
                break;

            if( cr != Chosen && HexMngr.IsMapLoaded() )
            {
                // Check distantance
                uint dist = DistGame( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY() );
                switch( skill )
                {
                    case SK_LOCKPICK:
                    case SK_STEAL:
                    case SK_TRAPS:
                    case SK_FIRST_AID:
                    case SK_DOCTOR:
                    case SK_SCIENCE:
                    case SK_REPAIR:
                        if( dist > Chosen->GetUseDist() + cr->GetMultihex() )
                        {
                            if( IsTurnBased )
                                break;
                            bool   is_run = (GameOpt.AlwaysRun && dist >= GameOpt.AlwaysRunUseDist);
                            uint   cut_dist = Chosen->GetUseDist() + cr->GetMultihex();
                            SetAction( CHOSEN_MOVE_TO_CRITTER, cr->GetId(), 0, is_run, cut_dist );
                            uint16 hx = cr->GetHexX(), hy = cr->GetHexY();
                            if( HexMngr.CutPath( Chosen, Chosen->GetHexX(), Chosen->GetHexY(), hx, hy, cut_dist ) )
                                AddActionBack( act );
                            return;
                        }
                        break;
                    default:
                        break;
                }

                if( cr != Chosen )
                {
                    // Refresh orientation
                    CHECK_NEED_AP( Chosen->GetApCostUseSkill() );
                    uint8 dir = static_cast<uint8>( GetFarDir( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY() ) );
                    if( DistGame( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY() ) >= 1 && Chosen->GetDir() != dir )
                    {
                        Chosen->SetDir( dir );
                        Net_SendDir();
                    }
                }
            }

            CHECK_NEED_AP( Chosen->GetApCostUseSkill() );
            Chosen->Action( CRITTER_ACTION_USE_SKILL, skill - (GameOpt.AbsoluteOffsets ? 0 : SKILL_BEGIN), NULL );
            Net_SendUseSkill( skill, cr );
            Chosen->SubAp( Chosen->GetApCostUseSkill() );
            WaitPing();
            break;
        }
        case CHOSEN_USE_SKILL_ON_ITEM:
        {
            if( act.Param[1] > UINT16_MAX )
                break;
            bool   is_inv = act.Param[0] != 0;
            uint16 skill = static_cast<uint16>( act.Param[1] );
            uint   item_id = act.Param[2];

            Item*  item_action;
            if( is_inv )
            {
                Item* item = Chosen->GetItem( item_id );
                if( !item )
                    break;
                item_action = item;

                if( skill == SK_SCIENCE && item->IsHolodisk() )
                {
                    ShowScreen( CLIENT_SCREEN_INPUTBOX );
                    IboxMode = IBOX_MODE_HOLO;
                    IboxHolodiskId = item->GetId();
                    IboxTitle = GetHoloText( STR_HOLO_INFO_NAME_( item->HolodiskGetNum() ) );
                    IboxText = GetHoloText( STR_HOLO_INFO_DESC_( item->HolodiskGetNum() ) );
                    if( IboxTitle.length() > USER_HOLO_MAX_TITLE_LEN )
                        IboxTitle.resize( USER_HOLO_MAX_TITLE_LEN );
                    if( IboxText.length() > USER_HOLO_MAX_LEN )
                        IboxText.resize( USER_HOLO_MAX_LEN );
                    break;
                }

                CHECK_NEED_AP( Chosen->GetApCostUseSkill() );
                Net_SendUseSkill( skill, item );
            }
            else
            {
                ItemHex* item = HexMngr.GetItemById( item_id );
                if( !item )
                    break;
                item_action = item;

                if( HexMngr.IsMapLoaded() )
                {
                    uint dist = DistGame( Chosen->GetHexX(), Chosen->GetHexY(), item->GetHexX(), item->GetHexY() );
                    if( dist > Chosen->GetUseDist() )
                    {
                        if( IsTurnBased )
                            break;
                        bool   is_run = (GameOpt.AlwaysRun && dist >= GameOpt.AlwaysRunUseDist);
                        SetAction( CHOSEN_MOVE, item->GetHexX(), item->GetHexY(), is_run, Chosen->GetUseDist(), 0 );
                        uint16 hx = item->GetHexX(), hy = item->GetHexY();
                        if( HexMngr.CutPath( Chosen, Chosen->GetHexX(), Chosen->GetHexY(), hx, hy, Chosen->GetUseDist() ) )
                            AddActionBack( act );
                        return;
                    }

                    // Refresh orientation
                    CHECK_NEED_AP( Chosen->GetApCostUseSkill() );
                    uint8 dir = static_cast<uint8>( GetFarDir( Chosen->GetHexX(), Chosen->GetHexY(), item->GetHexX(), item->GetHexY() ) );
                    if( DistGame( Chosen->GetHexX(), Chosen->GetHexY(), item->GetHexX(), item->GetHexY() ) >= 1 && Chosen->GetDir() != dir )
                    {
                        Chosen->SetDir( dir );
                        Net_SendDir();
                    }
                }

                CHECK_NEED_AP( Chosen->GetApCostUseSkill() );
                Net_SendUseSkill( skill, item );
            }

            Chosen->Action( CRITTER_ACTION_USE_SKILL, skill - (GameOpt.AbsoluteOffsets ? 0 : SKILL_BEGIN), item_action );
            Chosen->SubAp( Chosen->GetApCostUseSkill() );
            WaitPing();
            break;
        }
        case CHOSEN_USE_SKILL_ON_SCENERY:
        {
            if( act.Param[0] > UINT16_MAX || act.Param[1] > UINT16_MAX || act.Param[2] > UINT16_MAX || act.Param[3] > UINT16_MAX )
                break;
            uint16 skill = static_cast<uint16>( act.Param[0] );
            uint16 pid = static_cast<uint16>( act.Param[1] );
            uint16 hx = static_cast<uint16>( act.Param[2] );
            uint16 hy = static_cast<uint16>( act.Param[3] );

            if( !HexMngr.IsMapLoaded() )
                break;

            ItemHex* item = HexMngr.GetItem( hx, hy, pid );
            if( !item )
                break;

            uint dist = DistGame( Chosen->GetHexX(), Chosen->GetHexY(), hx, hy );
            if( dist > Chosen->GetUseDist() )
            {
                if( IsTurnBased )
                    break;
                bool is_run = (GameOpt.AlwaysRun && dist >= GameOpt.AlwaysRunUseDist);
                SetAction( CHOSEN_MOVE, hx, hy, is_run, Chosen->GetUseDist(), 0 );
                if( HexMngr.CutPath( Chosen, Chosen->GetHexX(), Chosen->GetHexY(), hx, hy, Chosen->GetUseDist() ) )
                    AddActionBack( act );
                return;
            }

            CHECK_NEED_AP( Chosen->GetApCostUseSkill() );

            // Refresh orientation
            uint8 dir = static_cast<uint8>( GetFarDir( Chosen->GetHexX(), Chosen->GetHexY(), item->GetHexX(), item->GetHexY() ) );
            if( DistGame( Chosen->GetHexX(), Chosen->GetHexY(), item->GetHexX(), item->GetHexY() ) >= 1 && Chosen->GetDir() != dir )
            {
                Chosen->SetDir( dir );
                Net_SendDir();
            }

            Chosen->Action( CRITTER_ACTION_USE_SKILL, skill - (GameOpt.AbsoluteOffsets ? 0 : SKILL_BEGIN), item );
            Net_SendUseSkill( skill, item );
            Chosen->SubAp( Chosen->GetApCostUseSkill() );
            // WaitPing();
            break;
        }
        case CHOSEN_TALK_NPC:
        {
            uint crid = act.Param[0];

            if( !HexMngr.IsMapLoaded() )
                break;

            CritterCl* cr = GetCritter( crid );
            if( !cr )
                break;

            if( IsTurnBased )
                break;

            if( cr->IsDead() )
            {
                // TODO: AddMess Dead CritterCl
                break;
            }

            uint dist = DistGame( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY() );
            uint talk_distance = cr->GetTalkDistance() + Chosen->GetMultihex();
            if( dist > talk_distance )
            {
                if( IsTurnBased )
                    break;
                bool   is_run = (GameOpt.AlwaysRun && dist >= GameOpt.AlwaysRunUseDist);
                SetAction( CHOSEN_MOVE_TO_CRITTER, cr->GetId(), 0, is_run, talk_distance );
                uint16 hx = cr->GetHexX(), hy = cr->GetHexY();
                if( HexMngr.CutPath( Chosen, Chosen->GetHexX(), Chosen->GetHexY(), hx, hy, talk_distance ) )
                    AddActionBack( act );
                return;
            }

            if( !HexMngr.TraceBullet( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY(), talk_distance + Chosen->GetMultihex(), 0.0f, cr, false, NULL, 0, NULL, NULL, NULL, true ) )
            {
                AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_FINDPATH_AIMBLOCK ) );
                break;
            }

            // Refresh orientation
            uint8 dir = static_cast<uint8>( GetFarDir( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY() ) );
            if( DistGame( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY() ) >= 1 && Chosen->GetDir() != dir )
            {
                Chosen->SetDir( dir );
                Net_SendDir();
            }

            Net_SendTalk( true, cr->GetId(), ANSWER_BEGIN );
            WaitPing();
            break;
        }
        case CHOSEN_PICK_ITEM:
        {
            if( act.Param[0] > UINT16_MAX || act.Param[1] > UINT16_MAX || act.Param[2] > UINT16_MAX )
                break;
            uint16 pid = static_cast<uint16>( act.Param[0] );
            uint16 hx = static_cast<uint16>( act.Param[1] );
            uint16 hy = static_cast<uint16>( act.Param[2] );

            if( !HexMngr.IsMapLoaded() )
                break;

            ItemHex* item = HexMngr.GetItem( hx, hy, pid );
            if( !item )
                break;

            uint dist = DistGame( Chosen->GetHexX(), Chosen->GetHexY(), hx, hy );
            if( dist > Chosen->GetUseDist() )
            {
                if( IsTurnBased )
                    break;
                bool is_run = (GameOpt.AlwaysRun && dist >= GameOpt.AlwaysRunUseDist);
                SetAction( CHOSEN_MOVE, hx, hy, is_run, Chosen->GetUseDist(), 0 );
                if( HexMngr.CutPath( Chosen, Chosen->GetHexX(), Chosen->GetHexY(), hx, hy, Chosen->GetUseDist() ) )
                    AddActionBack( act );
                AddActionBack( act );
                return;
            }

            CHECK_NEED_AP( Chosen->GetApCostPickItem() );

            // Refresh orientation
            uint8 dir = static_cast<uint8>( GetFarDir( Chosen->GetHexX(), Chosen->GetHexY(), hx, hy ) );
            if( DistGame( Chosen->GetHexX(), Chosen->GetHexY(), hx, hy ) >= 1 && Chosen->GetDir() != dir )
            {
                Chosen->SetDir( dir );
                Net_SendDir();
            }

            Net_SendPickItem( hx, hy, pid );
            Chosen->Action( CRITTER_ACTION_PICK_ITEM, 0, item );
            Chosen->SubAp( Chosen->GetApCostPickItem() );
            // WaitPing();
            break;
        }
        case CHOSEN_PICK_CRITTER:
        {
            uint crid = act.Param[0];
            bool is_loot = (act.Param[1] == 0);

            if( !HexMngr.IsMapLoaded() )
                break;

            CritterCl* cr = GetCritter( crid );
            if( !cr )
                break;

            if( is_loot && (!cr->IsDead() || cr->IsRawParam( MODE_NO_LOOT ) ) )
                break;
            if( !is_loot && (!cr->IsLife() || cr->IsRawParam( MODE_NO_PUSH ) ) )
                break;

            uint dist = DistGame( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY() );
            uint pick_dist = Chosen->GetUseDist() + cr->GetMultihex();
            if( dist > pick_dist )
            {
                if( IsTurnBased )
                    break;
                bool   is_run = (GameOpt.AlwaysRun && dist >= GameOpt.AlwaysRunUseDist);
                SetAction( CHOSEN_MOVE_TO_CRITTER, cr->GetId(), 0, is_run, pick_dist );
                uint16 hx = cr->GetHexX(), hy = cr->GetHexY();
                if( HexMngr.CutPath( Chosen, Chosen->GetHexX(), Chosen->GetHexY(), hx, hy, pick_dist ) )
                    AddActionBack( act );
                return;
            }

            CHECK_NEED_AP( Chosen->GetApCostPickCritter() );

            // Refresh orientation
            uint8 dir = static_cast<uint8>( GetFarDir( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY() ) );
            if( DistGame( Chosen->GetHexX(), Chosen->GetHexY(), cr->GetHexX(), cr->GetHexY() ) >= 1 && Chosen->GetDir() != dir )
            {
                Chosen->SetDir( dir );
                Net_SendDir();
            }

            if( is_loot )
            {
                Net_SendPickCritter( cr->GetId(), PICK_CRIT_LOOT );
                Chosen->Action( CRITTER_ACTION_PICK_CRITTER, 0, NULL );
            }
            else if( cr->IsLife() )
            {
                Net_SendPickCritter( cr->GetId(), PICK_CRIT_PUSH );
                Chosen->Action( CRITTER_ACTION_PICK_CRITTER, 2, NULL );
            }
            Chosen->SubAp( Chosen->GetApCostPickCritter() );
            WaitPing();
            break;
        }
        case CHOSEN_WRITE_HOLODISK:
        {
            uint holodisk_id = act.Param[0];
            if( holodisk_id != IboxHolodiskId )
                break;
            Item* holo = Chosen->GetItem( IboxHolodiskId );
            if( !holo->IsHolodisk() )
                break;
            const char* old_title = GetHoloText( STR_HOLO_INFO_NAME_( holo->HolodiskGetNum() ) );
            const char* old_text = GetHoloText( STR_HOLO_INFO_DESC_( holo->HolodiskGetNum() ) );
            if( holo && IboxTitle.length() && IboxText.length() && (IboxTitle != old_title || IboxText != old_text) )
            {
                Net_SendSetUserHoloStr( holo, IboxTitle.c_str(), IboxText.c_str() );
                Chosen->Action( CRITTER_ACTION_USE_ITEM, 0, holo );
            }
            break;
        }
    }

    EraseFrontAction();
}
