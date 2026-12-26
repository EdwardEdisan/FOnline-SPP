#include "Core.h"

#include "GameOptions.h"
#include "Keyboard.h"
#include "Mapper.h"
#include "Utils.h"

using namespace std;

void FOMapper::SelectClear()
{
    if( !CurProtoMap )
        return;

    // Clear map objects
    for( uint i = 0, j = (uint)SelectedObj.size(); i < j; i++ )
    {
        SelMapObj& sobj = SelectedObj[i];
        if( sobj.IsItem() )
            sobj.MapItem->RestoreAlpha();
        else if( sobj.IsNpc() )
            sobj.MapNpc->Alpha = 0xFF;
    }
    SelectedObj.clear();

    // Clear tiles
    if( SelectedTile.size() )
        HexMngr.ParseSelTiles();
    SelectedTile.clear();
}

void FOMapper::SelectAddItem( ItemHex* item )
{
    if( !item )
        return;
    MapObject* mobj = FindMapObject( item->GetHexX(), item->GetHexY(), MAP_OBJECT_ITEM, item->GetProtoId(), true );
    if( !mobj )
        mobj = FindMapObject( item->GetHexX(), item->GetHexY(), MAP_OBJECT_SCENERY, item->GetProtoId(), true );
    if( !mobj )
        return;
    SelectAdd( mobj );
}

void FOMapper::SelectAddCrit( CritterCl* npc )
{
    if( !npc )
        return;
    MapObject* mobj = FindMapObject( npc->GetHexX(), npc->GetHexY(), MAP_OBJECT_CRITTER, npc->Flags, true );
    if( !mobj )
        return;
    SelectAdd( mobj );
}

void FOMapper::SelectAddTile( uint16 hx, uint16 hy, bool is_roof )
{
    Field& f = HexMngr.GetField( hx, hy );
    if( !is_roof && f.Tiles.empty() )
        return;
    if( is_roof && f.Roofs.empty() )
        return;

    // Helper
    for( uint i = 0, j = (uint)SelectedTile.size(); i < j; i++ )
    {
        SelMapTile& stile = SelectedTile[i];
        if( stile.HexX == hx && stile.HexY == hy && stile.IsRoof == is_roof )
            return;
    }
    SelectedTile.push_back( SelMapTile( hx, hy, is_roof ) );

    // Select
    ProtoMap::TileVec& tiles = CurProtoMap->GetTiles( hx, hy, is_roof );
    for( uint i = 0, j = (uint)tiles.size(); i < j; i++ )
        tiles[i].IsSelected = true;
}

void FOMapper::SelectAdd( MapObject* mobj, bool select_childs /* = true */ )
{
    if( mobj->RunTime.FromMap == CurProtoMap && mobj->RunTime.MapObjId )
    {
        if( mobj->MapObjType == MAP_OBJECT_CRITTER )
        {
            CritterCl* cr = HexMngr.GetCritter( mobj->RunTime.MapObjId );
            if( cr )
            {
                SelectedObj.push_back( SelMapObj( mobj, cr ) );
                cr->Alpha = SELECT_ALPHA;

                // In container
                if( mobj->UID )
                {
                    SelMapObj* sobj = &SelectedObj[SelectedObj.size() - 1];
                    for( uint i = 0, j = (uint)CurProtoMap->MObjects.size(); i < j; i++ )
                    {
                        MapObject* mobj_ = CurProtoMap->MObjects[i];
                        if( mobj_->ContainerUID == mobj->UID && mobj_ != mobj )
                            sobj->Childs.push_back( mobj_ );
                    }
                }
            }
        }
        else if( mobj->MapObjType == MAP_OBJECT_ITEM || mobj->MapObjType == MAP_OBJECT_SCENERY )
        {
            if( mobj->MapObjType == MAP_OBJECT_ITEM && mobj->ContainerUID )
                return;

            ItemHex* item = HexMngr.GetItemById( mobj->RunTime.MapObjId );
            if( item )
            {
                SelectedObj.push_back( SelMapObj( mobj, item ) );
                item->Alpha = SELECT_ALPHA;

                // In container
                if( mobj->UID )
                {
                    SelMapObj* sobj = &SelectedObj[SelectedObj.size() - 1];
                    for( uint i = 0, j = (uint)CurProtoMap->MObjects.size(); i < j; i++ )
                    {
                        MapObject* mobj_ = CurProtoMap->MObjects[i];
                        if( mobj_->ContainerUID == mobj->UID && mobj_ != mobj )
                            sobj->Childs.push_back( mobj_ );
                    }
                }

                // Childs
                if( select_childs && (mobj->UID || mobj->ParentUID) )
                {

                    for( uint i = 0, j = (uint)CurProtoMap->MObjects.size(); i < j; i++ )
                    {
                        MapObject* mobj_ = CurProtoMap->MObjects[i];
                        if( ( (mobj->UID && mobj_->ParentUID == mobj->UID) || (mobj->ParentUID && mobj_->UID == mobj->ParentUID) ) && mobj_ != mobj )
                        {
                            SelectAdd( mobj_, false );
                        }
                    }
                }
            }
        }
    }
}

