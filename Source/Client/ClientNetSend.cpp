#include "Core.h"
#include "Access.h"
#include "Client.h"
#include "Crypt.h"
#include "GameOptions.h"
#include "ItemManager.h"
#include "Log.h"
#include "MsgStr.h"
#include "NetProtocol.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "Text.h"
#include "Timer.h"
#include "Utils.h"
#include "Version.h"

using namespace std;

void FOClient::Net_SendLogIn( const char* name, const char* pass )
{
    char name_[UTF8_BUF_SIZE( MAX_NAME )] = { 0 };
    char pass_[UTF8_BUF_SIZE( MAX_NAME )] = { 0 };
    if( name )
        Str::Copy( name_, name );
    if( pass )
        Str::Copy( pass_, pass );

    uint uid1 = *UID1;
    Bout << NETMSG_LOGIN;
    Bout << (uint16)FOCLASSIC_STAGE;
    Bout << (uint16)FOCLASSIC_VERSION;
    uint uid4 = *UID4;
    Bout << uid4;
    uid4 = uid1;                                                                                                                                                        // UID4

    // Begin data encrypting
    Bout.SetEncryptKey( *UID4 + NETSALT_LOGIN );
    Bin.SetEncryptKey( *UID4 - NETSALT_LOGIN );

    Bout.Push( name_, sizeof(name_) );
    Bout << uid1;
    uid4 ^= uid1 * Random( 0, 432157 ) + *UID3;                                                                                                 // UID1
    char pass_hash[PASS_HASH_SIZE];
    Crypt.ClientPassHash( name_, pass_, pass_hash );
    Bout.Push( pass_hash, PASS_HASH_SIZE );
    uint uid2 = *UID2;
    Bout << CurLang.Name;
    for( int i = 0; i < TEXTMSG_MAX; i++ )
        Bout << CurLang.Msg[i].GetHash();
    Bout << UIDXOR;                                                                                                                                                             // UID xor
    uint uid3 = *UID3;
    Bout << uid3;
    uid3 ^= uid1;
    uid1 |= uid3 / Random( 2, 53 );                                                                                                             // UID3
    Bout << uid2;
    uid3 ^= uid2;
    uid1 |= uid4 + 222 - *UID2;                                                                                                                 // UID2
    Bout << UIDOR;                                                                                                                              // UID or
    for( int i = 0; i < ITEM_TYPE_MAX; i++ )
        Bout << ItemMngr.GetProtosHash( i );
    Bout << UIDCALC;                                                                                                                            // UID uidcalc
    Bout << GameOpt.DefaultCombatMode;
    uint uid0 = *UID0;
    Bout << uid0;
    uid3 ^= uid1 + Random( 0, 53245 );
    uid1 |= uid3 + *UID0;
    uid3 ^= uid1 + uid3;
    uid1 |= uid3;                                                                                       // UID0

    char dummy[100];
    Bout.Push( dummy, 100 );

    if( name )
        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_CONN_SUCCESS ) );
}

void FOClient::Net_SendCreatePlayer( CritterCl* newcr )
{
    WriteLog( "Player registration..." );

    if( !newcr )
    {
        WriteLog( "internal error.\n" );
        return;
    }

    uint16 count = 0;
    for( int i = 0; i < MAX_PARAMS; i++ )
        if( newcr->ParamsReg[i] && CritterCl::ParamsRegEnabled[i] )
            count++;

    uint msg_len = sizeof(uint) + sizeof(msg_len) + sizeof(uint16) + UTF8_BUF_SIZE( MAX_NAME ) + PASS_HASH_SIZE + sizeof(count) + (sizeof(uint16) + sizeof(int) ) * count;

    Bout << NETMSG_REGISTER;
    Bout << msg_len;

    Bout << (uint16)FOCLASSIC_STAGE;
    Bout << (uint16)FOCLASSIC_VERSION;

    // Begin data encrypting
    Bout.SetEncryptKey( 892018 + NETSALT_REGISTER );
    Bin.SetEncryptKey( 892018 - NETSALT_REGISTER );

    Bout.Push( Str::FormatBuf( "%s", newcr->GetName() ), UTF8_BUF_SIZE( MAX_NAME ) );
    char pass_hash[PASS_HASH_SIZE];
    Crypt.ClientPassHash( newcr->GetName(), newcr->GetPass(), pass_hash );
    Bout.Push( pass_hash, PASS_HASH_SIZE );

    Bout << count;
    for( uint16 i = 0; i < MAX_PARAMS; i++ )
    {
        int val = newcr->ParamsReg[i];
        if( val && CritterCl::ParamsRegEnabled[i] )
        {
            Bout << i;
            Bout << val;
        }
    }

    WriteLog( "complete.\n" );
}

