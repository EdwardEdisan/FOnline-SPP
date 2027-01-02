#include "Core.h"

#include "Client.h"
#include "LocalSession.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

// Interpolate only the map display. Scripts and timers always see the server clock.
uint FOClient::TravelDisplaySecond()
{
    if( travelDuration )
    {
        const uint elapsed = Timer::GameTick() - travelStart;
        if( WorldmapGroupSpeed > 0 && !WorldmapWait && elapsed < travelDuration &&
            GameOpt.FullSecond >= travelTo && IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ) )
            return travelFrom + uint( uint64( travelTo - travelFrom ) * elapsed / travelDuration );
        travelDuration = 0;
    }
    return GameOpt.FullSecond;
}

void FOClient::SyncTravelDisplay( uint previous )
{
    const uint target = GameOpt.FullSecond;
    if( travelDuration && target == travelTo )
        return;
    travelDuration = 0;
    if( WorldmapGroupSpeed <= 0 || WorldmapWait || !IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ) ||
        !LocalSession::CanEdit() || !previous || target <= previous || target - previous < 1500 || target - previous > 3600 )
        return;
    travelFrom = previous;
    travelTo = target;
    travelStart = Timer::GameTick();
    travelDuration = GameOpt.GlobalMapMoveTime;
}

bool FOClient::WorldmapActive;
float FOClient::WorldmapZoom;
int FOClient::WorldmapOffsetX, FOClient::WorldmapOffsetY;
int FOClient::WorldmapGroupCurX, FOClient::WorldmapGroupCurY, FOClient::WorldmapGroupToX, FOClient::WorldmapGroupToY;
bool FOClient::WorldmapWait;
float FOClient::WorldmapGroupSpeed;

#define GMAP_LOC_ALPHA    (60)
#define GMAP_MOVE_TICK    (50)

void FOClient::WorldmapNullParams()
{
    GmapGroupRealOldX = 0;
    GmapGroupRealOldY = 0;
    GmapGroupRealCurX = 0;
    GmapGroupRealCurY = 0;
    WorldmapGroupCurX = 0;
    WorldmapGroupCurY = 0;
    WorldmapGroupToX = 0;
    WorldmapGroupToY = 0;
    WorldmapGroupSpeed = 0.0f;
    WorldmapWait = false;
    GmapTabsLastScr = 0;
    GmapCurHoldBLocId = 0;
    GmapHoldX = GmapHoldY = 0;
    GmapLoc.clear();
    SAFEREL( GmapCar.Car );
    GmapCar.MasterId = 0;
    WorldmapFog.Fill( 0 );
    WorldmapActive = false;
    ClearCritters();
    GmapTrace.clear();
}

void FOClient::WorldmapProcess()
{
    if( !WorldmapActive )
    {
        SetCurMode( CURSOR_WAIT );
        return;
    }

    if( WorldmapActive && !WorldmapWait )
    {
        // Process moving, scroll, path tracing
        if( WorldmapGroupSpeed != 0.0f )
        {
            int proc = (int)( (float)(Timer::GameTick() - GmapMoveTick) / (float)GameOpt.GlobalMapMoveTime * 100.0f );
            if( proc > 100 )
                proc = 100;
            int old_x = WorldmapGroupCurX;
            int old_y = WorldmapGroupCurY;
            WorldmapGroupCurX = GmapGroupRealOldX + (GmapGroupRealCurX - GmapGroupRealOldX) * proc / 100;
            WorldmapGroupCurY = GmapGroupRealOldY + (GmapGroupRealCurY - GmapGroupRealOldY) * proc / 100;

            if( WorldmapGroupCurX != old_x || WorldmapGroupCurY != old_y )
            {
                WorldmapOffsetX += (int)( (old_x - WorldmapGroupCurX) / WorldmapZoom );
                WorldmapOffsetY += (int)( (old_y - WorldmapGroupCurY) / WorldmapZoom );

                GMAP_CHECK_MAPSCR;

                static uint point_tick = 0;
                if( Timer::GameTick() >= point_tick )
                {
                    if( GmapTrace.empty() || GmapTrace[0].first != old_x || GmapTrace[0].second != old_y )
                        GmapTrace.push_back( PAIR( old_x, old_y ) );
                    point_tick = Timer::GameTick() + GM_TRACE_TIME;
                }
            }
        }
        else
        {
            GmapTrace.clear();
        }
    }

    if( IfaceHold == IFACE_GMAP_TABSCRUP ) // Scroll Up
    {
        if( IsCurInRect( WorldmapBTabsScrUp ) )
        {
            if( Timer::FastTick() - GmapTabsLastScr >= 10 )
            {
                if( WorldmapTabNextX )
                    WorldmapTabsScrX -= (Timer::FastTick() - GmapTabsLastScr) / 5;
                if( WorldmapTabNextY )
                    WorldmapTabsScrY -= (Timer::FastTick() - GmapTabsLastScr) / 5;
                if( WorldmapTabsScrX < 0 )
                    WorldmapTabsScrX = 0;
                if( WorldmapTabsScrY < 0 )
                    WorldmapTabsScrY = 0;
                GmapTabsLastScr = Timer::FastTick();
            }
        }
        else
        {
            IfaceHold = IFACE_NONE;
        }
    }

    if( IfaceHold == IFACE_GMAP_TABSCRDW ) // Scroll down
    {
        if( IsCurInRect( WorldmapBTabsScrDn ) )
        {
            int tabs_count = 0;
            for( uint i = 0, j = (uint)GmapLoc.size(); i < j; i++ )
            {
                GmapLocation& loc = GmapLoc[i];
                if( MsgGM->Count( STR_GM_LABELPIC_( loc.LocPid ) ) && ResMngr.GetIfaceAnim( Str::GetHash( MsgGM->GetStr( STR_GM_LABELPIC_( loc.LocPid ) ) ) ) )
                    tabs_count++;
            }

            if( Timer::FastTick() - GmapTabsLastScr >= 10 )
            {
                if( WorldmapTabNextX )
                {
                    WorldmapTabsScrX += (Timer::FastTick() - GmapTabsLastScr) / 5;
                    if( WorldmapTabsScrX > WorldmapWTab.W() * tabs_count )
                        WorldmapTabsScrX = WorldmapWTab.W() * tabs_count;
                }
                if( WorldmapTabNextY )
                {
                    WorldmapTabsScrY += (Timer::FastTick() - GmapTabsLastScr) / 5;
                    if( WorldmapTabsScrY > WorldmapWTab.H() * tabs_count )
                        WorldmapTabsScrY = WorldmapWTab.H() * tabs_count;
                }
                GmapTabsLastScr = Timer::FastTick();
            }
        }
        else
        {
            IfaceHold = IFACE_NONE;
        }
    }
}