void FOMapper::SelectErase( MapObject* mobj )
{
    if( mobj->RunTime.FromMap == CurProtoMap )
    {
        if( mobj->MapObjType == MAP_OBJECT_ITEM && mobj->ContainerUID )
            return;

        for( uint i = 0, j = (uint)SelectedObj.size(); i < j; i++ )
        {
            SelMapObj& sobj = SelectedObj[i];
            if( sobj.MapObj == mobj )
            {
                if( mobj->RunTime.MapObjId )
                {
                    if( mobj->MapObjType == MAP_OBJECT_CRITTER )
                    {
                        CritterCl* cr = HexMngr.GetCritter( mobj->RunTime.MapObjId );
                        if( cr )
                            cr->Alpha = 0xFF;
                    }
                    else if( mobj->MapObjType == MAP_OBJECT_ITEM || mobj->MapObjType == MAP_OBJECT_SCENERY )
                    {
                        ItemHex* item = HexMngr.GetItemById( mobj->RunTime.MapObjId );
                        if( item )
                            item->RestoreAlpha();
                    }
                }

                SelectedObj.erase( SelectedObj.begin() + i );
                break;
            }
        }
    }
}

void FOMapper::SelectAll()
{
    SelectClear();

    for( uint16 i = 0; i < HexMngr.GetMaxHexX(); i++ )
    {
        for( uint16 j = 0; j < HexMngr.GetMaxHexY(); j++ )
        {
            if( IsSelectTile && GameOpt.ShowTile )
                SelectAddTile( i, j, false );
            if( IsSelectRoof && GameOpt.ShowRoof )
                SelectAddTile( i, j, true );
        }
    }

    ItemHexVec& items = HexMngr.GetItems();
    for( uint i = 0; i < items.size(); i++ )
    {
        if( HexMngr.IsIgnorePid( items[i]->GetProtoId() ) )
            continue;

        if( items[i]->IsItem() && IsSelectItem && GameOpt.ShowItem )
            SelectAddItem( items[i] );
        else if( items[i]->IsScenOrGrid() && IsSelectScen && GameOpt.ShowScen )
            SelectAddItem( items[i] );
        else if( items[i]->IsWall() && IsSelectWall && GameOpt.ShowWall )
            SelectAddItem( items[i] );
    }

    if( IsSelectCrit && GameOpt.ShowCrit )
    {
        CritMap& crits = HexMngr.GetCritters();
        for( auto it = crits.begin(), end = crits.end(); it != end; ++it )
            SelectAddCrit( (*it).second );
    }

    HexMngr.RefreshMap();
}

