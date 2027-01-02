#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "Log.h"
#include "MsgStr.h"
#include "NetProtocol.h"
#include "ResourceManager.h"
#include "Script.h"
#include "Text.h"
#include "Timer.h"
#include "Utils.h"
#include "ClientNetBuffer.h"

using namespace std;

#define CHECK_UID0( uid )                  (uid[0] != *UID0 || uid[1] != *UID1 || uid[2] != *UID2 || uid[3] != *UID3 || uid[4] != *UID4)
#define CHECK_UID1( uid )                  (uid[0] != UIDCACHE[0] || uid[1] != UIDCACHE[1] || uid[2] != UIDCACHE[2] || uid[3] != UIDCACHE[3] || uid[4] != UIDCACHE[4])
#define CHECK_UID2( uid )                  (uid[0] != UIDCACHE2[0] || uid[1] != UIDCACHE2[1] || uid[2] != UIDCACHE2[2] || uid[3] != UIDCACHE2[3] || uid[4] != UIDCACHE2[4])

void FOClient::Net_OnLoginSuccess()
{
    AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_LOGINOK ) );
    WriteLog( "Authentication success.\n" );

    GmapFreeResources();
    ResMngr.FreeResources( RES_ITEMS );
    ResMngr.FreeResources( RES_CRITTERS );

    // Server bin/bout == client bout/bin
    uint bin_seed, bout_seed;
    Bin >> bin_seed;
    Bin >> bout_seed;
    Bout.SetEncryptKey( bin_seed + NETSALT_BIN );
    Bin.SetEncryptKey( bout_seed + NETSALT_BOUT );
}

void FOClient::Net_OnCheckUID0()
{
    #define CHECKUIDBIN                       \
        uint uid[5];                          \
        uint  uidxor[5];                      \
        uint8 rnd_count, rnd_count2;          \
        uint8 dummy;                          \
        uint  msg_len;                        \
        Bin >> msg_len;                       \
        Bin >> uid[3];                        \
        Bin >> uidxor[0];                     \
        Bin >> rnd_count;                     \
        Bin >> uid[1];                        \
        Bin >> uidxor[2];                     \
        for( int i = 0; i < rnd_count; i++ )  \
            Bin >> dummy;                     \
        Bin >> uid[2];                        \
        Bin >> uidxor[1];                     \
        Bin >> uid[4];                        \
        Bin >> rnd_count2;                    \
        Bin >> uidxor[3];                     \
        Bin >> uidxor[4];                     \
        Bin >> uid[0];                        \
        for( int i = 0; i < 5; i++ )          \
            uid[i] ^= uidxor[i];              \
        for( int i = 0; i < rnd_count2; i++ ) \
            Bin >> dummy;                     \
        CHECK_IN_BUFF_ERROR

        CHECKUIDBIN;
    if( CHECK_UID0( uid ) )
        UIDFail = true;
}

void FOClient::Net_OnCheckUID1()
{
    CHECKUIDBIN;
    if( CHECK_UID1( uid ) )
        ExitProcess( 0 );
}

void FOClient::Net_OnPing()
{
    uint8 ping;
    Bin >> ping;

    if( ping == PING_WAIT )
    {
        if( GetActiveScreen() == CLIENT_SCREEN_BARTER )
            SetCurMode( CURSOR_HAND );
        else
            SetLastCurMode();
    }
    else if( ping == PING_CLIENT )
    {
        if( UIDFail )
            return;

        Bout << NETMSG_PING;
        Bout << (uint8)PING_CLIENT;
    }
    else if( ping == PING_PING )
    {
        GameOpt.Ping = Timer::FastTick() - PingTick;
        PingTick = 0;
        PingCallTick = Timer::FastTick() + GameOpt.PingPeriod;
    }

    //CHECK_MULTIPLY_WINDOWS8;
    //CHECK_MULTIPLY_WINDOWS9;
}

void FOClient::Net_OnCheckUID2()
{
    CHECKUIDBIN;
    if( CHECK_UID2( uid ) )
        UIDFail = true;
    //CHECK_MULTIPLY_WINDOWS6;
}

