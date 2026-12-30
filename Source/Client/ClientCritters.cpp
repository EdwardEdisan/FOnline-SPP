#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void FOClient::ClearCritters()
{
    HexMngr.ClearCritters();
//	CritsNames.clear();
    Chosen = NULL;
    ChosenAction.clear();
    InvContInit.clear();
    BarterCont1oInit = BarterCont2Init = BarterCont2oInit = PupCont2Init = InvContInit;
    PupCont2.clear();
    InvCont = BarterCont1 = PupCont1 = UseCont = BarterCont1o = BarterCont2 = BarterCont2o = PupCont2;
}

void FOClient::AddCritter( CritterCl* cr )
{
    uint       fading = 0;
    CritterCl* cr_ = GetCritter( cr->GetId() );
    if( cr_ )
        fading = cr_->FadingTick;
    EraseCritter( cr->GetId() );
    if( HexMngr.IsMapLoaded() )
    {
        Field& f = HexMngr.GetField( cr->GetHexX(), cr->GetHexY() );
        if( f.Crit && f.Crit->IsFinishing() )
            EraseCritter( f.Crit->GetId() );
    }
    if( cr->IsChosen() )
        Chosen = cr;
    HexMngr.AddCrit( cr );
    cr->FadingTick = Timer::GameTick() + FADING_PERIOD - (fading > Timer::GameTick() ? fading - Timer::GameTick() : 0);
}

void FOClient::EraseCritter( uint remid )
{
    if( Chosen && Chosen->GetId() == remid )
        Chosen = NULL;
    HexMngr.EraseCrit( remid );
}

bool FOClient::IsTurnBasedMyTurn()
{
    return IsTurnBased && turnClock.Remaining( Timer::GameTick() ) && Chosen && Chosen->GetId() == TurnBasedCurCritterId && Chosen->GetAllAp() > 0;
}

void FOClient::LookBordersPrepare()
{
    if( !DrawLookBorders && !DrawShootBorders )
        return;

    LookBorders.clear();
    ShootBorders.clear();
    if( HexMngr.IsMapLoaded() && Chosen )
    {
        uint   dist = Chosen->GetLook();
        uint16 base_hx = Chosen->GetHexX();
        uint16 base_hy = Chosen->GetHexY();
        int    hx = base_hx;
        int    hy = base_hy;
        int    chosen_dir = Chosen->GetDir();
        uint   dist_shoot = Chosen->GetAttackDist();
        uint16 maxhx = HexMngr.GetMaxHexX();
        uint16 maxhy = HexMngr.GetMaxHexY();
        bool   seek_start = true;
        for( int i = 0; i < (GameOpt.MapHexagonal ? 6 : 4); i++ )
        {
            int dir = (GameOpt.MapHexagonal ? (i + 2) % 6 : ( (i + 1) * 2 ) % 8);

            for( uint j = 0, jj = (GameOpt.MapHexagonal ? dist : dist * 2); j < jj; j++ )
            {
                if( seek_start )
                {
                    // Move to start position
                    for( uint l = 0; l < dist; l++ )
                        MoveHexByDirUnsafe( hx, hy, GameOpt.MapHexagonal ? 0 : 7 );
                    seek_start = false;
                    j = UINT_MAX;
                }
                else
                {
                    // Move to next hex
                    MoveHexByDirUnsafe( hx, hy, static_cast<uint8>( dir ) );
                }

                uint16 hx_ = static_cast<uint16>( CLAMP( hx, 0, maxhx - 1 ) );
                uint16 hy_ = static_cast<uint16>( CLAMP( hy, 0, maxhy - 1 ) );
                if( FLAG( GameOpt.LookChecks, LOOK_CHECK_DIR ) )
                {
                    int dir_ = GetFarDir( base_hx, base_hy, hx_, hy_ );
                    int ii = (chosen_dir > dir_ ? chosen_dir - dir_ : dir_ - chosen_dir);
                    if( ii > DIRS_COUNT / 2 )
                        ii = DIRS_COUNT - ii;
                    uint       dist_ = dist - dist * GameOpt.LookDir[ii] / 100;
                    UInt16Pair block;
                    HexMngr.TraceBullet( base_hx, base_hy, hx_, hy_, dist_, 0.0f, NULL, false, NULL, 0, NULL, &block, NULL, false );
                    hx_ = block.first;
                    hy_ = block.second;
                }

                if( FLAG( GameOpt.LookChecks, LOOK_CHECK_TRACE ) )
                {
                    UInt16Pair block;
                    HexMngr.TraceBullet( base_hx, base_hy, hx_, hy_, 0, 0.0f, NULL, false, NULL, 0, NULL, &block, NULL, true );
                    hx_ = block.first;
                    hy_ = block.second;
                }

                uint16     hx__ = hx_;
                uint16     hy__ = hy_;
                uint       dist_look = DistGame( base_hx, base_hy, hx_, hy_ );
                UInt16Pair block;
                HexMngr.TraceBullet( base_hx, base_hy, hx_, hy_, min( dist_look, dist_shoot ), 0.0f, NULL, false, NULL, 0, NULL, &block, NULL, true );
                hx__ = block.first;
                hy__ = block.second;

                int x, y, x_, y_;
                HexMngr.GetHexCurrentPosition( hx_, hy_, x, y );
                HexMngr.GetHexCurrentPosition( hx__, hy__, x_, y_ );
                LookBorders.push_back( PrepPoint( PrepPoint::Pixel( x + HEX_OX ), PrepPoint::Pixel( y + HEX_OY ), COLOR_ARGB( 80, 0, 255, 0 ), (short*)&GameOpt.ScrOx, (short*)&GameOpt.ScrOy ) );
                ShootBorders.push_back( PrepPoint( PrepPoint::Pixel( x_ + HEX_OX ), PrepPoint::Pixel( y_ + HEX_OY ), COLOR_ARGB( 80, 255, 0, 0 ), (short*)&GameOpt.ScrOx, (short*)&GameOpt.ScrOy ) );
            }
        }

        if( LookBorders.size() < 2 )
            LookBorders.clear();
        else
            LookBorders.push_back( *LookBorders.begin() );
        if( ShootBorders.size() < 2 )
            ShootBorders.clear();
        else
            ShootBorders.push_back( *ShootBorders.begin() );
    }
}

void FOClient::LookBordersDraw()
{
    if( RebuildLookBorders )
    {
        LookBordersPrepare();
        RebuildLookBorders = false;
    }
    if( DrawLookBorders )
        SprMngr.DrawPoints( LookBorders, DRAW_PRIMITIVE_LINESTRIP, &GameOpt.SpritesZoom );
    if( DrawShootBorders )
        SprMngr.DrawPoints( ShootBorders, DRAW_PRIMITIVE_LINESTRIP, &GameOpt.SpritesZoom );
}

void FOClient::TryPickItemOnGround()
{
    if( !Chosen )
        return;
    ItemHexVec items;
    HexMngr.GetItems( Chosen->GetHexX(), Chosen->GetHexY(), items );
    for( auto it = items.begin(); it != items.end();)
    {
        ItemHex* item = *it;
        if( item->IsFinishing() || item->Proto->IsDoor() || !item->IsUsable() )
            it = items.erase( it );
        else
            ++it;
    }
    if( items.empty() )
        return;
    ItemHex* item = items[Random( 0, (int)items.size() - 1 )];
    SetAction( CHOSEN_PICK_ITEM, item->GetProtoId(), item->HexX, item->HexY );
}
