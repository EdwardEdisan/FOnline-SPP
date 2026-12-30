#include "Core.h"

#include "Client.h"
#include "CritterType.h"
#include "GameOptions.h"
#include "ItemManager.h"
#include "Log.h"
#include "MsgStr.h"
#include "NetProtocol.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "SoundManager.h"
#include "Text.h"
#include "Timer.h"
#include "Utils.h"
#include "Window.h"
#include "ClientNetBuffer.h"

using namespace std;

void FOClient::Net_OnAddCritter( bool is_npc )
{
    uint msg_len;
    Bin >> msg_len;

    uint crid;
    uint base_type;
    Bin >> crid;
    Bin >> base_type;

    uint16 hx, hy;
    uint8  dir;
    Bin >> hx;
    Bin >> hy;
    Bin >> dir;

    uint8 cond;
    uint  anim1life, anim1ko, anim1dead;
    uint  anim2life, anim2ko, anim2dead;
    uint  flags;
    short multihex;
    Bin >> cond;
    Bin >> anim1life;
    Bin >> anim1ko;
    Bin >> anim1dead;
    Bin >> anim2life;
    Bin >> anim2ko;
    Bin >> anim2dead;
    Bin >> flags;
    Bin >> multihex;

    // Npc
    uint16 npc_pid = 0;
    uint   npc_dialog_id = 0;
    if( is_npc )
    {
        Bin >> npc_pid;
        Bin >> npc_dialog_id;
    }

    // Player
    char cl_name[UTF8_BUF_SIZE( MAX_NAME )];
    if( !is_npc )
    {
        Bin.Pop( cl_name, sizeof(cl_name) );
        cl_name[sizeof(cl_name) - 1] = 0;
    }

    // Parameters
    int    params[MAX_PARAMS];
    memzero( params, sizeof(params) );
    uint16 count, index;
    Bin >> count;
    for( uint i = 0, j = min( count, uint16( MAX_PARAMS ) ); i < j; i++ )
    {
        Bin >> index;
        Bin >> params[index < MAX_PARAMS ? index : 0];
    }

    CHECK_IN_BUFF_ERROR;

    if( !CritType::IsEnabled( base_type ) )
        base_type = DEFAULT_CRTYPE;

    if( !crid )
        WriteLogF( _FUNC_, " - CritterCl id is zero.\n" );
    else if( HexMngr.IsMapLoaded() && (hx >= HexMngr.GetMaxHexX() || hy >= HexMngr.GetMaxHexY() || dir >= DIRS_COUNT) )
        WriteLogF( _FUNC_, " - Invalid positions hx<%u>, hy<%u>, dir<%u>.\n", hx, hy, dir );
    else
    {
        CritterCl* cr = new CritterCl();
        cr->Id = crid;
        cr->HexX = hx;
        cr->HexY = hy;
        cr->CrDir = dir;
        cr->Cond = cond;
        cr->Anim1Life = anim1life;
        cr->Anim1Knockout = anim1ko;
        cr->Anim1Dead = anim1dead;
        cr->Anim2Life = anim2life;
        cr->Anim2Knockout = anim2ko;
        cr->Anim2Dead = anim2dead;
        cr->Flags = flags;
        cr->Multihex = multihex;
        memcpy( cr->Params, params, sizeof(params) );

        if( is_npc )
        {
            cr->Pid = npc_pid;
            cr->Params[ST_DIALOG_ID] = npc_dialog_id;
            cr->Name = MsgDlg->GetStr( STR_NPC_NAME_( cr->Params[ST_DIALOG_ID], cr->Pid ) );
            if( MsgDlg->Count( STR_NPC_AVATAR_( cr->Params[ST_DIALOG_ID] ) ) )
                cr->Avatar = MsgDlg->GetStr( STR_NPC_AVATAR_( cr->Params[ST_DIALOG_ID] ) );
        }
        else
        {
            cr->Name = cl_name;
        }

        cr->SetBaseType( base_type );
        cr->Init();

        if( FLAG( cr->Flags, CRITTER_FLAG_CHOSEN ) )
            SetAction( CHOSEN_NONE );

        AddCritter( cr );

        if( cr->IsChosen() && !IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ) )
        {
            MoveDirs.clear();
            cr->MoveSteps.clear();
            HexMngr.FindSetCenter( cr->HexX, cr->HexY );
            cr->AnimateStay();
            SndMngr.PlayAmbient( MsgGM->GetStr( STR_MAP_AMBIENT_( HexMngr.GetCurPidMap() ) ) );
            ShowMainScreen( CLIENT_MAIN_SCREEN_GAME );
            ScreenFadeOut();
            HexMngr.RebuildLight();
        }

        const char* look = FmtCritLook( cr, CRITTER_LOOK_NAME );
        if( look )
            cr->Name = look;
        if( Script::PrepareContext( ClientFunctions.CritterIn, _FUNC_, "Game" ) )
        {
            Script::SetArgObject( cr );
            Script::RunPrepared();
        }

        for( int i = 0; i < MAX_PARAMS; i++ )
            cr->ChangeParam( i );
        cr->ProcessChangedParams();
    }
}