struct TileToMove
{
    Field*             field;
    Field::Tile        tile;
    ProtoMap::TileVec* ptiles;
    ProtoMap::Tile     ptile;
    bool               roof;
    TileToMove() {}
    TileToMove( Field* f, Field::Tile& t, ProtoMap::TileVec* pts, ProtoMap::Tile& pt, bool r ) : field( f ), tile( t ), ptiles( pts ), ptile( pt ), roof( r ) {}
};
void FOMapper::SelectMove( int offs_hx, int offs_hy, int offs_x, int offs_y )
{
    if( Keyb::ShiftDwn && (!offs_x && !offs_y) )
        return;
    if( !Keyb::ShiftDwn && (!offs_hx && !offs_hy) )
        return;

    // Change moving speed on zooming
    if( Keyb::ShiftDwn )
    {
        static float small_ox = 0.0f, small_oy = 0.0f;
        float        ox = (float)offs_x * GameOpt.SpritesZoom + small_ox;
        float        oy = (float)offs_y * GameOpt.SpritesZoom + small_oy;
        if( offs_x && fabs( ox ) < 1.0f )
            small_ox = ox;
        else
            small_ox = 0.0f;
        if( offs_y && fabs( oy ) < 1.0f )
            small_oy = oy;
        else
            small_oy = 0.0f;
        offs_x = (int)ox;
        offs_y = (int)oy;
    }
    // Check borders
    else
    {
        // Objects
        int switcher = (SelectedObj.size() ? SelectedObj[0].MapObj->MapX % 2 : 0);
        for( uint i = 0, j = (uint)SelectedObj.size(); i < j; i++ )
        {
            SelMapObj* obj = &SelectedObj[i];
            int        hx = obj->MapObj->MapX;
            int        hy = obj->MapObj->MapY;
            if( GameOpt.MapHexagonal )
            {
                int sw = switcher;
                for( int k = 0, l = abs( offs_hx ); k < l; k++, sw++ )
                    MoveHexByDirUnsafe( hx, hy, offs_hx > 0 ? ( (sw & 1) ? 4 : 3 ) : ( (sw & 1) ? 0 : 1 ) );
                for( int k = 0, l = abs( offs_hy ); k < l; k++ )
                    MoveHexByDirUnsafe( hx, hy, offs_hy > 0 ? 2 : 5 );
            }
            else
            {
                hx += offs_hx;
                hy += offs_hy;
            }
            if( hx < 0 || hy < 0 || hx >= HexMngr.GetMaxHexX() || hy >= HexMngr.GetMaxHexY() )
                return;                                                                                  // Disable moving
        }

        // Tiles
        for( uint i = 0, j = (uint)SelectedTile.size(); i < j; i++ )
        {
            SelMapTile& stile = SelectedTile[i];
            int         hx = stile.HexX;
            int         hy = stile.HexY;
            if( GameOpt.MapHexagonal )
            {
                int sw = switcher;
                for( int k = 0, l = abs( offs_hx ); k < l; k++, sw++ )
                    MoveHexByDirUnsafe( hx, hy, offs_hx > 0 ? ( (sw & 1) ? 4 : 3 ) : ( (sw & 1) ? 0 : 1 ) );
                for( int k = 0, l = abs( offs_hy ); k < l; k++ )
                    MoveHexByDirUnsafe( hx, hy, offs_hy > 0 ? 2 : 5 );
            }
            else
            {
                hx += offs_hx;
                hy += offs_hy;
            }
            if( hx < 0 || hy < 0 || hx >= HexMngr.GetMaxHexX() || hy >= HexMngr.GetMaxHexY() )
                return;                                                                                  // Disable moving
        }
    }

    // Move map objects
    int switcher = (SelectedObj.size() ? SelectedObj[0].MapObj->MapX % 2 : 0);
    for( uint i = 0, j = (uint)SelectedObj.size(); i < j; i++ )
    {
        SelMapObj* obj = &SelectedObj[i];

        if( Keyb::ShiftDwn )
        {
            if( !obj->IsItem() )
                continue;

            int ox = obj->MapObj->MItem.OffsetX + offs_x;
            int oy = obj->MapObj->MItem.OffsetY + offs_y;
            ox = CLAMP( ox, -MAX_MOVE_OX, MAX_MOVE_OX );
            oy = CLAMP( oy, -MAX_MOVE_OY, MAX_MOVE_OY );
            if( Keyb::AltDwn )
                ox = oy = 0;

            obj->MapObj->MItem.OffsetX = static_cast<short>( ox );
            obj->MapObj->MItem.OffsetY = static_cast<short>( oy );
            obj->MapItem->Data.OffsetX = static_cast<short>( ox );
            obj->MapItem->Data.OffsetY = static_cast<short>( oy );
            obj->MapItem->RefreshAnim();
        }
        else
        {
            int hx = obj->MapObj->MapX;
            int hy = obj->MapObj->MapY;
            if( GameOpt.MapHexagonal )
            {
                int sw = switcher;
                for( int k = 0, l = abs( offs_hx ); k < l; k++, sw++ )
                    MoveHexByDirUnsafe( hx, hy, offs_hx > 0 ? ( (sw & 1) ? 4 : 3 ) : ( (sw & 1) ? 0 : 1 ) );
                for( int k = 0, l = abs( offs_hy ); k < l; k++ )
                    MoveHexByDirUnsafe( hx, hy, offs_hy > 0 ? 2 : 5 );
            }
            else
            {
                hx += offs_hx;
                hy += offs_hy;
            }
            hx = CLAMP( hx, 0, HexMngr.GetMaxHexX() - 1 );
            hy = CLAMP( hy, 0, HexMngr.GetMaxHexY() - 1 );
            obj->MapObj->MapX = static_cast<uint16>( hx );
            obj->MapObj->MapY = static_cast<uint16>( hy );

            if( obj->IsItem() )
            {
                HexMngr.DeleteItem( obj->MapItem, false );
                obj->MapItem->HexX = static_cast<uint16>( hx );
                obj->MapItem->HexY = static_cast<uint16>( hy );
                HexMngr.PushItem( obj->MapItem );
            }
            else if( obj->IsNpc() )
            {
                HexMngr.RemoveCrit( obj->MapNpc );
                obj->MapNpc->HexX = static_cast<uint16>( hx );
                obj->MapNpc->HexY = static_cast<uint16>( hy );
                HexMngr.SetCrit( obj->MapNpc );
            }
            else
            {
                continue;
            }

            for( uint k = 0, m = (uint)obj->Childs.size(); k < m; k++ )
            {
                MapObject* mobj = obj->Childs[k];
                mobj->MapX = static_cast<uint16>( hx );
                mobj->MapY = static_cast<uint16>( hy );
            }
        }
    }

    // Move tiles
    vector<TileToMove> tiles_to_move;
    tiles_to_move.reserve( 1000 );

    for( uint i = 0, j = (uint)SelectedTile.size(); i < j; i++ )
    {
        SelMapTile& stile = SelectedTile[i];

        if( Keyb::ShiftDwn )
        {
            Field&             f = HexMngr.GetField( stile.HexX, stile.HexY );
            Field::TileVec&    ftiles = (stile.IsRoof ? f.Roofs : f.Tiles);
            ProtoMap::TileVec& tiles = CurProtoMap->GetTiles( stile.HexX, stile.HexY, stile.IsRoof );

            for( uint k = 0, l = (uint)tiles.size(); k < l; k++ )
            {
                if( tiles[k].IsSelected )
                {
                    int ox = tiles[k].OffsX + offs_x;
                    int oy = tiles[k].OffsY + offs_y;
                    ox = CLAMP( ox, -MAX_MOVE_OX, MAX_MOVE_OX );
                    oy = CLAMP( oy, -MAX_MOVE_OY, MAX_MOVE_OY );
                    if( Keyb::AltDwn )
                        ox = oy = 0;

                    tiles[k].OffsX = static_cast<char>( ox );
                    tiles[k].OffsY = static_cast<char>( oy );
                    ftiles[k].OffsX = tiles[k].OffsX;
                    ftiles[k].OffsY = tiles[k].OffsY;
                }
            }
        }
        else
        {
            int hx = stile.HexX;
            int hy = stile.HexY;
            if( GameOpt.MapHexagonal )
            {
                int sw = switcher;
                for( int k = 0, l = abs( offs_hx ); k < l; k++, sw++ )
                    MoveHexByDirUnsafe( hx, hy, offs_hx > 0 ? ( (sw & 1) ? 4 : 3 ) : ( (sw & 1) ? 0 : 1 ) );
                for( int k = 0, l = abs( offs_hy ); k < l; k++ )
                    MoveHexByDirUnsafe( hx, hy, offs_hy > 0 ? 2 : 5 );
            }
            else
            {
                hx += offs_hx;
                hy += offs_hy;
            }
            hx = CLAMP( hx, 0, HexMngr.GetMaxHexX() - 1 );
            hy = CLAMP( hy, 0, HexMngr.GetMaxHexY() - 1 );
            if( stile.HexX == hx && stile.HexY == hy )
                continue;

            Field&             f = HexMngr.GetField( stile.HexX, stile.HexY );
            Field::TileVec&    ftiles = (stile.IsRoof ? f.Roofs : f.Tiles);
            ProtoMap::TileVec& tiles = CurProtoMap->GetTiles( stile.HexX, stile.HexY, stile.IsRoof );

            for( uint k = 0; k < tiles.size();)
            {
                if( tiles[k].IsSelected )
                {
                    tiles[k].HexX = static_cast<uint16>( hx );
                    tiles[k].HexY = static_cast<uint16>( hy );
                    tiles_to_move.push_back( TileToMove( &HexMngr.GetField( hx, hy ), ftiles[k], &CurProtoMap->GetTiles( hx, hy, stile.IsRoof ), tiles[k], stile.IsRoof ) );
                    tiles.erase( tiles.begin() + k );
                    ftiles.erase( ftiles.begin() + k );
                }
                else
                    k++;
            }
            stile.HexX = static_cast<uint16>( hx );
            stile.HexY = static_cast<uint16>( hy );
        }
    }

    for( auto it = tiles_to_move.begin(), end = tiles_to_move.end(); it != end; ++it )
    {
        TileToMove& ttm = *it;
        if( !ttm.roof )
            ttm.field->Tiles.push_back( ttm.tile );
        else
            ttm.field->Roofs.push_back( ttm.tile );
        ttm.ptiles->push_back( ttm.ptile );
    }
}

