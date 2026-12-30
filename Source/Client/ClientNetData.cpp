#include "Core.h"

#include "Client.h"
#include "CraftManager.h"
#include "ConstantsManager.h"
#include "CritterType.h"
#include "Crypt.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "ItemManager.h"
#include "Log.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Text.h"
#include "Utils.h"
#include "ClientNetBuffer.h"

using namespace std;

void FOClient::Net_OnMsgData()
{
    uint    msg_len;
    uint    lang;
    uint16  num_msg;
    uint    data_hash;
    CharVec data;
    Bin >> msg_len;
    Bin >> lang;
    Bin >> num_msg;
    Bin >> data_hash;
    data.resize( msg_len - (sizeof(uint) + sizeof(msg_len) + sizeof(lang) + sizeof(num_msg) + sizeof(data_hash) ) );
    Bin.Pop( (char*)&data[0], (uint)data.size() );

    CHECK_IN_BUFF_ERROR;

    if( lang != CurLang.Name )
    {
        WriteLogF( _FUNC_, " - Received text in another language, set as default.\n" );
        CurLang.Name = lang;
    }

    if( num_msg >= TEXTMSG_MAX )
    {
        WriteLogF( _FUNC_, " - Incorrect value of msg num.\n" );
        return;
    }

    if( data_hash != Crypt.Crc32( (uint8*)&data[0], (uint)data.size() ) )
    {
        WriteLogF( _FUNC_, " - Invalid hash<%s>.\n", TextMsgFileName[num_msg] );
        return;
    }

    if( CurLang.Msg[num_msg].LoadMsgStream( data ) < 0 )
    {
        WriteLogF( _FUNC_, " - Unable to load<%s> from stream.\n", TextMsgFileName[num_msg] );
        return;
    }

    CurLang.Msg[num_msg].SaveMsgFile( Str::FormatBuf( "%s\\%s", CurLang.NameStr, TextMsgFileName[num_msg] ), PATH_TEXTS );
    CurLang.Msg[num_msg].CalculateHash();

    switch( num_msg )
    {
        case TEXTMSG_ITEM:
            MrFixit.GenerateNames( *MsgGame, *MsgItem );
            break;
        case TEXTMSG_CRAFT:
            // Reload crafts
            MrFixit.Finish();
            MrFixit.LoadCrafts( *MsgCraft );
            MrFixit.GenerateNames( *MsgGame, *MsgItem );
            break;
        case TEXTMSG_INTERNAL:
            // Reload critter types
            CritType::InitFromMsg( MsgInternal );
            ResMngr.FreeResources( RES_CRITTERS );   // Free animations, maybe critters table is changed

            // Reload scripts
            if( !ReloadScripts() )
                IsConnected = false;
            else
                WorldNeedsCache = false;

            // Names
            ConstantsManager::Initialize( PATH_DATA );

            // Reload interface
            if( int res = InitIface() )
            {
                WriteLog( "Init interface fail, error<%d>.\n", res );
                AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_FAIL_TO_LOAD_IFACE ) );
                IsConnected = false;
            }
            break;
        default:
            break;
    }
}

void FOClient::Net_OnProtoItemData()
{
    uint         msg_len;
    uint8        type;
    uint         data_hash;
    ProtoItemVec data;
    Bin >> msg_len;
    Bin >> type;
    Bin >> data_hash;
    data.resize( (msg_len - sizeof(uint) - sizeof(msg_len) - sizeof(type) - sizeof(data_hash) ) / sizeof(ProtoItem) );
    Bin.Pop( (char*)&data[0], (uint)data.size() * sizeof(ProtoItem) );

    CHECK_IN_BUFF_ERROR;

    if( data_hash != Crypt.Crc32( (uint8*)&data[0], (uint)data.size() * sizeof(ProtoItem) ) )
    {
        WriteLogF( _FUNC_, " - Hash error.\n" );
        return;
    }

    ItemMngr.ClearProtos( type );
    ItemMngr.ParseProtos( data );

    ProtoItemVec proto_items;
    ItemMngr.GetCopyAllProtos( proto_items );
    uint         len = (uint)proto_items.size() * sizeof(ProtoItem);
    uint8*       proto_data = Crypt.Compress( (uint8*)&proto_items[0], len );
    if( !proto_data )
    {
        WriteLogF( _FUNC_, " - Compression fail.\n" );
        return;
    }
    Crypt.SetCache( "item_protos", proto_data, len );
    delete[] proto_data;

    uint count = (uint)proto_items.size();
    Crypt.SetCache( "item_protos_count", (uint8*)&count, sizeof(count) );

    // Refresh craft names
    MrFixit.GenerateNames( *MsgGame, *MsgItem );
}

void FOClient::Net_OnQuest( bool many )
{
    WriteLog( "Quest%s... ", many ? "s" : "" );

    if( many )
    {
        uint msg_len;
        uint q_count;
        Bin >> msg_len;
        Bin >> q_count;

        QuestMngr.Finish();
        if( q_count )
        {
            UIntVec quests;
            quests.resize( q_count );
            Bin.Pop( (char*)&quests[0], q_count * sizeof(uint) );
            for( uint i = 0; i < quests.size(); ++i )
                QuestMngr.OnQuest( quests[i] );
        }
    }
    else
    {
        uint q_num;
        Bin >> q_num;
        QuestMngr.OnQuest( q_num );

        // Inform player
        Quest* quest = QuestMngr.GetQuest( q_num );
		if (quest) {
			if (quest->progress != HIDDEN && quest->progress != NO_POPUP) {
				AddMess(MSGBOX_GAME, (QuestMngr.removeFormat(quest->str)).c_str());
				QuestMngr.updateQuestASCallback(quest->info, quest->str.c_str());
			}
		}
    }

    WriteLogX( "complete\n" );
}

void FOClient::Net_OnHoloInfo()
{
    uint   msg_len;
    bool   clear;
    uint16 offset;
    uint16 count;
    Bin >> msg_len;
    Bin >> clear;
    Bin >> offset;
    Bin >> count;

    if( clear )
        memzero( HoloInfo, sizeof(HoloInfo) );
    if( count )
        Bin.Pop( (char*)&HoloInfo[offset], count * sizeof(uint) );
}

void FOClient::Net_OnScores()
{
    Bin.Pop( &BestScores[0][0], SCORE_NAME_LEN * SCORES_MAX );
    for( int i = 0; i < SCORES_MAX; i++ )
        BestScores[i][SCORE_NAME_LEN - 1] = '\0';
}

void FOClient::Net_OnUserHoloStr()
{
    uint   msg_len;
    uint   str_num;
    uint16 text_len;
    char   text[USER_HOLO_MAX_LEN + 1];
    Bin >> msg_len;
    Bin >> str_num;
    Bin >> text_len;

    if( text_len > USER_HOLO_MAX_LEN )
    {
        WriteLogF( _FUNC_, " - Text length greater than maximum, cur<%u>, max<%u>. Disconnect.\n", text_len, USER_HOLO_MAX_LEN );
        IsConnected = false;
        return;
    }

    Bin.Pop( text, text_len );
    text[text_len] = '\0';

    CHECK_IN_BUFF_ERROR;

    if( MsgUserHolo->Count( str_num ) )
        MsgUserHolo->EraseStr( str_num );
    MsgUserHolo->AddStr( str_num, text );
    MsgUserHolo->SaveMsgFile( USER_HOLO_TEXTMSG_FILE, PATH_TEXTS );
}