void FOClient::Net_OnRemoveCritter()
{
    uint       remid;
    Bin >> remid;
    CritterCl* cr = GetCritter( remid );
    if( cr )
        cr->Finish();

    if( Script::PrepareContext( ClientFunctions.CritterOut, _FUNC_, "Game" ) )
    {
        Script::SetArgObject( cr );
        Script::RunPrepared();
    }
}

void FOClient::Net_OnCritterDir()
{
    uint  crid;
    uint8 dir;
    Bin >> crid;
    Bin >> dir;

    if( dir >= DIRS_COUNT )
    {
        WriteLogF( _FUNC_, " - Invalid dir<%u>.\n", dir );
        dir = 0;
    }

    CritterCl* cr = GetCritter( crid );
    if( !cr )
        return;
    cr->SetDir( dir );
}

void FOClient::Net_OnCritterMove()
{
    uint   crid;
    uint   move_params;
    uint16 new_hx;
    uint16 new_hy;
    Bin >> crid;
    Bin >> move_params;
    Bin >> new_hx;
    Bin >> new_hy;

    if( new_hx >= HexMngr.GetMaxHexX() || new_hy >= HexMngr.GetMaxHexY() )
        return;

    CritterCl* cr = GetCritter( crid );
    if( !cr )
        return;



    cr->IsRunning = FLAG( move_params, MOVE_PARAM_RUN );

    if( cr != Chosen )
    {
        cr->MoveSteps.resize( cr->CurMoveStep > 0 ? cr->CurMoveStep : 0 );
        if( cr->CurMoveStep >= 0 )
            cr->MoveSteps.push_back( PAIR( new_hx, new_hy ) );
        for( int i = 0, j = cr->CurMoveStep + 1; i < MOVE_PARAM_STEP_COUNT; i++, j++ )
        {
            int  step = (move_params >> (i * MOVE_PARAM_STEP_BITS) ) & (MOVE_PARAM_STEP_DIR | MOVE_PARAM_STEP_ALLOW | MOVE_PARAM_STEP_DISALLOW);
            const auto dir = static_cast<uint8>( step & MOVE_PARAM_STEP_DIR );
            bool disallow = (!FLAG( step, MOVE_PARAM_STEP_ALLOW ) || FLAG( step, MOVE_PARAM_STEP_DISALLOW ) );
            if( disallow )
            {
                if( j <= 0 && (cr->GetHexX() != new_hx || cr->GetHexY() != new_hy) )
                {
                    HexMngr.TransitCritter( cr, new_hx, new_hy, true, true );
                    cr->CurMoveStep = -1;
                }
                break;
            }
            MoveHexByDir( new_hx, new_hy, dir, HexMngr.GetMaxHexX(), HexMngr.GetMaxHexY() );
            if( j < 0 )
                continue;
            cr->MoveSteps.push_back( PAIR( new_hx, new_hy ) );
        }
        cr->CurMoveStep++;

        /*if(HexMngr.IsShowTrack())
           {
                HexMngr.ClearHexTrack();
                for(int i=4;i<cr->MoveDirs.size();i++)
                {
                        UInt16Pair& step=cr->MoveDirs[i];
                        HexMngr.HexTrack[step.second][step.first]=1;
                }
                HexMngr.HexTrack[last_hy][last_hx]=2;
                HexMngr.RefreshMap();
           }*/
    }
    else
    {
        if( IsAction( CRITTER_ACTION_MOVE ) )
            EraseFrontAction();
        MoveDirs.clear();
        HexMngr.TransitCritter( cr, new_hx, new_hy, true, true );
    }
}