void FOClient::Net_SendText( const char* send_str, uint8 how_say )
{
    if( !send_str || !send_str[0] )
        return;

    char  str_buf[MAX_FOTEXT];
    char* str = str_buf;
    Str::Copy( str_buf, send_str );

    bool result = false;
    if( Script::PrepareContext( ClientFunctions.OutMessage, _FUNC_, "Game" ) )
    {
        int           say_type = how_say;
        ScriptString* sstr = new ScriptString( str );
        Script::SetArgObject( sstr );
        Script::SetArgAddress( &say_type );
        if( Script::RunPrepared() )
            result = Script::GetReturnedBool();
        Str::Copy( str, MAX_FOTEXT, sstr->c_str() );
        sstr->Release();
        if( say_type < 0 || say_type > UINT8_MAX )
            return;
        how_say = static_cast<uint8>( say_type );
	}

    if( !result || !str[0] )
        return;

    if( str[0] == '~' )
    {
        str++;
        Net_SendCommand( str );
        return;
    }

    static_assert( MAX_FOTEXT - 1 <= UINT16_MAX );
    const auto len = static_cast<uint16>( Str::Length( str ) );
    uint   msg_len = sizeof(uint) + sizeof(msg_len) + sizeof(how_say) + sizeof(len) + len;

    Bout << NETMSG_SEND_TEXT;
    Bout << msg_len;
    Bout << how_say;
    Bout << len;
    Bout.Push( str, len );
}

void FOClient::Net_SendCommand( char* str )
{
    struct LogCB
    {
        static void Message( const char* str )
        {
            Self->AddMess( MSGBOX_GAME, str );
        }
    };
    PackCommand( str, Bout, LogCB::Message, Chosen->Name.c_str() );
}

void FOClient::Net_SendDir()
{
    if( !Chosen )
        return;

    Bout << NETMSG_DIR;
    Bout << (uint8)Chosen->GetDir();
}

void FOClient::Net_SendMove( UInt8Vec steps )
{
    if( !Chosen )
        return;

    uint move_params = 0;
    for( uint i = 0; i < MOVE_PARAM_STEP_COUNT; i++ )
    {
        if( i + 1 >= steps.size() )
            break;                           // Send next steps

        SETFLAG( move_params, steps[i + 1] << (i * MOVE_PARAM_STEP_BITS) );
        SETFLAG( move_params, MOVE_PARAM_STEP_ALLOW << (i * MOVE_PARAM_STEP_BITS) );
    }

    if( Chosen->IsRunning )
        SETFLAG( move_params, MOVE_PARAM_RUN );
    if( steps.empty() )
        SETFLAG( move_params, MOVE_PARAM_STEP_DISALLOW );                // Inform about stopping

    Bout << (Chosen->IsRunning ? NETMSG_SEND_MOVE_RUN : NETMSG_SEND_MOVE_WALK);
    Bout << move_params;
    Bout << Chosen->HexX;
    Bout << Chosen->HexY;
}

void FOClient::Net_SendUseSkill( uint16 skill, CritterCl* cr )
{
    Bout << NETMSG_SEND_USE_SKILL;
    Bout << skill;
    Bout << (uint8)TARGET_CRITTER;
    Bout << cr->GetId();
    Bout << (uint16)0;
}

