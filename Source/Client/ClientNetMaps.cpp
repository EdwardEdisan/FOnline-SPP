#include "Core.h"

#include "Client.h"
#include "Crypt.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "Log.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "SoundManager.h"
#include "Text.h"
#include "Timer.h"
#include "Utils.h"
#include "Window.h"
#include "ClientNetBuffer.h"

using namespace std;

void FOClient::Net_OnLoadMap()
{
    WriteLog( "Change map...\n" );

    uint16 map_pid;
    int    map_time;
    uint8  map_rain;
    uint   hash_tiles;
    uint   hash_walls;
    uint   hash_scen;
    Bin >> map_pid;
    Bin >> map_time;
    Bin >> map_rain;
    Bin >> hash_tiles;
    Bin >> hash_walls;
    Bin >> hash_scen;

    GameOpt.SpritesZoom = 1.0f;
    WorldmapZoom = 1.0f;

    GameMapTexts.clear();
    HexMngr.UnloadMap();
    SndMngr.ClearSounds();
    FlashGameWindow();
    ShowMainScreen( CLIENT_MAIN_SCREEN_WAIT );
    ClearCritters();

    ResMngr.FreeResources( RES_IFACE_EXT );
    if( map_pid )     // Free global map resources
    {
        GmapFreeResources();
    }
    else     // Free local map resources
    {
        ResMngr.FreeResources( RES_ITEMS );
        ResMngr.FreeResources( RES_CRITTERS );
    }

    DropScroll();
    IsTurnBased = false;
    turnClock = {};
    TurnBasedCurCritterId = 0;

    // Global
    if( !map_pid )
    {
        WorldmapNullParams();
        ShowMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP );
        Net_SendLoadMapOk();
        if( IsVideoPlayed() )
            MusicAfterVideo = MsgGM->GetStr( STR_MAP_MUSIC_( map_pid ) );
        else
            SndMngr.PlayMusic( MsgGM->GetStr( STR_MAP_MUSIC_( map_pid ) ) );
        WriteLog( "WorldMap loaded.\n" );
        return;
    }

    // Local
    uint hash_tiles_cl = 0;
    uint hash_walls_cl = 0;
    uint hash_scen_cl = 0;
    HexMngr.GetMapHash( map_pid, hash_tiles_cl, hash_walls_cl, hash_scen_cl );

    if( hash_tiles != hash_tiles_cl || hash_walls != hash_walls_cl || hash_scen != hash_scen_cl )
    {
        Net_SendGiveMap( false, map_pid, 0, hash_tiles_cl, hash_walls_cl, hash_scen_cl );
        return;
    }

    if( !HexMngr.LoadMap( map_pid ) )
    {
        WriteLog( "Map not loaded. Disconnect.\n" );
        IsConnected = false;
        return;
    }

    HexMngr.SetWeather( map_time, map_rain );
    SetDayTime( true );
    Net_SendLoadMapOk();
    LookBorders.clear();
    ShootBorders.clear();
    if( IsVideoPlayed() )
        MusicAfterVideo = MsgGM->GetStr( STR_MAP_MUSIC_( map_pid ) );
    else
        SndMngr.PlayMusic( MsgGM->GetStr( STR_MAP_MUSIC_( map_pid ) ) );
    WriteLog( "Local map loaded.\n" );
}