void FOClient::GmapDraw()
{
    if( !WorldmapActive )
    {
        SprMngr.DrawSprite( WorldmapWMainPic, WorldmapX, WorldmapY );
        return;
    }

    // World map
    int wmx = 0, wmy = 0;
    for( uint py = 0; py < WorldmapTilesY; py++ )
    {
        wmx = 0;
        for( uint px = 0; px < WorldmapTilesX; px++ )
        {
            uint index = py * WorldmapTilesX + px;
            if( index >= WorldmapPic.size() )
                continue;

            if( !WorldmapPic[index] )
            {
                SprMngr.SurfType = RES_GLOBAL_MAP;
                WorldmapPic[index] = SprMngr.LoadAnimation( Str::FormatBuf( WorldmapTilesPic, index ), PATH_ART_INTRFACE, ANIM_USE_DUMMY );
                SprMngr.SurfType = RES_NONE;
            }
            if( !WorldmapPic[index] )
                continue;

            SpriteInfo* spr_inf = SprMngr.GetSpriteInfo( WorldmapPic[index]->GetCurSprId() );
            if( !spr_inf )
                continue;

            int w = spr_inf->Width;
            int h = spr_inf->Height;

            // Quantize shared edges once per coordinate. A fitted sprite can leave a
            // fractional gap because each axis has a different rounded extent.
            const int left = int( wmx / WorldmapZoom ) + WorldmapOffsetX;
            const int top = int( wmy / WorldmapZoom ) + WorldmapOffsetY;
            const int right = int( (wmx + w) / WorldmapZoom ) + WorldmapOffsetX;
            const int bottom = int( (wmy + h) / WorldmapZoom ) + WorldmapOffsetY;
            if( left < WorldmapWMap.R && right > WorldmapWMap.L &&
                top < WorldmapWMap.B && bottom > WorldmapWMap.T )
            {
                const int width = right - left;
                const int height = bottom - top;
                SprMngr.DrawSpritePattern( WorldmapPic[index]->GetCurSprId(), left, top,
                                           width, height, width, height );
            }

            wmx += w;
            if( px == WorldmapTilesX - 1 )
                wmy += h;
        }
    }

    // Script draw
    DrawIfaceLayer( 100 );

    // Global map fog
    int fog_l = 0;
    int fog_r = GameOpt.GlobalMapWidth;
    int fog_t = 0;
    int fog_b = GameOpt.GlobalMapHeight;
    WorldmapFogPix.clear();
    for( int zx = fog_l; zx <= fog_r; zx++ )
    {
        for( int zy = fog_t; zy <= fog_b; zy++ )
        {
            int val = WorldmapFog.Get2Bit( zx, zy );
            if( val == WORLDMAP_FOG_NONE )
                continue;
            uint color = COLOR_ARGB( 0xFF, 0, 0, 0 );      // GM_FOG_FULL
            if( val == WORLDMAP_FOG_HALF )
                color = COLOR_ARGB( 0x7F, 0, 0, 0 );
            else if( val == WORLDMAP_FOG_HALF_EX )
                color = COLOR_ARGB( 0x3F, 0, 0, 0 );
            float l = float(zx * GM_ZONE_LEN) / WorldmapZoom + WorldmapOffsetX;
            float t = float(zy * GM_ZONE_LEN) / WorldmapZoom + WorldmapOffsetY;
            float r = float((zx + 1) * GM_ZONE_LEN) / WorldmapZoom + WorldmapOffsetX;
            float b = float((zy + 1) * GM_ZONE_LEN) / WorldmapZoom + WorldmapOffsetY;
            SprMngr.PrepareSquare( WorldmapFogPix, RectF( l, t, r, b ), color );
        }
    }
    SprMngr.DrawPoints( WorldmapFogPix, DRAW_PRIMITIVE_TRIANGLELIST );

    // Locations on map
    for( auto it = GmapLoc.begin(); it != GmapLoc.end(); ++it )
    {
        GmapLocation& loc = (*it);
        int radius = loc.Radius;       // MsgGM->GetInt(STR_GM_RADIUS(loc.LocPid));
        if( radius <= 0 )
            radius = 6;
        int loc_pic_x1 = (int)( (loc.LocWx - radius) / WorldmapZoom ) + WorldmapOffsetX;
        int loc_pic_y1 = (int)( (loc.LocWy - radius) / WorldmapZoom ) + WorldmapOffsetY;
        int loc_pic_x2 = (int)( (loc.LocWx + radius) / WorldmapZoom ) + WorldmapOffsetX;
        int loc_pic_y2 = (int)( (loc.LocWy + radius) / WorldmapZoom ) + WorldmapOffsetY;
        if( loc_pic_x1 <= WorldmapWMap[2] && loc_pic_y1 <= WorldmapWMap[3] && loc_pic_x2 >= WorldmapWMap[0] && loc_pic_y2 >= WorldmapWMap[1] )
        {
            SprMngr.DrawSpriteSize( WorldmapLocPic, loc_pic_x1, loc_pic_y1,
                                    (float)(loc_pic_x2 - loc_pic_x1), (float)(loc_pic_y2 - loc_pic_y1),
                                    true, false, loc.Color ? loc.Color : COLOR_ARGB( GMAP_LOC_ALPHA, 0, 255, 0 ) );
        }
    }

    // On map
    if( WorldmapWait )
    {
        AnyFrames* pic = ( (Timer::GameTick() % 1000) < 500 ? WorldmapPLightPic0 : WorldmapPLightPic1 );
        SpriteInfo* si = SprMngr.GetSpriteInfo( pic->GetCurSprId() );
        if( si )
            SprMngr.DrawSprite( pic, (int)(WorldmapGroupCurX / WorldmapZoom) + WorldmapOffsetX - si->Width / 2, (int)(WorldmapGroupCurY / WorldmapZoom) + WorldmapOffsetY - si->Height / 2 );
    }
    else
    {
        if( WorldmapGroupSpeed != 0.0f )
        {
            SpriteInfo* si;
            if( (si = SprMngr.GetSpriteInfo( WorldmapPGr->GetCurSprId() )) != NULL )
                SprMngr.DrawSprite( WorldmapPGr, (int)(WorldmapGroupCurX / WorldmapZoom) + WorldmapOffsetX - si->Width / 2, (int)(WorldmapGroupCurY / WorldmapZoom) + WorldmapOffsetY - si->Height / 2 );
            if( (si = SprMngr.GetSpriteInfo( WorldmapPTarg->GetCurSprId() )) != NULL )
                SprMngr.DrawSprite( WorldmapPTarg, (int)(WorldmapGroupToX / WorldmapZoom) + WorldmapOffsetX - si->Width / 2, (int)(WorldmapGroupToY / WorldmapZoom) + WorldmapOffsetY - si->Height / 2 );
        }
        else
        {
            SpriteInfo* si;
            if( IfaceHold == IFACE_GMAP_TOLOC )
            {
                if( (si = SprMngr.GetSpriteInfo( WorldmapPStayDn->GetCurSprId() )) != NULL )
                    SprMngr.DrawSprite( WorldmapPStayDn, (int)(WorldmapGroupCurX / WorldmapZoom) + WorldmapOffsetX - si->Width / 2, (int)(WorldmapGroupCurY / WorldmapZoom) + WorldmapOffsetY - si->Height / 2 );
            }
            else
            {
                if( (si = SprMngr.GetSpriteInfo( WorldmapPStay->GetCurSprId() )) != NULL )
                    SprMngr.DrawSprite( WorldmapPStay, (int)(WorldmapGroupCurX / WorldmapZoom) + WorldmapOffsetX - si->Width / 2, (int)(WorldmapGroupCurY / WorldmapZoom) + WorldmapOffsetY - si->Height / 2 );
            }
        }
    }

    // Trace
    static PointVec gt;
    gt.clear();
    for( auto it = GmapTrace.begin(), end = GmapTrace.end(); it != end; ++it )
        gt.push_back( PrepPoint( (int)( (*it).first / WorldmapZoom ) + WorldmapOffsetX, (int)( (*it).second / WorldmapZoom ) + WorldmapOffsetY, 0xFFFF0000 ) );
    SprMngr.DrawPoints( gt, DRAW_PRIMITIVE_POINTLIST );

    // Script draw
    DrawIfaceLayer( 101 );

    // Cut off map
    SprMngr.DrawPoints( WorldmapMapCutOff, DRAW_PRIMITIVE_TRIANGLELIST );

    // Tabs pics
    int cur_tabx = WorldmapWTabs[0] - WorldmapTabsScrX;
    int cur_taby = WorldmapWTabs[1] - WorldmapTabsScrY;

    for( uint i = 0, j = (uint)GmapLoc.size(); i < j; i++ )
    {
        GmapLocation& loc = GmapLoc[i];

        if( !MsgGM->Count( STR_GM_LABELPIC_( loc.LocPid ) ) )
            continue;
        AnyFrames* tab_pic = ResMngr.GetIfaceAnim( Str::GetHash( MsgGM->GetStr( STR_GM_LABELPIC_( loc.LocPid ) ) ) );
        if( !tab_pic )
            continue;

        SprMngr.DrawSprite( WorldmapPWTab, cur_tabx, cur_taby );
        SprMngr.DrawSprite( tab_pic, WorldmapWTabLoc[0] + cur_tabx, WorldmapWTabLoc[1] + cur_taby );

        if( IfaceHold == IFACE_GMAP_TABBTN && GmapCurHoldBLocId == loc.LocId )   // Button down
            SprMngr.DrawSprite( WorldmapPBTabLoc, WorldmapBTabLoc[0] + cur_tabx, WorldmapBTabLoc[1] + cur_taby );

        cur_tabx += WorldmapTabNextX;
        cur_taby += WorldmapTabNextY;
        if( cur_tabx > WorldmapWTabs[2] || cur_taby > WorldmapWTabs[3] )
            break;
    }

    // Empty tabs
    while( true )
    {
        if( cur_tabx > WorldmapWTabs[2] || cur_taby > WorldmapWTabs[3] )
            break;
        SprMngr.DrawSprite( WorldmapPWBlankTab, cur_tabx, cur_taby );
        cur_tabx += WorldmapTabNextX;
        cur_taby += WorldmapTabNextY;
    }

    // Main pic
    SprMngr.DrawSprite( WorldmapWMainPic, WorldmapX, WorldmapY );

    // Buttons
    switch( IfaceHold )
    {
        case IFACE_GMAP_TOWN:
            SprMngr.DrawSprite( WorldmapPBTownDw, WorldmapBTown[0], WorldmapBTown[1] );
            break;
        case IFACE_GMAP_TABSCRUP:
            SprMngr.DrawSprite( WorldmapPTabScrUpDw, WorldmapBTabsScrUp[0], WorldmapBTabsScrUp[1] );
            break;
        case IFACE_GMAP_TABSCRDW:
            SprMngr.DrawSprite( WorldmapPTabScrDwDw, WorldmapBTabsScrDn[0], WorldmapBTabsScrDn[1] );
            break;
        case IFACE_GMAP_INV:
            SprMngr.DrawSprite( WorldmapBInvPicDown, WorldmapBInv[0], WorldmapBInv[1] );
            break;
        case IFACE_GMAP_MENU:
            SprMngr.DrawSprite( WorldmapBMenuPicDown, WorldmapBMenu[0], WorldmapBMenu[1] );
            break;
        case IFACE_GMAP_CHA:
            SprMngr.DrawSprite( WorldmapBChaPicDown, WorldmapBCha[0], WorldmapBCha[1] );
            break;
        case IFACE_GMAP_PIP:
            SprMngr.DrawSprite( WorldmapBPipPicDown, WorldmapBPip[0], WorldmapBPip[1] );
            break;
        case IFACE_GMAP_FIX:
            SprMngr.DrawSprite( WorldmapBFixPicDown, WorldmapBFix[0], WorldmapBFix[1] );
            break;
        default:
            break;
    }

    // Car
    Item* car = GmapGetCar();
    if( car )
    {
        SprMngr.DrawSpriteSize( car->GetCurSprId(), WorldmapWCar.L, WorldmapWCar.T, (float)WorldmapWCar.W(), (float)WorldmapWCar.H(), false, true );
        SprMngr.DrawStr( WorldmapWCar, FmtItemLook( car, ITEM_LOOK_WM_CAR ), FONT_FLAG_CENTERX | FONT_FLAG_BOTTOM, COLOR_TEXT, mapFont );
    }

    // Day time
    const DateTime shown = Timer::GetGameTime( TravelDisplaySecond() );
    int gh = shown.Hour + 11;
    if( gh >= 24 )
        gh -= 24;
    AnimRun( WorldmapWDayTimeAnim, ANIMRUN_SET_FRM( gh ) );
    SprMngr.DrawSprite( AnimGetCurSpr( WorldmapWDayTimeAnim ), WorldmapWDayTime[0], WorldmapWDayTime[1] );

    // Lock
    if( Chosen && !Chosen->IsGmapRule() )
        SprMngr.DrawStr( WorldmapWLock, MsgGame->GetStr( STR_GMAP_LOCKED ), FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );

    // Critters
    int pos = 0;
    for( auto it = HexMngr.GetCritters().begin(); it != HexMngr.GetCritters().end(); it++, pos++ )
    {
        CritterCl* cr = (*it).second;
        SprMngr.DrawStr( Rect( WorldmapWName, WorldmapWNameStepX * pos, WorldmapWNameStepY * pos ), cr->GetName(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERY, cr->IsGmapRule() ? COLOR_TEXT_DGREEN : COLOR_TEXT, mapFont );
        SprMngr.DrawStr( Rect( WorldmapWName, WorldmapWNameStepX * pos, WorldmapWNameStepY * pos ), cr->IsOffline() ? "offline" : "online", FONT_FLAG_NOBREAK | FONT_FLAG_CENTERR, cr->IsOffline() ? COLOR_TEXT_DDRED : COLOR_TEXT_DDGREEN, FONT_TYPE_SPECIAL );
    }

    // Map coord
    if( GetActiveScreen() == CLIENT_SCREEN_NONE && IsCurInRect( WorldmapWMap ) && !IsLMenu() )
    {
        int cx = (int)( (GameOpt.MouseX - WorldmapOffsetX) * WorldmapZoom );
        int cy = (int)( (GameOpt.MouseY - WorldmapOffsetY) * WorldmapZoom );
        if( WorldmapFog.Get2Bit( GM_ZONE( cx ), GM_ZONE( cy ) ) != WORLDMAP_FOG_FULL )
        {
            GmapLocation* cur_loc = NULL;
            for( auto it = GmapLoc.begin(); it != GmapLoc.end(); ++it )
            {
                GmapLocation& loc = (*it);
                uint radius = loc.Radius;               // MsgGM->GetInt(STR_GM_RADIUS(loc.LocPid));
                if( !radius || !MsgGM->Count( STR_GM_NAME_( loc.LocPid ) ) || !MsgGM->Count( STR_GM_INFO_( loc.LocPid ) ) )
                    continue;
                if( DistSqrt( loc.LocWx, loc.LocWy, cx, cy ) <= radius )
                {
                    cur_loc = &loc;
                    break;
                }
            }

            SpriteInfo* si = SprMngr.GetSpriteInfo( CurPDef->GetCurSprId() );
            if( Chosen )
            {
                SprMngr.DrawStr( Rect( GameOpt.MouseX + si->Width, GameOpt.MouseY + si->Height, GameOpt.MouseX + si->Width + 200, GameOpt.MouseY + si->Height + 500 ), cur_loc ?
                                 FmtGameText( STR_GMAP_CUR_LOC_INFO, cx, cy, GM_ZONE( cx ), GM_ZONE( cy ), MsgGM->GetStr( STR_GM_NAME_( cur_loc->LocPid ) ), MsgGM->GetStr( STR_GM_INFO_( cur_loc->LocPid ) ) ) :
                                 FmtGameText( STR_GMAP_CUR_INFO, cx, cy, GM_ZONE( cx ), GM_ZONE( cy ) ), 0, 0, mapFont );
            }
            else if( cur_loc )
            {
                SprMngr.DrawStr( Rect( GameOpt.MouseX + si->Width, GameOpt.MouseY + si->Height, GameOpt.MouseX + si->Width + 200, GameOpt.MouseY + si->Height + 500 ),
                                 FmtGameText( STR_GMAP_LOC_INFO, MsgGM->GetStr( STR_GM_NAME_( cur_loc->LocPid ) ), MsgGM->GetStr( STR_GM_INFO_( cur_loc->LocPid ) ) ), 0, 0, mapFont );
            }
        }
    }

    // Time
    SprMngr.DrawStr( Rect( WorldmapWTime ), Str::FormatBuf( "%02d", shown.Day ), 0, COLOR_IFACE, FONT_TYPE_NUM );                              // Day
    const int mval = '0' + shown.Month - 1 + 0x30;                                                                                                  // Month
    SprMngr.DrawStr( Rect( WorldmapWTime, 26, 1 ), Str::FormatBuf( "%c", mval ), 0, COLOR_IFACE, FONT_TYPE_NUM );                                // Month
    SprMngr.DrawStr( Rect( WorldmapWTime, 62, 0 ), Str::FormatBuf( "%04d", shown.Year ), 0, COLOR_IFACE, FONT_TYPE_NUM );                      // Year
    SprMngr.DrawStr( Rect( WorldmapWTime, 107, 0 ), Str::FormatBuf( "%02d%02d", shown.Hour, shown.Minute ), 0, COLOR_IFACE, FONT_TYPE_NUM ); // Hour,Minute
}

void FOClient::GmapTownDraw()
{
    if( !WorldmapActive )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
        return;
    }



    if( DistSqrt( GmapTownLoc.LocWx, GmapTownLoc.LocWy, WorldmapGroupCurX, WorldmapGroupCurY ) > GmapTownLoc.Radius )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
        return;
    }

    SpriteInfo* si = SprMngr.GetSpriteInfo( GmapTownPic->GetCurSprId() );
    if( si )
        SprMngr.DrawSprite( GmapTownPic, (MODE_WIDTH - si->Width) / 2, (MODE_HEIGHT - si->Height) / 2 );

    if( !Chosen || !Chosen->IsGmapRule() )
        return;

    for( uint i = 0; i < GmapTownTextPos.size(); i++ )
    {
        if( GmapTownLoc.LocId != WorldmapShowEntrancesLocId || !WorldmapShowEntrances[i] )
            continue;

        // Enter to entrance
        if( Chosen && Chosen->IsGmapRule() )
        {
            AnyFrames* pic = WorldmapPTownInPic;
            if( IfaceHold == IFACE_GMAP_TOWN_BUT && GmapTownCurButton == (int)i )
                pic = WorldmapPTownInPicDn;
            SprMngr.DrawSprite( pic, GmapTownTextPos[i][0] + WorldmapPTownInOffsX, GmapTownTextPos[i][1] + WorldmapPTownInOffsY );
        }

        // View entrance
        AnyFrames* pic = WorldmapPTownViewPic;
        if( IfaceHold == IFACE_GMAP_VIEW_BUT && GmapTownCurButton == (int)i )
            pic = WorldmapPTownViewPicDn;
        SprMngr.DrawSprite( pic, GmapTownTextPos[i][0] + WorldmapPTownViewOffsX, GmapTownTextPos[i][1] + WorldmapPTownViewOffsY );
    }

    for( uint i = 0; i < GmapTownTextPos.size(); i++ )
    {
        if( GmapTownLoc.LocId != WorldmapShowEntrancesLocId || !WorldmapShowEntrances[i] )
            continue;
        SprMngr.DrawStr( GmapTownTextPos[i], GmapTownText[i].c_str(), 0, 0, mapFont );
    }
}