void FOClient::Net_SendUseSkill( uint16 skill, ItemHex* item )
{
    Bout << NETMSG_SEND_USE_SKILL;
    Bout << skill;

    if( item->IsScenOrGrid() )
    {
        uint hex = (item->GetHexX() << 16) | item->GetHexY();

        Bout << (uint8)TARGET_SCENERY;
        Bout << hex;
        Bout << item->GetProtoId();
    }
    else
    {
        Bout << (uint8)TARGET_ITEM;
        Bout << item->GetId();
        Bout << (uint16)0;
    }
}

void FOClient::Net_SendUseSkill( uint16 skill, Item* item )
{
    Bout << NETMSG_SEND_USE_SKILL;
    Bout << skill;
    Bout << (uint8)TARGET_SELF_ITEM;
    Bout << item->GetId();
    Bout << (uint16)0;
}

void FOClient::Net_SendUseItem( uint8 ap, uint item_id, uint16 item_pid, uint8 rate, uint8 target_type, uint target_id, uint16 target_pid, uint param )
{
    Bout << NETMSG_SEND_USE_ITEM;
    Bout << ap;
    Bout << item_id;
    Bout << item_pid;
    Bout << rate;
    Bout << target_type;
    Bout << target_id;
    Bout << target_pid;
    Bout << param;
}

void FOClient::Net_SendPickItem( uint16 targ_x, uint16 targ_y, uint16 pid )
{
    Bout << NETMSG_SEND_PICK_ITEM;
    Bout << targ_x;
    Bout << targ_y;
    Bout << pid;
}

void FOClient::Net_SendPickCritter( uint crid, uint8 pick_type )
{
    Bout << NETMSG_SEND_PICK_CRITTER;
    Bout << crid;
    Bout << pick_type;
}

void FOClient::Net_SendChangeItem( uint8 ap, uint item_id, uint8 from_slot, uint8 to_slot, uint count )
{
    Bout << NETMSG_SEND_CHANGE_ITEM;
    Bout << ap;
    Bout << item_id;
    Bout << from_slot;
    Bout << to_slot;
    Bout << count;

    CollectContItems();
}

void FOClient::Net_SendItemCont( uint8 transfer_type, uint cont_id, uint item_id, uint count, uint8 take_flags )
{
    Bout << NETMSG_SEND_ITEM_CONT;
    Bout << transfer_type;
    Bout << cont_id;
    Bout << item_id;
    Bout << count;
    Bout << take_flags;

    CollectContItems();
}

void FOClient::Net_SendRateItem()
{
    if( !Chosen )
        return;
    uint rate = Chosen->ItemSlotMain->Data.Mode;
    if( !Chosen->ItemSlotMain->GetId() )
        rate |= Chosen->ItemSlotMain->GetProtoId() << 16;

    Bout << NETMSG_SEND_RATE_ITEM;
    Bout << rate;
}

void FOClient::Net_SendSortValueItem( Item* item )
{
    Bout << NETMSG_SEND_SORT_VALUE_ITEM;
    Bout << item->GetId();
    Bout << item->GetSortValue();

    CollectContItems();
}

void FOClient::Net_SendTalk( uint8 is_npc, uint id_to_talk, uint8 answer )
{
    Bout << NETMSG_SEND_TALK_NPC;
    Bout << is_npc;
    Bout << id_to_talk;
    Bout << answer;
}

void FOClient::Net_SendSayNpc( uint8 is_npc, uint id_to_talk, const char* str )
{
    Bout << NETMSG_SEND_SAY_NPC;
    Bout << is_npc;
    Bout << id_to_talk;
    Bout.Push( str, MAX_SAY_NPC_TEXT );
}