void FOClient::Net_OnMap()
{
    WriteLog( "Get map" );

    uint   msg_len;
    uint16 map_pid;
    uint16 maxhx, maxhy;
    uint8  send_info;
    Bin >> msg_len;
    Bin >> map_pid;
    Bin >> maxhx;
    Bin >> maxhy;
    Bin >> send_info;

    WriteLogX( "<%u>... ", map_pid );

    char map_name[256];
    Str::Format( map_name, "map%u", map_pid );

    bool  tiles = false;
    char* tiles_data = NULL;
    uint  tiles_len = 0;
    bool  walls = false;
    char* walls_data = NULL;
    uint  walls_len = 0;
    bool  scen = false;
    char* scen_data = NULL;
    uint  scen_len = 0;

    WriteLogX( "New:" );
    if( FLAG( send_info, SENDMAP_TILES ) )
    {
        WriteLogX( " Tiles" );
        uint count_tiles;
        Bin >> count_tiles;
        if( count_tiles )
        {
            tiles_len = count_tiles * sizeof(ProtoMap::Tile);
            tiles_data = new char[tiles_len];
            Bin.Pop( tiles_data, tiles_len );
        }
        tiles = true;
    }

    if( FLAG( send_info, SENDMAP_WALLS ) )
    {
        WriteLogX( " Walls" );
        uint count_walls = 0;
        Bin >> count_walls;
        if( count_walls )
        {
            walls_len = count_walls * sizeof(SceneryCl);
            walls_data = new char[walls_len];
            Bin.Pop( walls_data, walls_len );
        }
        walls = true;
    }

    if( FLAG( send_info, SENDMAP_SCENERY ) )
    {
        WriteLogX( " Scenery" );
        uint count_scen = 0;
        Bin >> count_scen;
        if( count_scen )
        {
            scen_len = count_scen * sizeof(SceneryCl);
            scen_data = new char[scen_len];
            Bin.Pop( scen_data, scen_len );
        }
        scen = true;
    }

    CHECK_IN_BUFF_ERROR;

    uint        cache_len;
    uint8*      cache = Crypt.GetCache( map_name, cache_len );
    FileManager fm;

    WriteLogX( " Old:" );
    if( cache && fm.LoadStream( cache, cache_len ) )
    {
        uint   buf_len = fm.GetFsize();
        uint8* buf = Crypt.Uncompress( fm.GetBuf(), buf_len, 50 );
        if( buf )
        {
            fm.UnloadFile();
            fm.LoadStream( buf, buf_len );
            delete[] buf;

            if( fm.GetBEUInt() == CLIENT_MAP_FORMAT_VER )
            {
                fm.SetCurPos( 0x04 );           // Skip pid
                fm.GetBEUInt();                 // Skip max hx/hy
                fm.GetBEUInt();                 // Reserved
                fm.GetBEUInt();                 // Reserved

                fm.SetCurPos( 0x20 );
                uint old_tiles_len = fm.GetBEUInt();
                uint old_walls_len = fm.GetBEUInt();
                uint old_scen_len = fm.GetBEUInt();

                if( !tiles )
                {
                    WriteLogX( " Tiles" );
                    tiles_len = old_tiles_len;
                    fm.SetCurPos( 0x2C );
                    tiles_data = new char[tiles_len];
                    fm.CopyMem( tiles_data, tiles_len );
                    tiles = true;
                }

                if( !walls )
                {
                    WriteLogX( " Walls" );
                    walls_len = old_walls_len;
                    fm.SetCurPos( 0x2C + old_tiles_len );
                    walls_data = new char[walls_len];
                    fm.CopyMem( walls_data, walls_len );
                    walls = true;
                }

                if( !scen )
                {
                    WriteLogX( " Scenery" );
                    scen_len = old_scen_len;
                    fm.SetCurPos( 0x2C + old_tiles_len + old_walls_len );
                    scen_data = new char[scen_len];
                    fm.CopyMem( scen_data, scen_len );
                    scen = true;
                }

                fm.UnloadFile();
            }
        }
    }
    SAFEDELA( cache );

    if( tiles && walls && scen )
    {
        fm.ClearOutBuf();

        fm.SetBEUInt( CLIENT_MAP_FORMAT_VER );
        fm.SetBEUInt( map_pid );
        fm.SetBEUShort( maxhx );
        fm.SetBEUShort( maxhy );
        fm.SetBEUInt( 0 );
        fm.SetBEUInt( 0 );

        fm.SetBEUInt( tiles_len / sizeof(ProtoMap::Tile) );
        fm.SetBEUInt( walls_len / sizeof(SceneryCl) );
        fm.SetBEUInt( scen_len / sizeof(SceneryCl) );
        fm.SetBEUInt( tiles_len );
        fm.SetBEUInt( walls_len );
        fm.SetBEUInt( scen_len );

        if( tiles_len )
            fm.SetData( tiles_data, tiles_len );
        if( walls_len )
            fm.SetData( walls_data, walls_len );
        if( scen_len )
            fm.SetData( scen_data, scen_len );

        uint   obuf_len = fm.GetOutBufLen();
        uint8* buf = Crypt.Compress( fm.GetOutBuf(), obuf_len );
        if( !buf )
        {
            WriteLog( "Failed to compress data<%s>, disconnect.\n", map_name );
            IsConnected = false;
            fm.ClearOutBuf();
            return;
        }

        fm.ClearOutBuf();
        fm.SetData( buf, obuf_len );
        delete[] buf;

        Crypt.SetCache( map_name, fm.GetOutBuf(), fm.GetOutBufLen() );
        fm.ClearOutBuf();
    }
    else
    {
        WriteLog( "Not for all data of map, disconnect.\n" );
        IsConnected = false;
        SAFEDELA( tiles_data );
        SAFEDELA( walls_data );
        SAFEDELA( scen_data );
        return;
    }

    SAFEDELA( tiles_data );
    SAFEDELA( walls_data );
    SAFEDELA( scen_data );

    AutomapWaitPids.erase( map_pid );
    AutomapReceivedPids.insert( map_pid );

    WriteLog( "Map saved.\n" );
}