void FOClient::GmapLMouseDown()
{
    IfaceHold = IFACE_NONE;

    // Town picture
    if( GetActiveScreen() == CLIENT_SCREEN_WM_TOWN )
    {
        for( uint i = 0; i < GmapTownTextPos.size(); i++ )
        {
            if( GmapTownLoc.LocId != WorldmapShowEntrancesLocId || !WorldmapShowEntrances[i] )
                continue;
            Rect& r = GmapTownTextPos[i];

            // Enter to entrance
            if( Chosen && Chosen->IsGmapRule() && IsCurInRect( r, WorldmapPTownInOffsX, WorldmapPTownInOffsY ) &&
                SprMngr.IsPixNoTransp( WorldmapPTownInPicMask->GetCurSprId(), GameOpt.MouseX - r[0] - WorldmapPTownInOffsX, GameOpt.MouseY - r[1] - WorldmapPTownInOffsY, false ) )
            {
                IfaceHold = IFACE_GMAP_TOWN_BUT;
                GmapTownCurButton = i;
                break;
            }

            // View entrance
            if( IsCurInRect( r, WorldmapPTownViewOffsX, WorldmapPTownViewOffsY ) &&
                SprMngr.IsPixNoTransp( WorldmapPTownViewPicMask->GetCurSprId(), GameOpt.MouseX - r[0] - WorldmapPTownViewOffsX, GameOpt.MouseY - r[1] - WorldmapPTownViewOffsY, false ) )
            {
                IfaceHold = IFACE_GMAP_VIEW_BUT;
                GmapTownCurButton = i;
                break;
            }
        }

        return;
    }

    // Main screen
    if( IsCurInRect( WorldmapBInv ) )
        IfaceHold = IFACE_GMAP_INV;
    else if( IsCurInRect( WorldmapBMenu ) )
        IfaceHold = IFACE_GMAP_MENU;
    else if( IsCurInRect( WorldmapBCha ) )
        IfaceHold = IFACE_GMAP_CHA;
    else if( IsCurInRect( WorldmapBPip ) )
        IfaceHold = IFACE_GMAP_PIP;
    else if( IsCurInRect( WorldmapBFix ) )
        IfaceHold = IFACE_GMAP_FIX;
    else if( IsCurInRect( WorldmapBTabsScrUp ) )
    {
        IfaceHold = IFACE_GMAP_TABSCRUP;
        GmapTabsLastScr = Timer::FastTick();
    }
    else if( IsCurInRect( WorldmapBTabsScrDn ) )
    {
        IfaceHold = IFACE_GMAP_TABSCRDW;
        GmapTabsLastScr = Timer::FastTick();
    }
    else
    {
        int pos = 0;
        for( auto it = HexMngr.GetCritters().begin(); it != HexMngr.GetCritters().end(); it++, pos++ )
        {

            if( !IsCurInRect( Rect( WorldmapWName, WorldmapWNameStepX * pos, WorldmapWNameStepY * pos ) ) )
                continue;
            LMenuTryActivate();
            return;
        }
    }

    if( IfaceHold == IFACE_NONE && Chosen && Chosen->IsGmapRule() )
    {
        if( IsCurInRect( WorldmapBTown ) )
        {
            IfaceHold = IFACE_GMAP_TOWN;
        }
        else if( IsCurInRect( WorldmapWTabs ) )
        {
            GmapCurHoldBLocId = GmapGetMouseTabLocId();
            if( GmapCurHoldBLocId )
                IfaceHold = IFACE_GMAP_TABBTN;
        }
    }

    if( IfaceHold == IFACE_NONE && IsCurInRect( WorldmapWMap ) )
    {
        GmapHoldX = GameOpt.MouseX;
        GmapHoldY = GameOpt.MouseY;

        if( WorldmapGroupSpeed == 0.0f )
        {
            SpriteInfo* si = SprMngr.GetSpriteInfo( WorldmapPStayMask->GetCurSprId() );
            if( si )
            {
                int x = (int)(WorldmapGroupCurX / WorldmapZoom) + WorldmapOffsetX - si->Width / 2;
                int y = (int)(WorldmapGroupCurY / WorldmapZoom) + WorldmapOffsetY - si->Height / 2;

                if( GameOpt.MouseX >= x && GameOpt.MouseX <= x + si->Width && GameOpt.MouseY >= y && GameOpt.MouseY <= y + si->Height &&
                    SprMngr.IsPixNoTransp( WorldmapPStayMask->GetCurSprId(), GameOpt.MouseX - x, GameOpt.MouseY - y, false ) )
                {
                    IfaceHold = IFACE_GMAP_TOLOC;
                    return;
                }
            }
        }

        IfaceHold = IFACE_GMAP_MAP;
    }
}