void FOClient::Net_SendBarter( uint npc_id, ItemVec& cont_sale, ItemVec& cont_buy )
{
    uint16 sale_count = (uint16)cont_sale.size();
    uint16 buy_count = (uint16)cont_buy.size();
    uint   msg_len = sizeof(uint) + sizeof(msg_len) + sizeof(sale_count) + sizeof(buy_count) +
                     (sizeof(uint) + sizeof(uint) ) * sale_count + (sizeof(uint) + sizeof(uint) ) * buy_count;

    Bout << NETMSG_SEND_BARTER;
    Bout << msg_len;
    Bout << npc_id;

    Bout << sale_count;
    for( int i = 0; i < sale_count; ++i )
    {
        Bout << cont_sale[i].GetId();
        Bout << cont_sale[i].GetCount();
    }

    Bout << buy_count;
    for( int i = 0; i < buy_count; ++i )
    {
        Bout << cont_buy[i].GetId();
        Bout << cont_buy[i].GetCount();
    }
}

void FOClient::Net_SendGetGameInfo()
{
    Bout << NETMSG_SEND_GET_INFO;
}

void FOClient::Net_SendGiveMap( bool automap, uint16 map_pid, uint loc_id, uint tiles_hash, uint walls_hash, uint scen_hash )
{
    Bout << NETMSG_SEND_GIVE_MAP;
    Bout << automap;
    Bout << map_pid;
    Bout << loc_id;
    Bout << tiles_hash;
    Bout << walls_hash;
    Bout << scen_hash;
}

void FOClient::Net_SendLoadMapOk()
{
    Bout << NETMSG_SEND_LOAD_MAP_OK;
}

void FOClient::Net_SendGiveGlobalInfo( uint8 info_flags )
{
    Bout << NETMSG_SEND_GIVE_GLOBAL_INFO;
    Bout << info_flags;
}

void FOClient::Net_SendRuleGlobal( uint8 command, uint param1, uint param2 )
{
    Bout << NETMSG_SEND_RULE_GLOBAL;
    Bout << command;
    Bout << param1;
    Bout << param2;

    WaitPing();
}

void FOClient::Net_SendLevelUp( uint16 perk_up )
{
    if( !Chosen )
        return;

    uint16 count = 0;
    for( uint i = 0; i < SKILL_COUNT; i++ )
        if( ChaSkillUp[i] )
            count++;
    uint msg_len = sizeof(uint) + sizeof(msg_len) + sizeof(count) + sizeof(uint16) * 2 * count + sizeof(perk_up);

    Bout << NETMSG_SEND_LEVELUP;
    Bout << msg_len;

    // Skills
    Bout << count;
    for( uint i = 0; i < SKILL_COUNT; i++ )
    {
        if( ChaSkillUp[i] )
        {
            uint16 skill_up = ChaSkillUp[i];
            if( Chosen->IsTagSkill( i + SKILL_BEGIN ) )
                skill_up /= 2;

            Bout << uint16( i + SKILL_BEGIN );
            Bout << skill_up;
        }
    }

    // Perks
    Bout << perk_up;
}

void FOClient::Net_SendCraftAsk( UIntVec numbers )
{
    uint16 count = (uint16)numbers.size();
    uint   msg_len = sizeof(uint) + sizeof(msg_len) + sizeof(count) + sizeof(uint) * count;
    Bout << NETMSG_CRAFT_ASK;
    Bout << msg_len;
    Bout << count;
    for( int i = 0; i < count; i++ )
        Bout << numbers[i];
    FixNextShowCraftTick = Timer::FastTick() + CRAFT_SEND_TIME;
}

void FOClient::Net_SendCraft( uint craft_num )
{
    Bout << NETMSG_SEND_CRAFT;
    Bout << craft_num;
}

void FOClient::Net_SendPing( uint8 ping )
{
    Bout << NETMSG_PING;
    Bout << ping;
}

void FOClient::Net_SendPlayersBarter( uint8 barter, uint param, uint param_ext )
{
    Bout << NETMSG_PLAYERS_BARTER;
    Bout << barter;
    Bout << param;
    Bout << param_ext;
}