void FOClient::Net_OnGlobalInfo()
{
    uint  msg_len;
    uint8 info_flags;
    Bin >> msg_len;
    Bin >> info_flags;

    if( FLAG( info_flags, GM_INFO_LOCATIONS ) )
    {
        GmapLoc.clear();
        uint16 count_loc;
        Bin >> count_loc;

        for( int i = 0; i < count_loc; i++ )
        {
            GmapLocation loc;
            Bin >> loc.LocId;
            Bin >> loc.LocPid;
            Bin >> loc.LocWx;
            Bin >> loc.LocWy;
            Bin >> loc.Radius;
            Bin >> loc.Color;

            if( loc.LocId )
                GmapLoc.push_back( loc );
        }
    }

    if( FLAG( info_flags, GM_INFO_LOCATION ) )
    {
        GmapLocation loc;
        bool         add;
        Bin >> add;
        Bin >> loc.LocId;
        Bin >> loc.LocPid;
        Bin >> loc.LocWx;
        Bin >> loc.LocWy;
        Bin >> loc.Radius;
        Bin >> loc.Color;

        auto it = std::find( GmapLoc.begin(), GmapLoc.end(), loc.LocId );
        if( add )
        {
            if( it != GmapLoc.end() )
                *it = loc;
            else
                GmapLoc.push_back( loc );
        }
        else
        {
            if( it != GmapLoc.end() )
                GmapLoc.erase( it );
        }
    }

    if( FLAG( info_flags, GM_INFO_GROUP_PARAM ) )
    {
        uint16 cur_x, cur_y, to_x, to_y;
        uint   speed;
        Bin >> cur_x;
        Bin >> cur_y;
        Bin >> to_x;
        Bin >> to_y;
        Bin >> speed;
        Bin >> WorldmapWait;

        GmapGroupRealOldX = WorldmapGroupCurX;
        GmapGroupRealOldY = WorldmapGroupCurY;
        GmapGroupRealCurX = cur_x;
        GmapGroupRealCurY = cur_y;
        WorldmapGroupToX = to_x;
        WorldmapGroupToY = to_y;
        WorldmapGroupSpeed = (float)speed / 1000000.0f;
        GmapMoveTick = Timer::GameTick();

        // A stopped group no longer gets interpolation frames.
        if( !WorldmapGroupSpeed )
        {
            WorldmapGroupCurX = GmapGroupRealCurX;
            WorldmapGroupCurY = GmapGroupRealCurY;
        }
        if( !WorldmapActive )
        {
            GmapGroupRealOldX = GmapGroupRealCurX;
            GmapGroupRealOldY = GmapGroupRealCurY;
            WorldmapGroupCurX = GmapGroupRealCurX;
            WorldmapGroupCurY = GmapGroupRealCurY;
            WorldmapOffsetX = (WorldmapWMap[2] - WorldmapWMap[0]) / 2 + WorldmapWMap[0] - WorldmapGroupCurX;
            WorldmapOffsetY = (WorldmapWMap[3] - WorldmapWMap[1]) / 2 + WorldmapWMap[1] - WorldmapGroupCurY;
            GmapTrace.clear();

            int w = GM_MAXX;
            int h = GM_MAXY;
            if( WorldmapOffsetX > WorldmapWMap[0] )
                WorldmapOffsetX = WorldmapWMap[0];
            if( WorldmapOffsetY > WorldmapWMap[1] )
                WorldmapOffsetY = WorldmapWMap[1];
            if( WorldmapOffsetX < WorldmapWMap[2] - w )
                WorldmapOffsetX = WorldmapWMap[2] - w;
            if( WorldmapOffsetY < WorldmapWMap[3] - h )
                WorldmapOffsetY = WorldmapWMap[3] - h;

            SetCurMode( CURSOR_DEFAULT );
        }

        // Car master id
        Bin >> GmapCar.MasterId;

        SAFEREL( GmapCar.Car );

        WorldmapActive = true;
    }

    if( FLAG( info_flags, GM_INFO_ZONES_FOG ) )
    {
        Bin.Pop( (char*)WorldmapFog.GetData(), GM_ZONES_FOG_SIZE );
    }

    if( FLAG( info_flags, GM_INFO_FOG ) )
    {
        uint16 zx, zy;
        uint8  fog;
        Bin >> zx;
        Bin >> zy;
        Bin >> fog;
        WorldmapFog.Set2Bit( zx, zy, fog );
    }

    if( FLAG( info_flags, GM_INFO_CRITTERS ) )
    {
        ClearCritters();
        // After wait AddCritters
    }

    CHECK_IN_BUFF_ERROR;
}