void FOClient::Net_OnCritterAction()
{
    uint crid;
    int  action;
    int  action_ext;
    bool is_item;
    Bin >> crid;
    Bin >> action;
    Bin >> action_ext;
    Bin >> is_item;

    CritterCl* cr = GetCritter( crid );
    if( !cr )
        return;
    cr->Action( action, action_ext, is_item ? &SomeItem : NULL, false );
}

void FOClient::Net_OnCritterKnockout()
{
    uint   crid;
    uint   anim2begin;
    uint   anim2idle;
    uint16 knock_hx;
    uint16 knock_hy;
    Bin >> crid;
    Bin >> anim2begin;
    Bin >> anim2idle;
    Bin >> knock_hx;
    Bin >> knock_hy;

    CritterCl* cr = GetCritter( crid );
    if( !cr )
        return;

    cr->Action( CRITTER_ACTION_KNOCKOUT, anim2begin, NULL, false );
    cr->Anim2Knockout = anim2idle;

    if( cr->GetHexX() != knock_hx || cr->GetHexY() != knock_hy )
    {
        // TODO: offsets
        HexMngr.TransitCritter( cr, knock_hx, knock_hy, false, true );
    }
}

void FOClient::Net_OnCritterMoveItem()
{
    uint  msg_len;
    uint  crid;
    uint8 action;
    uint8 prev_slot;
    bool  is_item;
    Bin >> msg_len;
    Bin >> crid;
    Bin >> action;
    Bin >> prev_slot;
    Bin >> is_item;

    // Slot items
    UInt8Vec               slots_data_slot;
    UIntVec                slots_data_id;
    UInt16Vec              slots_data_pid;
    vector<Item::ItemData> slots_data_data;
    uint8                  slots_data_count;
    Bin >> slots_data_count;
    for( uint8 i = 0; i < slots_data_count; i++ )
    {
        uint8          slot;
        uint           id;
        uint16         pid;
        Item::ItemData data;
        Bin >> slot;
        Bin >> id;
        Bin >> pid;
        Bin.Pop( (char*)&data, sizeof(data) );
        slots_data_slot.push_back( slot );
        slots_data_id.push_back( id );
        slots_data_pid.push_back( pid );
        slots_data_data.push_back( data );
    }

    CHECK_IN_BUFF_ERROR;

    CritterCl* cr = GetCritter( crid );
    if( !cr )
        return;

    if( cr != Chosen )
    {
        int64 prev_hash_sum = 0;
        for( auto it = cr->InvItems.begin(), end = cr->InvItems.end(); it != end; ++it )
        {
            Item* item = *it;
            prev_hash_sum += item->LightGetHash();
        }

        cr->EraseAllItems();
        cr->DefItemSlotHand->Init( ItemMngr.GetProtoItem( ITEM_DEF_SLOT ) );
        cr->DefItemSlotArmor->Init( ItemMngr.GetProtoItem( ITEM_DEF_ARMOR ) );

        for( uint8 i = 0; i < slots_data_count; i++ )
        {
            ProtoItem* proto_item = ItemMngr.GetProtoItem( slots_data_pid[i] );
            if( proto_item )
            {
                Item* item = new Item();
                item->Id = slots_data_id[i];
                item->Init( proto_item );
                item->Data = slots_data_data[i];
                item->AccCritter.Slot = slots_data_slot[i];
                cr->AddItem( item );
            }
        }

        int64 hash_sum = 0;
        for( auto it = cr->InvItems.begin(), end = cr->InvItems.end(); it != end; ++it )
        {
            Item* item = *it;
            hash_sum += item->LightGetHash();
        }
        if( hash_sum != prev_hash_sum )
            HexMngr.RebuildLight();
    }

    cr->Action( action, prev_slot, is_item ? &SomeItem : NULL, false );
}

void FOClient::Net_OnCritterItemData()
{
    uint           crid;
    uint8          slot;
    Item::ItemData data;
    memzero( &data, sizeof(data) );
    Bin >> crid;
    Bin >> slot;
    Bin.Pop( (char*)&data, sizeof(data) );

    CritterCl* cr = GetCritter( crid );
    if( !cr )
        return;

    Item* item = cr->GetItemSlot( slot );
    if( item )
    {
        uint light_hash = item->LightGetHash();
        item->Data = data;
        if( item->LightGetHash() != light_hash )
            HexMngr.RebuildLight();
    }
}