void FOClient::GmapLMouseUp()
{
    if( GetActiveScreen() == CLIENT_SCREEN_WM_TOWN )
    {
        if( !IsCurInRect( GmapTownPicPos ) )
        {
            ShowScreen( CLIENT_SCREEN_NONE );
        }
        else if( IfaceHold == IFACE_GMAP_TOWN_BUT && GmapTownCurButton >= 0 && GmapTownCurButton < (int)GmapTownTextPos.size() &&
                 IsCurInRect( GmapTownTextPos[GmapTownCurButton], WorldmapPTownInOffsX, WorldmapPTownInOffsY ) &&
                 SprMngr.IsPixNoTransp( WorldmapPTownInPicMask->GetCurSprId(), GameOpt.MouseX - GmapTownTextPos[GmapTownCurButton][0] - WorldmapPTownInOffsX, GameOpt.MouseY - GmapTownTextPos[GmapTownCurButton][1] - WorldmapPTownInOffsY, false ) )
        {
            Net_SendRuleGlobal( GM_CMD_TOLOCAL, GmapTownLoc.LocId, GmapTownCurButton );
        }
        else if( IfaceHold == IFACE_GMAP_VIEW_BUT && GmapTownCurButton >= 0 && GmapTownCurButton < (int)GmapTownTextPos.size() &&
                 IsCurInRect( GmapTownTextPos[GmapTownCurButton], WorldmapPTownViewOffsX, WorldmapPTownViewOffsY ) &&
                 SprMngr.IsPixNoTransp( WorldmapPTownViewPicMask->GetCurSprId(), GameOpt.MouseX - GmapTownTextPos[GmapTownCurButton][0] - WorldmapPTownViewOffsX, GameOpt.MouseY - GmapTownTextPos[GmapTownCurButton][1] - WorldmapPTownViewOffsY, false ) )
        {
            Net_SendRuleGlobal( GM_CMD_VIEW_MAP, GmapTownLoc.LocId, GmapTownCurButton );
        }

        IfaceHold = IFACE_NONE;
        return;
    }

    if( (IfaceHold == IFACE_GMAP_TOLOC || IfaceHold == IFACE_GMAP_MAP) && IsCurInRect( WorldmapWMap ) && DistSqrt( GameOpt.MouseX, GameOpt.MouseY, GmapHoldX, GmapHoldY ) <= 2 )
    {
        if( IfaceHold == IFACE_GMAP_TOLOC )
        {
            SpriteInfo* si = SprMngr.GetSpriteInfo( WorldmapPStayMask->GetCurSprId() );
            if( si )
            {
                int x = (int)(WorldmapGroupCurX / WorldmapZoom) + WorldmapOffsetX - si->Width / 2;
                int y = (int)(WorldmapGroupCurY / WorldmapZoom) + WorldmapOffsetY - si->Height / 2;

                if( GameOpt.MouseX >= x && GameOpt.MouseX <= x + si->Width && GameOpt.MouseY >= y && GameOpt.MouseY <= y + si->Height &&
                    SprMngr.IsPixNoTransp( WorldmapPStayMask->GetCurSprId(), GameOpt.MouseX - x, GameOpt.MouseY - y, false ) )
                {
                    uint loc_id = 0;
                    for( auto it = GmapLoc.begin(); it != GmapLoc.end(); ++it )
                    {
                        GmapLocation& loc = (*it);
                        uint radius = loc.Radius;
                        if( !radius )
                            radius = 6;

                        if( DistSqrt( loc.LocWx, loc.LocWy, WorldmapGroupCurX, WorldmapGroupCurY ) <= radius )
                        {
                            loc_id = loc.LocId;
                            break;
                        }
                    }

                    Net_SendRuleGlobal( GM_CMD_TOLOCAL, loc_id, 0 );
                }
            }
        }
        else if( IfaceHold == IFACE_GMAP_MAP )
        {
            SpriteInfo* marker = WorldmapGroupSpeed > 0 && LocalSession::CanEdit() ?
                SprMngr.GetSpriteInfo( WorldmapPGr->GetCurSprId() ) : nullptr;
            if( marker && abs( GameOpt.MouseX - (int)(WorldmapGroupCurX / WorldmapZoom) - WorldmapOffsetX ) <= marker->Width / 2 &&
                abs( GameOpt.MouseY - (int)(WorldmapGroupCurY / WorldmapZoom) - WorldmapOffsetY ) <= marker->Height / 2 )
                Net_SendRuleGlobal( GM_CMD_STOP, 0, 0 );
            else
                Net_SendRuleGlobal( GM_CMD_SETMOVE, (int)( (GameOpt.MouseX - WorldmapOffsetX) * WorldmapZoom ), (int)( (GameOpt.MouseY - WorldmapOffsetY) * WorldmapZoom ) );
        }
    }
    else if( IfaceHold == IFACE_GMAP_TOWN && IsCurInRect( WorldmapBTown ) )
    {
        for( auto it = GmapLoc.begin(); it != GmapLoc.end(); ++it )
        {
            GmapLocation& loc = (*it);
            uint radius = loc.Radius;
            if( !radius )
                radius = 6;

            if( DistSqrt( loc.LocWx, loc.LocWy, WorldmapGroupCurX, WorldmapGroupCurY ) <= radius )
            {
                GmapTownLoc = loc;
                ShowScreen( CLIENT_SCREEN_WM_TOWN );
                break;
            }
        }
    }
    else if( IfaceHold == IFACE_GMAP_TABBTN && IsCurInRect( WorldmapWTabs ) )
    {
        uint loc_id = GmapGetMouseTabLocId();
        if( loc_id == GmapCurHoldBLocId )
        {
            for( uint i = 0, j = (uint)GmapLoc.size(); i < j; i++ )
            {
                GmapLocation& loc = GmapLoc[i];
                if( loc.LocId == loc_id )
                {
                    Net_SendRuleGlobal( GM_CMD_SETMOVE, loc.LocWx, loc.LocWy );
                    break;
                }
            }
        }
    }
    else if( IfaceHold == IFACE_GMAP_INV && IsCurInRect( WorldmapBInv ) )
        ShowScreen( CLIENT_SCREEN_INVENTORY );
    else if( IfaceHold == IFACE_GMAP_MENU && IsCurInRect( WorldmapBMenu ) )
        ShowScreen( CLIENT_SCREEN_MENU );
    else if( IfaceHold == IFACE_GMAP_CHA && IsCurInRect( WorldmapBCha ) )
    {
        ShowScreen( CLIENT_SCREEN_CHARACTER );
        if( Chosen && Chosen->Params[ST_UNSPENT_PERKS] )
            ShowScreen( CLIENT_SCREEN_PERK );
    }
    else if( IfaceHold == IFACE_GMAP_PIP && IsCurInRect( WorldmapBPip ) )
        ShowScreen( CLIENT_SCREEN_PIPBOY );
    else if( IfaceHold == IFACE_GMAP_FIX && IsCurInRect( WorldmapBFix ) )
        ShowScreen( CLIENT_SCREEN_FIXBOY );

    IfaceHold = IFACE_NONE;
}