void FOMapper::SelectDelete()
{
    if( !CurProtoMap )
        return;

    for( uint i = 0, j = (uint)SelectedObj.size(); i < j; i++ )
    {
        SelMapObj* o = &SelectedObj[i];

        auto       it = std::find( CurProtoMap->MObjects.begin(), CurProtoMap->MObjects.end(), o->MapObj );
        if( it != CurProtoMap->MObjects.end() )
        {
            SAFEREL( o->MapObj );
            CurProtoMap->MObjects.erase( it );
        }

        if( o->IsItem() )
            HexMngr.FinishItem( o->MapItem->GetId(), 0 );
        else if( o->IsNpc() )
            HexMngr.EraseCrit( o->MapNpc->GetId() );

        for( uint k = 0, l = (uint)o->Childs.size(); k < l; k++ )
        {
            it = std::find( CurProtoMap->MObjects.begin(), CurProtoMap->MObjects.end(), o->Childs[k] );
            if( it != CurProtoMap->MObjects.end() )
            {
                SAFEREL( o->Childs[k] );
                CurProtoMap->MObjects.erase( it );
            }
        }
    }

    for( uint i = 0, j = (uint)SelectedTile.size(); i < j; i++ )
    {
        SelMapTile&        stile = SelectedTile[i];
        Field&             f = HexMngr.GetField( stile.HexX, stile.HexY );
        Field::TileVec&    ftiles = (stile.IsRoof ? f.Roofs : f.Tiles);
        ProtoMap::TileVec& tiles = CurProtoMap->GetTiles( stile.HexX, stile.HexY, stile.IsRoof );

        for( uint k = 0; k < tiles.size();)
        {
            if( tiles[k].IsSelected )
            {
                tiles.erase( tiles.begin() + k );
                ftiles.erase( ftiles.begin() + k );
            }
            else
                k++;
        }
    }

    SelectedObj.clear();
    SelectedTile.clear();
    HexMngr.ClearSelTiles();
    SelectClear();
    HexMngr.RefreshMap();
    IntHold = INT_NONE;
    CurMode = CUR_MODE_DEFAULT;
}

