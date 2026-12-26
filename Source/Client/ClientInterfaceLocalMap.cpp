#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void FOClient::LmapPrepareMap()
{
    if( !Chosen )
        return;

    LmapPrepPix.clear();

    int maxpixx = (LmapWMap[2] - LmapWMap[0]) / 2 / LmapZoom;
    int maxpixy = (LmapWMap[3] - LmapWMap[1]) / 2 / LmapZoom;
    int bx = Chosen->GetHexX() - maxpixx;
    int by = Chosen->GetHexY() - maxpixy;
    int ex = Chosen->GetHexX() + maxpixx;
    int ey = Chosen->GetHexY() + maxpixy;

    uint vis = Chosen->GetLook();
    uint cur_color = 0;
    int pix_x = LmapWMap[2] - LmapWMap[0], pix_y = 0;

    for( int i1 = bx; i1 < ex; i1++ )
    {
        for( int i2 = by; i2 < ey; i2++ )
        {
            pix_y += LmapZoom;
            if( i1 < 0 || i2 < 0 || i1 >= HexMngr.GetMaxHexX() || i2 >= HexMngr.GetMaxHexY() )
                continue;

            bool is_far = false;
            uint dist = DistGame( Chosen->GetHexX(), Chosen->GetHexY(), i1, i2 );
            if( dist > vis )
                is_far = true;

            Field& f = HexMngr.GetField( i1, i2 );
            if( f.Crit )
            {
                cur_color = (f.Crit == Chosen ? 0xFF0000FF : (f.Crit->Params[ST_FOLLOW_CRIT] == (int)Chosen->GetId() ? 0xFFFF00FF : 0xFFFF0000) );
                LmapPrepPix.push_back( PrepPoint( LmapWMap[0] + pix_x + (LmapZoom - 1), LmapWMap[1] + pix_y, cur_color, &LmapX, &LmapY ) );
                LmapPrepPix.push_back( PrepPoint( LmapWMap[0] + pix_x, LmapWMap[1] + pix_y + ( (LmapZoom - 1) / 2 ), cur_color, &LmapX, &LmapY ) );
            }
            else if( f.IsExitGrid )
            {
                cur_color = 0x3FFF7F00;
            }
            else if( f.IsWall || f.IsScen )
            {
                if( f.IsWallSAI || f.ScrollBlock )
                    continue;
                if( LmapSwitchHi == false && !f.IsWall )
                    continue;
                cur_color = (f.IsWall ? 0xFF00FF00 : 0x7F00FF00);
            }
            else
            {
                continue;
            }

            if( is_far )
                cur_color = COLOR_CHANGE_ALPHA( cur_color, 0x22 );
            LmapPrepPix.push_back( PrepPoint( LmapWMap[0] + pix_x, LmapWMap[1] + pix_y, cur_color, &LmapX, &LmapY ) );
            LmapPrepPix.push_back( PrepPoint( LmapWMap[0] + pix_x + (LmapZoom - 1), LmapWMap[1] + pix_y + ( (LmapZoom - 1) / 2 ), cur_color, &LmapX, &LmapY ) );
        }
        pix_x -= LmapZoom;
        pix_y = 0;
    }

    LmapPrepareNextTick = Timer::FastTick() + MINIMAP_PREPARE_TICK;
}

void FOClient::LmapDraw()
{
    if( Timer::FastTick() >= LmapPrepareNextTick )
        LmapPrepareMap();

    SprMngr.DrawSprite( LmapPMain, LmapMain[0] + LmapX, LmapMain[1] + LmapY );
    SprMngr.DrawPoints( LmapPrepPix, DRAW_PRIMITIVE_LINELIST );
    SprMngr.DrawStr( Rect( LmapWMap[0] + LmapX, LmapWMap[1] + LmapY, LmapWMap[0] + LmapX + 100, LmapWMap[1] + LmapY + 15 ), Str::FormatBuf( "Zoom: %d", LmapZoom - 1 ), 0 );
    if( IfaceHold == IFACE_LMAP_OK )
        SprMngr.DrawSprite( LmapPBOkDw, LmapBOk[0] + LmapX, LmapBOk[1] + LmapY );
    if( IfaceHold == IFACE_LMAP_SCAN )
        SprMngr.DrawSprite( LmapPBScanDw, LmapBScan[0] + LmapX, LmapBScan[1] + LmapY );
    if( LmapSwitchHi )
        SprMngr.DrawSprite( LmapPBLoHiDw, LmapBLoHi[0] + LmapX, LmapBLoHi[1] + LmapY );
}

void FOClient::LmapLMouseDown()
{
    IfaceHold = IFACE_NONE;
    if( IsCurInRect( LmapBOk, LmapX, LmapY ) )
        IfaceHold = IFACE_LMAP_OK;
    else if( IsCurInRect( LmapBScan, LmapX, LmapY ) )
        IfaceHold = IFACE_LMAP_SCAN;
    else if( IsCurInRect( LmapBLoHi, LmapX, LmapY ) )
        IfaceHold = IFACE_LMAP_LOHI;
    else if( IsCurInRect( LmapMain, LmapX, LmapY ) )
    {
        LmapVectX = GameOpt.MouseX - LmapX;
        LmapVectY = GameOpt.MouseY - LmapY;
        IfaceHold = IFACE_LMAP_MAIN;
    }
}

void FOClient::LmapMouseMove()
{
    if( IfaceHold == IFACE_LMAP_MAIN )
    {
        LmapX = PrepPoint::Pixel( GameOpt.MouseX - LmapVectX );
        LmapY = PrepPoint::Pixel( GameOpt.MouseY - LmapVectY );
        if( LmapX < 0 )
            LmapX = 0;
        if( LmapX + LmapMain[2] > MODE_WIDTH )
            LmapX = PrepPoint::Pixel( MODE_WIDTH - LmapMain[2] );
        if( LmapY < 0 )
            LmapY = 0;
        if( LmapY + LmapMain[3] > MODE_HEIGHT )
            LmapY = PrepPoint::Pixel( MODE_HEIGHT - LmapMain[3] );
    }
}

void FOClient::LmapLMouseUp()
{
    if( IsCurInRect( LmapBOk, LmapX, LmapY ) && IfaceHold == IFACE_LMAP_OK )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
    }
    if( IsCurInRect( LmapBScan, LmapX, LmapY ) && IfaceHold == IFACE_LMAP_SCAN )
    {
        LmapZoom = LmapZoom * 3 / 2;
        if( LmapZoom > 13 )
            LmapZoom = 2;
        LmapPrepareMap();
    }
    if( IsCurInRect( LmapBLoHi, LmapX, LmapY ) && IfaceHold == IFACE_LMAP_LOHI )
    {
        LmapSwitchHi = !LmapSwitchHi;
        LmapPrepareMap();
    }

    IfaceHold = IFACE_NONE;
}