void FOClient::Net_OnCritterAnimate()
{
    uint crid;
    uint anim1;
    uint anim2;
    bool is_item;
    bool clear_sequence;
    bool delay_play;
    Bin >> crid;
    Bin >> anim1;
    Bin >> anim2;
    Bin >> is_item;
    Bin >> clear_sequence;
    Bin >> delay_play;

    CritterCl* cr = GetCritter( crid );
    if( !cr )
        return;

    if( clear_sequence )
        cr->ClearAnim();
    if( delay_play || !cr->IsAnim() )
        cr->Animate( anim1, anim2, is_item ? &SomeItem : NULL );
}

void FOClient::Net_OnCritterSetAnims()
{
    uint crid;
    int  cond;
    uint anim1;
    uint anim2;
    Bin >> crid;
    Bin >> cond;
    Bin >> anim1;
    Bin >> anim2;

    CritterCl* cr = GetCritter( crid );
    if( cr )
    {
        if( cond == 0 || cond == CRITTER_CONDITION_LIFE )
        {
            cr->Anim1Life = anim1;
            cr->Anim2Life = anim2;
        }
        else if( cond == 0 || cond == CRITTER_CONDITION_KNOCKOUT )
        {
            cr->Anim1Knockout = anim1;
            cr->Anim2Knockout = anim2;
        }
        else if( cond == 0 || cond == CRITTER_CONDITION_DEAD )
        {
            cr->Anim1Dead = anim1;
            cr->Anim2Dead = anim2;
        }
        if( !cr->IsAnim() )
            cr->AnimateStay();
    }
}

void FOClient::Net_OnCritterParam()
{
    uint   crid;
    uint16 index;
    int    value;
    Bin >> crid;
    Bin >> index;
    Bin >> value;
    if( GameOpt.DebugNet )
        AddMess( MSGBOX_GAME, Str::FormatBuf( " - crid<%u> index<%u> value<%d>.", crid, index, value ) );

    CritterCl* cr = GetCritter( crid );
    if( !cr )
        return;

    if( index < MAX_PARAMS )
    {
        cr->ChangeParam( index );
        cr->Params[index] = value;
        cr->ProcessChangedParams();
    }

    if( index >= ST_ANIM3D_LAYER_BEGIN && index <= ST_ANIM3D_LAYER_END )
    {
        if( !cr->IsAnim() )
            cr->Action( CRITTER_ACTION_REFRESH, 0, NULL, false );
    }
    else if( index == OTHER_FLAGS )
    {
        cr->Flags = value;
    }
    else if( index == OTHER_BASE_TYPE )
    {
        if( cr->Multihex < 0 && CritType::GetMultihex( cr->GetCrType() ) != CritType::GetMultihex( value ) )
        {
            HexMngr.SetMultihex( cr->GetHexX(), cr->GetHexY(), CritType::GetMultihex( cr->GetCrType() ), false );
            HexMngr.SetMultihex( cr->GetHexX(), cr->GetHexY(), CritType::GetMultihex( value ), true );
        }

        cr->SetBaseType( value );
        if( !cr->IsAnim() )
            cr->Action( CRITTER_ACTION_REFRESH, 0, NULL, false );
    }
    else if( index == OTHER_MULTIHEX )
    {
        int old_mh = cr->GetMultihex();
        if( value < SHRT_MIN || value > SHRT_MAX )
            return;
        cr->Multihex = static_cast<short>( value );
        if( old_mh != (int)cr->GetMultihex() )
        {
            HexMngr.SetMultihex( cr->GetHexX(), cr->GetHexY(), old_mh, false );
            HexMngr.SetMultihex( cr->GetHexX(), cr->GetHexY(), cr->GetMultihex(), true );
        }
    }
    else if( index == OTHER_YOU_TURN )
    {
        turnClock = { Timer::GameTick(), static_cast<uint>( value ) };
        TurnBasedCurCritterId = value ? cr->GetId() : 0;
        HexMngr.SetCritterContour( TurnBasedCurCritterId, value ? CONTOUR_CUSTOM : 0 );
    }
}

