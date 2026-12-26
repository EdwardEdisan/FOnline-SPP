#include "Core.h"

#include "Client.h"
#include "CraftManager.h"
#include "GameOptions.h"
#include "Log.h"
#include "MsgStr.h"
#include "NetProtocol.h"
#include "Text.h"
#include "Utils.h"

using namespace std;

void FOClient::NetProcess()
{
    if( Bin.NeedProcessRaw() )
    {
        Bin.SetEncryptKey( 0 );
        Bout.SetEncryptKey( 0 );
        Bin.MoveReadPos( 4 );

        uint data = 0;
        Bin >> data;

        switch( data )
        {
            case NETRAW_INVALID_VERSION:
            {
                WriteLog( "Invalid version.\n" );

                const char* msg = NULL;
                if( CurLang.Msg[TEXTMSG_GAME].Count( STR_NET_WRONG_NETPROTO ) )
                    msg = CurLang.Msg[TEXTMSG_GAME].GetStr( STR_NET_WRONG_NETPROTO );

                if( msg && Str::Length( msg ) && !Str::Compare( msg, "error" ) )
                    AddMess( MSGBOX_GAME, msg );
                else
                    ShowMessage( "Please update the client.\nCurrently used version is no longer supported." );

                IsConnected = false;
                break;
            }
            case NETRAW_DISCONNECT:
            {
                IsConnected = false;
                break;
            }
            default:
                WriteLog( "Unknown raw data<0x%X>\n", data );
                break;
        }

        return;
    }

    while( Bin.NeedProcess() )
    {
        uint msg = 0;
        Bin >> msg;

        if( GameOpt.DebugNet )
        {
            #pragma TODO("DebugNet")
            static uint count = 0;
            AddMess( MSGBOX_GAME, Str::FormatBuf( "%04u) Input net message<%u>.", count, (msg >> 8) & 0xFF ) );
            WriteLog( "%04u) Input net message<%u>.\n", count, (msg >> 8) & 0xFF );
            count++;
        }

        switch( msg )
        {
            case NETMSG_LOGIN_SUCCESS:
				//	SASA: TODO - put script callback here for event then client logs in
                Net_OnLoginSuccess();
				HexMngr.ItemHighlightActive = false;
				HexMngr.ShowItemDurability = false;
                break;
            case NETMSG_REGISTER_SUCCESS:
                {
                    WriteLog( "Registration success.\n" );
                    if( RegNewCr )
                    {
                        GameOpt.Name = RegNewCr->Name;
                        Password = RegNewCr->Pass;
                        SAFEDEL( RegNewCr );
                    }
                }
                break;

            case NETMSG_PING:
                Net_OnPing();
                break;
            case NETMSG_CHECK_UID0:
                Net_OnCheckUID0();
                break;

            case NETMSG_ADD_PLAYER:
                Net_OnAddCritter( false );
                break;
            case NETMSG_ADD_NPC:
                Net_OnAddCritter( true );
                break;
            case NETMSG_REMOVE_CRITTER:
                Net_OnRemoveCritter();
                break;
            case NETMSG_SOME_ITEM:
                Net_OnSomeItem();
                break;
            case NETMSG_CRITTER_ACTION:
                Net_OnCritterAction();
                break;
            case NETMSG_CRITTER_KNOCKOUT:
                Net_OnCritterKnockout();
                break;
            case NETMSG_CRITTER_MOVE_ITEM:
                Net_OnCritterMoveItem();
                break;
            case NETMSG_CRITTER_ITEM_DATA:
                Net_OnCritterItemData();
                break;
            case NETMSG_CRITTER_ANIMATE:
                Net_OnCritterAnimate();
                break;
            case NETMSG_CRITTER_SET_ANIMS:
                Net_OnCritterSetAnims();
                break;
            case NETMSG_CRITTER_PARAM:
                Net_OnCritterParam();
                break;
            case NETMSG_CRITTER_MOVE:
                Net_OnCritterMove();
                break;
            case NETMSG_CRITTER_DIR:
                Net_OnCritterDir();
                break;
            case NETMSG_CRITTER_XY:
                Net_OnCritterXY();
                break;
            case NETMSG_CHECK_UID1:
                Net_OnCheckUID1();
                break;

            case NETMSG_CRITTER_TEXT:
                Net_OnText();
                break;
            case NETMSG_MSG:
                Net_OnTextMsg( false );
                break;
            case NETMSG_MSG_LEX:
                Net_OnTextMsg( true );
                break;
            case NETMSG_MAP_TEXT:
                Net_OnMapText();
                break;
            case NETMSG_MAP_TEXT_MSG:
                Net_OnMapTextMsg();
                break;
            case NETMSG_MAP_TEXT_MSG_LEX:
                Net_OnMapTextMsgLex();
                break;
            case NETMSG_CHECK_UID2:
                Net_OnCheckUID2();
                break;

            case NETMSG_ALL_PARAMS:
                Net_OnChosenParams();
                break;
            case NETMSG_PARAM:
                Net_OnChosenParam();
                break;
            case NETMSG_CRAFT_ASK:
                Net_OnCraftAsk();
                break;
            case NETMSG_CRAFT_RESULT:
                Net_OnCraftResult();
                break;
            case NETMSG_CLEAR_ITEMS:
                Net_OnChosenClearItems();
                break;
            case NETMSG_ADD_ITEM:
                Net_OnChosenAddItem();
                break;
            case NETMSG_REMOVE_ITEM:
                Net_OnChosenEraseItem();
                break;
            case NETMSG_CHECK_UID3:
                Net_OnCheckUID3();
                break;

            case NETMSG_TALK_NPC:
                Net_OnChosenTalk();
                break;

            case NETMSG_GAME_INFO:
                Net_OnGameInfo();
                break;

            case NETMSG_QUEST:
                Net_OnQuest( false );
                break;
            case NETMSG_QUESTS:
                Net_OnQuest( true );
                break;
            case NETMSG_HOLO_INFO:
                Net_OnHoloInfo();
                break;
            case NETMSG_SCORES:
                Net_OnScores();
                break;
            case NETMSG_USER_HOLO_STR:
                Net_OnUserHoloStr();
                break;
            case NETMSG_AUTOMAPS_INFO:
                Net_OnAutomapsInfo();
                break;
            case NETMSG_CHECK_UID4:
                Net_OnCheckUID4();
                break;
            case NETMSG_VIEW_MAP:
                Net_OnViewMap();
                break;

            case NETMSG_LOADMAP:
                Net_OnLoadMap();
                break;
            case NETMSG_MAP:
                Net_OnMap();
                break;
            case NETMSG_GLOBAL_INFO:
                Net_OnGlobalInfo();
                break;
            case NETMSG_GLOBAL_ENTRANCES:
                Net_OnGlobalEntrances();
                break;
            case NETMSG_CONTAINER_INFO:
                Net_OnContainerInfo();
                break;
            case NETMSG_FOLLOW:
                Net_OnFollow();
                break;
            case NETMSG_PLAYERS_BARTER:
                Net_OnPlayersBarter();
                break;
            case NETMSG_PLAYERS_BARTER_SET_HIDE:
                Net_OnPlayersBarterSetHide();
                break;
            case NETMSG_SHOW_SCREEN:
                Net_OnShowScreen();
                break;
            case NETMSG_RUN_CLIENT_SCRIPT:
                Net_OnRunClientScript();
                break;
            case NETMSG_DROP_TIMERS:
                Net_OnDropTimers();
                break;
            case NETMSG_CRITTER_LEXEMS:
                Net_OnCritterLexems();
                break;
            case NETMSG_ITEM_LEXEMS:
                Net_OnItemLexems();
                break;

            case NETMSG_ADD_ITEM_ON_MAP:
                Net_OnAddItemOnMap();
                break;
            case NETMSG_CHANGE_ITEM_ON_MAP:
                Net_OnChangeItemOnMap();
                break;
            case NETMSG_ERASE_ITEM_FROM_MAP:
                Net_OnEraseItemFromMap();
                break;
            case NETMSG_ANIMATE_ITEM:
                Net_OnAnimateItem();
                break;
            case NETMSG_COMBAT_RESULTS:
                Net_OnCombatResult();
                break;
            case NETMSG_EFFECT:
                Net_OnEffect();
                break;
            case NETMSG_FLY_EFFECT:
                Net_OnFlyEffect();
                break;
            case NETMSG_PLAY_SOUND:
                Net_OnPlaySound( false );
                break;
            case NETMSG_PLAY_SOUND_TYPE:
                Net_OnPlaySound( true );
                break;

            case NETMSG_MSG_DATA:
                Net_OnMsgData();
                break;
            case NETMSG_ITEM_PROTOS:
                Net_OnProtoItemData();
                break;

            default:
                if( GameOpt.DebugNet )
                    AddMess( MSGBOX_GAME, Str::FormatBuf( "Invalid msg<%u>. Seek valid.", (msg >> 8) & 0xFF ) );
                WriteLog( "Invalid msg<%u>. Seek valid.\n", msg );
                Bin.MoveReadPos( sizeof(uint) );
                Bin.SeekValidMsg();
                return;
        }

        if( !IsConnected )
            return;
    }
}