void FOClient::GmapRMouseDown()
{
    if( IsCurInRect( WorldmapWMap ) )
    {
        IfaceHold = IFACE_GMAP_MOVE_MAP;
        WorldmapVectX = GameOpt.MouseX - WorldmapOffsetX;
        WorldmapVectY = GameOpt.MouseY - WorldmapOffsetY;
    }
}

void FOClient::GmapRMouseUp()
{
    IfaceHold = IFACE_NONE;
}

void FOClient::GmapMouseMove()
{
    if( IfaceHold == IFACE_GMAP_MOVE_MAP )
    {
        if( GameOpt.MouseX < WorldmapWMap[0] )
            GameOpt.MouseX = WorldmapWMap[0];
        if( GameOpt.MouseY < WorldmapWMap[1] )
            GameOpt.MouseY = WorldmapWMap[1];
        if( GameOpt.MouseX > WorldmapWMap[2] )
            GameOpt.MouseX = WorldmapWMap[2];
        if( GameOpt.MouseY > WorldmapWMap[3] )
            GameOpt.MouseY = WorldmapWMap[3];

        SetCurPos( GameOpt.MouseX, GameOpt.MouseY );

        WorldmapOffsetX = GameOpt.MouseX - WorldmapVectX;
        WorldmapOffsetY = GameOpt.MouseY - WorldmapVectY;

        GMAP_CHECK_MAPSCR;
    }
}