void FOMapper::BufferCopy()
{
    if( !CurProtoMap )
        return;

    for( uint i = 0, j = (uint)MapObjBuffer.size(); i < j; i++ )
        MapObjBuffer[i]->Release();
    MapObjBuffer.clear();
    TilesBuffer.clear();

    for( uint i = 0, j = (uint)SelectedObj.size(); i < j; i++ )
    {
        MapObjBuffer.push_back( new MapObject( *SelectedObj[i].MapObj ) );
        for( uint k = 0, l = (uint)SelectedObj[i].Childs.size(); k < l; k++ )
            MapObjBuffer.push_back( new MapObject( *SelectedObj[i].Childs[k] ) );
    }

    for( uint i = 0, j = (uint)SelectedTile.size(); i < j; i++ )
    {
        uint16             hx = SelectedTile[i].HexX;
        uint16             hy = SelectedTile[i].HexY;
        ProtoMap::TileVec& tiles = CurProtoMap->GetTiles( hx, hy, SelectedTile[i].IsRoof );

        for( uint k = 0, l = (uint)tiles.size(); k < l; k++ )
        {
            if( tiles[k].IsSelected )
            {
                TileBuf tb;
                tb.NameHash = tiles[k].NameHash;
                tb.HexX = hx;
                tb.HexY = hy;
                tb.OffsX = tiles[k].OffsX;
                tb.OffsY = tiles[k].OffsY;
                tb.Layer = tiles[k].Layer;
                tb.IsRoof = SelectedTile[i].IsRoof;
                TilesBuffer.push_back( tb );
            }
        }
    }
}