void FOClient::Net_OnCritterXY()
{
    uint   crid;
    uint16 hx;
    uint16 hy;
    uint8  dir;
    Bin >> crid;
    Bin >> hx;
    Bin >> hy;
    Bin >> dir;
    if( GameOpt.DebugNet )
        AddMess( MSGBOX_GAME, Str::FormatBuf( " - crid<%u> hx<%u> hy<%u> dir<%u>.", crid, hx, hy, dir ) );

    if( !HexMngr.IsMapLoaded() )
        return;

    CritterCl* cr = GetCritter( crid );
    if( !cr )
        return;

    if( hx >= HexMngr.GetMaxHexX() || hy >= HexMngr.GetMaxHexY() || dir >= DIRS_COUNT )
    {
        WriteLogF( _FUNC_, " - Error data, hx<%d>, hy<%d>, dir<%d>.\n", hx, hy, dir );
        return;
    }

    if( cr->GetDir() != dir )
        cr->SetDir( dir );

    if( cr->GetHexX() != hx || cr->GetHexY() != hy )
    {
        Field& f = HexMngr.GetField( hx, hy );
        if( f.Crit && f.Crit->IsFinishing() )
            EraseCritter( f.Crit->GetId() );

        HexMngr.TransitCritter( cr, hx, hy, false, true );
        cr->AnimateStay();
        if( cr == Chosen )
        {
            // Chosen->TickStart(GameOpt.Breaktime);
            Chosen->TickStart( 200 );
            // SetAction(CHOSEN_NONE);
            MoveDirs.clear();
            Chosen->MoveSteps.clear();
            RebuildLookBorders = true;
        }
    }

    cr->ZeroSteps();
}

void FOClient::Net_OnChosenParams()
{
    WriteLog( "Chosen parameters... " );

    if( !Chosen )
    {
        char buf[NETMSG_ALL_PARAMS_SIZE - sizeof(uint)];
        Bin.Pop( buf, NETMSG_ALL_PARAMS_SIZE - sizeof(uint) );
        WriteLogX( "chosen not created, skip.\n" );
        return;
    }

    // Params
    Bin.Pop( (char*)Chosen->Params, sizeof(Chosen->Params) );

    // Process
    if( Chosen->GetParam( TO_BATTLE ) )
        AnimRun( IntWCombatAnim, ANIMRUN_SET_FRM( 244 ) );
    else
        AnimRun( IntWCombatAnim, ANIMRUN_SET_FRM( 0 ) );
    if( IsScreenPresent( CLIENT_SCREEN_CHARACTER ) )
        ChaPrepareSwitch();

    // Process all changed parameters
    for( int i = 0; i < MAX_PARAMS; i++ )
        Chosen->ChangeParam( i );
    Chosen->ProcessChangedParams();

    // Animate
    if( !Chosen->IsAnim() )
        Chosen->AnimateStay();

    // Refresh borders
    RebuildLookBorders = true;

    WriteLogX( "complete\n" );
}