void FOClient::GmapKeyDown( uint8 dik, const char* dik_text [[maybe_unused]] )
{
    if( ConsoleActive )
        return;
    if( Keyb::CtrlDwn || Keyb::ShiftDwn || Keyb::AltDwn )
        return;

    switch( dik )
    {
        case DIK_HOME:
            WorldmapOffsetX = WorldmapWMap.W() / 2 + WorldmapWMap[0] - (int)(WorldmapGroupCurX / WorldmapZoom);
            WorldmapOffsetY = WorldmapWMap.H() / 2 + WorldmapWMap[1] - (int)(WorldmapGroupCurY / WorldmapZoom);
            GMAP_CHECK_MAPSCR;
            break;
        case DIK_C:
            ShowScreen( CLIENT_SCREEN_CHARACTER );
            if( Chosen && Chosen->Params[ST_UNSPENT_PERKS] )
                ShowScreen( CLIENT_SCREEN_PERK );
            break;
        case DIK_I:
            ShowScreen( CLIENT_SCREEN_INVENTORY );
            break;
        case DIK_P:
            ShowScreen( CLIENT_SCREEN_PIPBOY );
            break;
        case DIK_U:
            ShowScreen( CLIENT_SCREEN_FIXBOY );
            break;
        case DIK_O:
            ShowScreen( CLIENT_SCREEN_MENU );
            break;
        case DIK_SLASH:
            AddMess( MSGBOX_GAME, Str::FormatBuf( "Time: %02d.%02d.%d %02d:%02d:%02d x%u", GameOpt.Day, GameOpt.Month, GameOpt.Year, GameOpt.Hour, GameOpt.Minute, GameOpt.Second, GameOpt.TimeMultiplier ) );
            break;
        case DIK_EQUALS:
        case DIK_ADD:
            GameOpt.Light += 5;
            if( GameOpt.Light > 50 )
                GameOpt.Light = 50;
            SetDayTime( true );
            break;
        case DIK_MINUS:
        case DIK_SUBTRACT:
            GameOpt.Light -= 5;
            if( GameOpt.Light < 0 )
                GameOpt.Light = 0;
            SetDayTime( true );
            break;
        default:
            break;
    }
}