void FOClient::Net_SendScreenAnswer( uint answer_i, const char* answer_s )
{
    char answer_s_buf[MAX_SAY_NPC_TEXT + 1];
    memzero( answer_s_buf, sizeof(answer_s_buf) );
    Str::Copy( answer_s_buf, MAX_SAY_NPC_TEXT + 1, answer_s );

    Bout << NETMSG_SEND_SCREEN_ANSWER;
    Bout << answer_i;
    Bout.Push( answer_s_buf, MAX_SAY_NPC_TEXT );
}

void FOClient::Net_SendGetScores()
{
    Bout << NETMSG_SEND_GET_SCORES;
}

void FOClient::Net_SendSetUserHoloStr( Item* holodisk, const char* title, const char* text )
{
    if( !holodisk || !title || !text )
    {
        WriteLogF( _FUNC_, " - Null pointers arguments.\n" );
        return;
    }

    uint16 title_len = (uint16)Str::Length( title );
    uint16 text_len = (uint16)Str::Length( text );
    if( !title_len || !text_len || title_len > USER_HOLO_MAX_TITLE_LEN || text_len > USER_HOLO_MAX_LEN )
    {
        WriteLogF( _FUNC_, " - Length of texts is greather of maximum or zero, title cur<%u>, title max<%u>, text cur<%u>, text max<%u>.\n", title_len, USER_HOLO_MAX_TITLE_LEN, text_len, USER_HOLO_MAX_LEN );
        return;
    }

    uint msg_len = sizeof(uint) + sizeof(msg_len) + sizeof(title_len) + sizeof(text_len) + title_len + text_len;
    Bout << NETMSG_SEND_SET_USER_HOLO_STR;
    Bout << msg_len;
    Bout << holodisk->GetId();
    Bout << title_len;
    Bout << text_len;
    Bout.Push( title, title_len );
    Bout.Push( text, text_len );
}

void FOClient::Net_SendGetUserHoloStr( uint str_num )
{
    static UIntSet already_send;
    if( already_send.count( str_num ) )
        return;
    already_send.insert( str_num );

    Bout << NETMSG_SEND_GET_USER_HOLO_STR;
    Bout << str_num;
}

void FOClient::Net_SendCombat( uint8 type, int val )
{
    Bout << NETMSG_SEND_COMBAT;
    Bout << type;
    Bout << val;
}

void FOClient::Net_SendRunScript( bool unsafe, const char* func_name, int p0, int p1, int p2, const char* p3, UIntVec& p4 )
{
    uint16 func_name_len = (uint16)Str::Length( func_name );
    uint16 p3len = (p3 ? (uint16)Str::Length( p3 ) : 0);
    uint16 p4size = (uint16)p4.size();
    uint   msg_len = sizeof(uint) + sizeof(msg_len) + sizeof(unsafe) + sizeof(func_name_len) + func_name_len +
                     sizeof(p0) + sizeof(p1) + sizeof(p2) + sizeof(p3len) + p3len + sizeof(p4size) + p4size * sizeof(uint);

    Bout << NETMSG_SEND_RUN_SERVER_SCRIPT;
    Bout << msg_len;
    Bout << unsafe;
    Bout << func_name_len;
    Bout.Push( func_name, func_name_len );
    Bout << p0;
    Bout << p1;
    Bout << p2;
    Bout << p3len;
    if( p3len )
        Bout.Push( p3, p3len );
    Bout << p4size;
    if( p4size )
        Bout.Push( (char*)&p4[0], p4size * sizeof(uint) );
}

void FOClient::Net_SendKarmaVoting( uint crid, bool val_up )
{
    Bout << NETMSG_SEND_KARMA_VOTING;
    Bout << crid;
    Bout << val_up;
}

void FOClient::Net_SendRefereshMe()
{
    Bout << NETMSG_SEND_REFRESH_ME;

    WaitPing();
}