void FOClient::Net_OnChosenParam()
{
    uint16 index;
    int    value;
    Bin >> index;
    Bin >> value;
    if( GameOpt.DebugNet )
        AddMess( MSGBOX_GAME, Str::FormatBuf( " - index<%u> value<%d>.", index, value ) );

    // Chosen specified parameters
    if( !Chosen )
        return;

    int old_value = 0;
    if( index < MAX_PARAMS )
    {
        Chosen->ChangeParam( index );
        old_value = Chosen->Params[index];
        Chosen->Params[index] = value;
        Chosen->ProcessChangedParams();
    }

    if( index >= ST_ANIM3D_LAYER_BEGIN && index <= ST_ANIM3D_LAYER_END )
    {
        if( !Chosen->IsAnim() )
            Chosen->Action( CRITTER_ACTION_REFRESH, 0, NULL, false );
        return;
    }

    switch( index )
    {
        case ST_CURRENT_AP:
        {
            Chosen->ApRegenerationTick = 0;
			break;
        }
        case TO_BATTLE:
        {
            if( Chosen->GetParam( TO_BATTLE ) )
            {
                AnimRun( IntWCombatAnim, ANIMRUN_TO_END );
                if( AnimGetCurSprCnt( IntWCombatAnim ) == 0 )
                    SndMngr.PlaySound( SOUND_COMBAT_MODE_ON );
            }
            else
            {
                AnimRun( IntWCombatAnim, ANIMRUN_FROM_END );
                if( AnimGetCurSprCnt( IntWCombatAnim ) == AnimGetSprCount( IntWCombatAnim ) - 1 )
                    SndMngr.PlaySound( SOUND_COMBAT_MODE_OFF );
            }
            break;
        }
        case OTHER_BREAK_TIME:
        {
            if( value < 0 )
                value = 0;
            Chosen->TickStart( value );
            SetAction( CHOSEN_NONE );
            MoveDirs.clear();
            Chosen->MoveSteps.clear();
            break;
        }
        case OTHER_FLAGS:
        {
            Chosen->Flags = value;
            break;
        }
        case OTHER_BASE_TYPE:
        {
            if( Chosen->Multihex < 0 && CritType::GetMultihex( Chosen->GetCrType() ) != CritType::GetMultihex( value ) )
            {
                HexMngr.SetMultihex( Chosen->GetHexX(), Chosen->GetHexY(), CritType::GetMultihex( Chosen->GetCrType() ), false );
                HexMngr.SetMultihex( Chosen->GetHexX(), Chosen->GetHexY(), CritType::GetMultihex( value ), true );
            }

            Chosen->SetBaseType( value );
            if( !Chosen->IsAnim() )
                Chosen->Action( CRITTER_ACTION_REFRESH, 0, NULL, false );
            break;
        }
        case OTHER_MULTIHEX:
        {
            int old_mh = Chosen->GetMultihex();
            if( value < SHRT_MIN || value > SHRT_MAX )
                break;
            Chosen->Multihex = static_cast<short>( value );
            if( old_mh != (int)Chosen->GetMultihex() )
            {
                HexMngr.SetMultihex( Chosen->GetHexX(), Chosen->GetHexY(), old_mh, false );
                HexMngr.SetMultihex( Chosen->GetHexX(), Chosen->GetHexY(), Chosen->GetMultihex(), true );
            }
            break;
        }
        case OTHER_YOU_TURN:
        {
            ChosenAction.clear();
            turnClock = { Timer::GameTick(), static_cast<uint>( value ) };
            TurnBasedCurCritterId = value ? Chosen->GetId() : 0;
            HexMngr.SetCritterContour( 0, 0 );
            if( value ) FlashGameWindow();
            break;
        }
        case OTHER_CLEAR_MAP:
        {
            CritMap crits = HexMngr.GetCritters();
            for( auto it = crits.begin(), end = crits.end(); it != end; ++it )
            {
                CritterCl* cr = (*it).second;
                if( cr != Chosen )
                    EraseCritter( cr->GetId() );
            }
            ItemHexVec items = HexMngr.GetItems();
            for( auto it = items.begin(), end = items.end(); it != end; ++it )
            {
                ItemHex* item = *it;
                if( item->IsItem() )
                    HexMngr.DeleteItem( *it, true );
            }
            break;
        }
        case OTHER_TELEPORT:
        {
            uint16 hx = (value >> 16) & 0xFFFF;
            uint16 hy = value & 0xFFFF;
            if( hx < HexMngr.GetMaxHexX() && hy < HexMngr.GetMaxHexY() )
            {
                CritterCl* cr = HexMngr.GetField( hx, hy ).Crit;
                if( Chosen == cr )
                    break;
                if( !Chosen->IsDead() && cr )
                    EraseCritter( cr->GetId() );
                HexMngr.RemoveCrit( Chosen );
                Chosen->HexX = hx;
                Chosen->HexY = hy;
                HexMngr.SetCrit( Chosen );
                HexMngr.ScrollToHex( Chosen->GetHexX(), Chosen->GetHexY(), 0.1, true );
            }
            break;
        }
        default:
            break;
    }

    if( IsScreenPresent( CLIENT_SCREEN_CHARACTER ) )
        ChaPrepareSwitch();
    RebuildLookBorders = true;     // Maybe changed some parameter influencing on look borders
}

void FOClient::Net_OnCritterLexems()
{
    uint   msg_len;
    uint   critter_id;
    uint16 lexems_len;
    char   messageLexems[LEXEMS_SIZE];
    Bin >> msg_len;
    Bin >> critter_id;
    Bin >> lexems_len;

    if( lexems_len + 1 >= LEXEMS_SIZE )
    {
        WriteLogF( _FUNC_, " - Invalid lexems length<%u>, disconnect.\n", lexems_len );
        IsConnected = false;
        return;
    }

    if( lexems_len )
        Bin.Pop( messageLexems, lexems_len );
    messageLexems[lexems_len] = 0;

    CHECK_IN_BUFF_ERROR;

    CritterCl* cr = GetCritter( critter_id );
    if( cr )
    {
        cr->Lexems = messageLexems;
        const char* look = FmtCritLook( cr, CRITTER_LOOK_NAME );
        if( look )
            cr->Name = look;
    }
}