void FOMapper::BufferCut()
{
    if( !CurProtoMap )
        return;

    BufferCopy();
    SelectDelete();
}

void FOMapper::BufferPaste( int hx [[maybe_unused]], int hy [[maybe_unused]] )
{
    if( !CurProtoMap )
        return;

    SelectClear();

    // Fix UIDs
    for( uint i = 0, j = (uint)MapObjBuffer.size(); i < j; i++ )
    {
        MapObject* mobj = MapObjBuffer[i];
        if( mobj->UID )
        {
            uint old_uid = mobj->UID;
            mobj->UID = ++CurProtoMap->LastObjectUID;
            for( uint k = 0, l = (uint)MapObjBuffer.size(); k < l; k++ )
            {
                MapObject* mobj_ = MapObjBuffer[k];
                if( mobj_->ContainerUID == old_uid )
                    mobj_->ContainerUID = mobj->UID;
            }
        }
    }

    // Paste map objects
    CurProtoMap->MObjects.reserve( CurProtoMap->MObjects.size() + MapObjBuffer.size() * 2 );
    for( uint i = 0, j = (uint)MapObjBuffer.size(); i < j; i++ )
    {
        ParseMapObj( MapObjBuffer[i] );
    }

    // Paste tiles
    for( uint i = 0, j = (uint)TilesBuffer.size(); i < j; i++ )
    {
        TileBuf& tb = TilesBuffer[i];

        if( tb.HexX < HexMngr.GetMaxHexX() && tb.HexY < HexMngr.GetMaxHexY() )
        {
            // Create
            HexMngr.SetTile( tb.NameHash, tb.HexX, tb.HexY, tb.OffsX, tb.OffsY, tb.Layer, tb.IsRoof, true );

            // Select helper
            bool sel_added = false;
            for( uint tileIndex = 0, tileCount = (uint)SelectedTile.size(); tileIndex < tileCount; tileIndex++ )
            {
                SelMapTile& stile = SelectedTile[tileIndex];
                if( stile.HexX == tb.HexX && stile.HexY == tb.HexY && stile.IsRoof == tb.IsRoof )
                {
                    sel_added = true;
                    break;
                }
            }
            if( !sel_added )
                SelectedTile.push_back( SelMapTile( tb.HexX, tb.HexY, tb.IsRoof ) );
        }
    }
}