void FOClient::GmapChangeZoom( float offs, bool revert /* = false */ )
{
    if( !WorldmapActive )
        return;
    if( !IsCurInRect( WorldmapWMap ) )
        return;
    if( WorldmapZoom + offs > 2.0f )
        return;
    if( WorldmapZoom + offs < 0.2f )
        return;

    float scr_x = (float)(WorldmapWMap.CX() - WorldmapOffsetX) * WorldmapZoom;
    float scr_y = (float)(WorldmapWMap.CY() - WorldmapOffsetY) * WorldmapZoom;

    WorldmapZoom += offs;

    WorldmapOffsetX = (int)( (float)WorldmapWMap.CX() - scr_x / WorldmapZoom );
    WorldmapOffsetY = (int)( (float)WorldmapWMap.CY() - scr_y / WorldmapZoom );

    GMAP_CHECK_MAPSCR;

    if( !revert )
    {
        if( WorldmapOffsetX > WorldmapWMap.L || WorldmapOffsetY > WorldmapWMap.T ||
            WorldmapOffsetX < WorldmapWMap.R - GM_MAXX / WorldmapZoom || WorldmapOffsetY < WorldmapWMap.B - GM_MAXY / WorldmapZoom )
            GmapChangeZoom( -offs, true );
    }
}

Item* FOClient::GmapGetCar()
{
    return GmapCar.Car;
}