void FOClient::Net_OnGlobalEntrances()
{
    uint  msg_len;
    uint  loc_id;
    uint8 count;
    bool  entrances[0x100];
    memzero( entrances, sizeof(entrances) );
    Bin >> msg_len;
    Bin >> loc_id;
    Bin >> count;

    for( int i = 0; i < count; i++ )
    {
        uint8 e;
        Bin >> e;
        entrances[e] = true;
    }

    CHECK_IN_BUFF_ERROR;

    WorldmapShowEntrancesLocId = loc_id;
    memcpy( WorldmapShowEntrances, entrances, sizeof(entrances) );
}

void FOClient::Net_OnFollow()
{
    uint   rule;
    uint8  follow_type;
    uint16 map_pid;
    uint   wait_time;
    Bin >> rule;
    Bin >> follow_type;
    Bin >> map_pid;
    Bin >> wait_time;

    ShowScreen( CLIENT_SCREEN_DIALOGBOX );
    DlgboxType = DIALOGBOX_FOLLOW;
    FollowRuleId = rule;
    FollowType = follow_type;
    FollowMap = map_pid;
    DlgboxWait = Timer::GameTick() + wait_time;

    // Find rule
    char       cr_name[64];
    CritterCl* cr = GetCritter( rule );
    Str::Copy( cr_name, cr ? cr->GetName() : MsgGame->GetStr( STR_FOLLOW_UNKNOWN_CRNAME ) );
    // Find map
    char map_name[64];
    Str::Copy( map_name, map_pid ? "local map" : MsgGame->GetStr( STR_FOLLOW_GMNAME ) );

    switch( FollowType )
    {
        case FOLLOW_PREP:
            Str::Copy( DlgboxText, FmtGameText( STR_FOLLOW_PREP, cr_name, map_name ) );
            break;
        case FOLLOW_FORCE:
            Str::Copy( DlgboxText, FmtGameText( STR_FOLLOW_FORCE, cr_name, map_name ) );
            break;
        default:
            WriteLogF( _FUNC_, " - Error FollowType\n" );
            Str::Copy( DlgboxText, "ERROR!" );
            break;
    }

    DlgboxButtonText[0] = MsgGame->GetStr( STR_DIALOGBOX_FOLLOW );
    DlgboxButtonText[1] = MsgGame->GetStr( STR_DIALOGBOX_CANCEL );
    DlgboxButtonsCount = 2;
}

void FOClient::Net_OnAutomapsInfo()
{
    uint   msg_len;
    bool   clear;
    uint16 locs_count;
    Bin >> msg_len;
    Bin >> clear;

    if( clear )
    {
        Automaps.clear();
        AutomapWaitPids.clear();
        AutomapReceivedPids.clear();
        AutomapPoints.clear();
        AutomapCurMapPid = 0;
        AutomapScrX = 0.0f;
        AutomapScrY = 0.0f;
        AutomapZoom = 1.0f;
    }

    Bin >> locs_count;
    for( uint16 i = 0; i < locs_count; i++ )
    {
        uint   loc_id;
        uint16 loc_pid;
        uint16 maps_count;
        Bin >> loc_id;
        Bin >> loc_pid;
        Bin >> maps_count;

        auto it = std::find( Automaps.begin(), Automaps.end(), loc_id );

        // Delete from collection
        if( !maps_count )
        {
            if( it != Automaps.end() )
                Automaps.erase( it );
        }
        // Add or modify
        else
        {
            Automap amap;
            amap.LocId = loc_id;
            amap.LocPid = loc_pid;
            amap.LocName = MsgGM->GetStr( STR_GM_NAME_( loc_pid ) );

            for( uint16 j = 0; j < maps_count; j++ )
            {
                uint16 map_pid;
                Bin >> map_pid;

                amap.MapPids.push_back( map_pid );
                amap.MapNames.push_back( MsgGM->GetStr( STR_MAP_NAME_( map_pid ) ) );
            }

            if( it != Automaps.end() )
                *it = amap;
            else
                Automaps.push_back( amap );
        }
    }

    CHECK_IN_BUFF_ERROR;
}

void FOClient::Net_OnViewMap()
{
    uint16 hx, hy;
    uint   loc_id, loc_ent;
    Bin >> hx;
    Bin >> hy;
    Bin >> loc_id;
    Bin >> loc_ent;

    if( !HexMngr.IsMapLoaded() )
        return;

    HexMngr.FindSetCenter( hx, hy );
    SndMngr.PlayAmbient( MsgGM->GetStr( STR_MAP_AMBIENT_( HexMngr.GetCurPidMap() ) ) );
    ShowMainScreen( CLIENT_MAIN_SCREEN_GAME );
    ScreenFadeOut();
    HexMngr.RebuildLight();
    ShowScreen( CLIENT_SCREEN_WM_TOWNVIEW );

    if( loc_id )
    {
        TViewType = TOWN_VIEW_FROM_GLOBAL;
        TViewGmapLocId = loc_id;
        TViewGmapLocEntrance = loc_ent;
    }
}