void FOClient::Net_OnGameInfo()
{
    const uint previous = TravelDisplaySecond();
    int    time;
    uint8  rain;
    bool   turn_based;
    bool   no_log_out;
    int*   day_time = HexMngr.GetMapDayTime();
    uint8* day_color = HexMngr.GetMapDayColor();
    Bin >> GameOpt.YearStart;
    Bin >> GameOpt.Year;
    Bin >> GameOpt.Month;
    Bin >> GameOpt.Day;
    Bin >> GameOpt.Hour;
    Bin >> GameOpt.Minute;
    Bin >> GameOpt.Second;
    Bin >> GameOpt.TimeMultiplier;
    Bin >> time;
    Bin >> rain;
    Bin >> turn_based;
    Bin >> no_log_out;
    Bin.Pop( (char*)day_time, sizeof(int) * 4 );
    Bin.Pop( (char*)day_color, sizeof(uint8) * 12 );

    CHECK_IN_BUFF_ERROR;

    DateTime dt = { GameOpt.YearStart, 1, 0, 1, 0, 0, 0, 0 };
    uint64   start_ft;
    Timer::DateTimeToFullTime( dt, start_ft );
    GameOpt.YearStartFTHi = (start_ft >> 32) & 0xFFFFFFFF;
    GameOpt.YearStartFTLo = start_ft & 0xFFFFFFFF;
    GameOpt.FullSecond = Timer::GetFullSecond( GameOpt.Year, GameOpt.Month, GameOpt.Day, GameOpt.Hour, GameOpt.Minute, GameOpt.Second );
    GameOpt.FullSecondStart = GameOpt.FullSecond;
    GameOpt.GameTimeTick = Timer::GameTick();
    SyncTravelDisplay( previous );

    HexMngr.SetWeather( time, rain );
    SetDayTime( true );
    IsTurnBased = turn_based;
    if( !IsTurnBased )
    {
        turnClock = {};
        TurnBasedCurCritterId = 0;
    }
    if( !IsTurnBased )
        HexMngr.SetCritterContour( 0, 0 );
    NoLogOut = no_log_out;
}

void FOClient::Net_OnRunClientScript()
{
    char          str[MAX_FOTEXT];
    uint          msg_len;
    uint16        func_name_len;
    ScriptString* func_name = new ScriptString();
    int           p0, p1, p2;
    uint16        p3len;
    ScriptString* p3 = NULL;
    uint16        p4size;
    ScriptArray*  p4 = NULL;
    Bin >> msg_len;
    Bin >> func_name_len;
    if( func_name_len && func_name_len < MAX_FOTEXT )
    {
        Bin.Pop( str, func_name_len );
        str[func_name_len] = 0;
        *func_name = str;
    }
    Bin >> p0;
    Bin >> p1;
    Bin >> p2;
    Bin >> p3len;
    if( p3len )
    {
        Bin.Pop( str, p3len );
        str[p3len] = 0;
        p3 = new ScriptString( str );
    }
    Bin >> p4size;
    if( p4size )
    {
        p4 = Script::CreateArray( "int[]" );
        if( p4 )
        {
            p4->Resize( p4size );
            Bin.Pop( (char*)p4->At( 0 ), p4size * sizeof(uint) );
        }
    }

    CHECK_IN_BUFF_ERROR;

    // Reparse module
    int bind_id;
    if( Str::Substring( func_name->c_str(), "@" ) )
        bind_id = Script::Bind( func_name->c_str(), "void %s(int,int,int,string@,int[]@)", true );
    else
        bind_id = Script::Bind( "client_main", func_name->c_str(), "void %s(int,int,int,string@,int[]@)", true );

    if( bind_id > 0 && Script::PrepareContext( bind_id, _FUNC_, "Game" ) )
    {
        Script::SetArgUInt( p0 );
        Script::SetArgUInt( p1 );
        Script::SetArgUInt( p2 );
        Script::SetArgObject( p3 );
        Script::SetArgObject( p4 );
        Script::RunPrepared();
    }

    func_name->Release();
    if( p3 )
        p3->Release();
    if( p4 )
        p4->Release();
}

void FOClient::Net_OnDropTimers()
{
    ScoresNextUploadTick = 0;
    FixNextShowCraftTick = 0;
    WorldmapNextShowEntrancesTick = 0;
    WorldmapShowEntrancesLocId = 0;
}

void FOClient::Net_OnCheckUID3()
{
    CHECKUIDBIN;
    if( CHECK_UID1( uid ) )
        Net_SendPing( PING_UID_FAIL );
    //CHECK_MULTIPLY_WINDOWS7;
}

void FOClient::Net_OnCheckUID4()
{
    CHECKUIDBIN;
    if( CHECK_UID2( uid ) )
        Net_SendPing( PING_UID_FAIL );
}