uint FOClient::GmapGetMouseTabLocId()
{
    if( IsCurInRect( WorldmapWTabs ) )
    {
        int tab_x = (GameOpt.MouseX - (WorldmapWTabs[0] - WorldmapTabsScrX) ) % WorldmapWTab.W();
        int tab_y = (GameOpt.MouseY - (WorldmapWTabs[1] - WorldmapTabsScrY) ) % WorldmapWTab.H();

        if( tab_x >= WorldmapBTabLoc[0] && tab_y >= WorldmapBTabLoc[1] && tab_x <= WorldmapBTabLoc[2] && tab_y <= WorldmapBTabLoc[3] )
        {
            int tab_pos = -1;
            if( WorldmapTabNextX )
                tab_pos = (GameOpt.MouseX - (WorldmapWTabs[0] - WorldmapTabsScrX) ) / WorldmapWTab.W();
            else if( WorldmapTabNextY )
                tab_pos = (GameOpt.MouseY - (WorldmapWTabs[1] - WorldmapTabsScrY) ) / WorldmapWTab.H();

            int cur_tab = 0;
            for( uint i = 0, j = (uint)GmapLoc.size(); i < j; i++ )
            {
                GmapLocation& loc = GmapLoc[i];

                // Skip na
                if( !MsgGM->Count( STR_GM_LABELPIC_( loc.LocPid ) ) )
                    continue;
                AnyFrames* tab_pic = ResMngr.GetIfaceAnim( Str::GetHash( MsgGM->GetStr( STR_GM_LABELPIC_( loc.LocPid ) ) ) );
                if( !tab_pic )
                    continue;

                // Get
                if( tab_pos == cur_tab )
                    return loc.LocId;

                cur_tab++;
            }
        }
    }
    return 0;
}

void FOClient::GmapFreeResources()
{
    for( uint i = 0, j = (uint)WorldmapPic.size(); i < j; i++ )
        WorldmapPic[i] = 0;
    SprMngr.FreeSurfaces( RES_GLOBAL_MAP );
}

void FOClient::TViewDraw()
{
    SprMngr.DrawSprite( TViewWMainPic, TViewWMain[0] + TViewX, TViewWMain[1] + TViewY );

    if( IfaceHold == IFACE_TOWN_VIEW_BACK )
        SprMngr.DrawSprite( TViewBBackPicDn, TViewBBack[0] + TViewX, TViewBBack[1] + TViewY );
    if( IfaceHold == IFACE_TOWN_VIEW_ENTER )
        SprMngr.DrawSprite( TViewBEnterPicDn, TViewBEnter[0] + TViewX, TViewBEnter[1] + TViewY );
    if( IfaceHold == IFACE_TOWN_VIEW_CONTOUR || TViewShowCountours )
        SprMngr.DrawSprite( TViewBContoursPicDn, TViewBContours[0] + TViewX, TViewBContours[1] + TViewY );

    SprMngr.DrawStr( Rect( TViewBBack, TViewX, IfaceHold == IFACE_TOWN_VIEW_BACK ? TViewY - 1 : TViewY ), MsgGame->GetStr( STR_TOWN_VIEW_BACK ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( TViewBEnter, TViewX, IfaceHold == IFACE_TOWN_VIEW_ENTER ? TViewY - 1 : TViewY ), MsgGame->GetStr( STR_TOWN_VIEW_ENTER ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
    SprMngr.DrawStr( Rect( TViewBContours, TViewX, IfaceHold == IFACE_TOWN_VIEW_CONTOUR || TViewShowCountours ? TViewY - 1 : TViewY ), MsgGame->GetStr( STR_TOWN_VIEW_CONTOURS ), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_SAND, FONT_TYPE_FAT );
}

void FOClient::TViewLMouseDown()
{
    IfaceHold = IFACE_NONE;

    if( IsCurInRect( TViewBBack, TViewX, TViewY ) )
        IfaceHold = IFACE_TOWN_VIEW_BACK;
    else if( IsCurInRect( TViewBEnter, TViewX, TViewY ) )
        IfaceHold = IFACE_TOWN_VIEW_ENTER;
    else if( IsCurInRect( TViewBContours, TViewX, TViewY ) )
        IfaceHold = IFACE_TOWN_VIEW_CONTOUR;
    else if( IsCurInRect( TViewWMain, TViewX, TViewY ) )
    {
        TViewVectX = GameOpt.MouseX - TViewX;
        TViewVectY = GameOpt.MouseY - TViewY;
        IfaceHold = IFACE_TOWN_VIEW_MAIN;
    }
}

void FOClient::TViewLMouseUp()
{
    if( IfaceHold == IFACE_TOWN_VIEW_BACK && IsCurInRect( TViewBBack, TViewX, TViewY ) )
    {
        // Back
        Net_SendRefereshMe();
    }
    else if( IfaceHold == IFACE_TOWN_VIEW_ENTER && IsCurInRect( TViewBEnter, TViewX, TViewY ) )
    {
        // Enter to map
        if( TViewType == TOWN_VIEW_FROM_GLOBAL )
            Net_SendRuleGlobal( GM_CMD_TOLOCAL, TViewGmapLocId, TViewGmapLocEntrance );
    }
    else if( IfaceHold == IFACE_TOWN_VIEW_CONTOUR && IsCurInRect( TViewBContours, TViewX, TViewY ) )
    {
        if( !TViewShowCountours )
        {
            // Show contours
            HexMngr.SetCrittersContour( CONTOUR_CUSTOM );
        }
        else
        {
            // Hide contours
            HexMngr.SetCrittersContour( 0 );
        }
        TViewShowCountours = !TViewShowCountours;
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::TViewMouseMove()
{
    if( IfaceHold == IFACE_TOWN_VIEW_MAIN )
    {
        TViewX = GameOpt.MouseX - TViewVectX;
        TViewY = GameOpt.MouseY - TViewVectY;

        if( TViewX < 0 )
            TViewX = 0;
        if( TViewX + TViewWMain[2] > MODE_WIDTH )
            TViewX = MODE_WIDTH - TViewWMain[2];
        if( TViewY < 0 )
            TViewY = 0;
        if( TViewY + TViewWMain[3] > MODE_HEIGHT )
            TViewY = MODE_HEIGHT - TViewWMain[3];
    }
}
