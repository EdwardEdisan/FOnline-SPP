#include "Core.h"

#include "CritterManager.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "ItemManager.h"
#include "Mapper.h"
#include "MapperScriptError.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "Text.h"

using namespace std;

MapObject* FOMapper::SScriptFunc::MapperMap_AddObject( ProtoMap& pmap, uint16 hx, uint16 hy, int mobj_type, uint16 pid )
{
    if( mobj_type == MAP_OBJECT_CRITTER )
    {
        for( auto it = pmap.MObjects.begin(); it != pmap.MObjects.end(); ++it )
        {
            MapObject* mobj = *it;
            if( mobj->MapObjType == MAP_OBJECT_CRITTER && mobj->MCritter.Cond != CRITTER_CONDITION_DEAD &&
                mobj->MapX == hx && mobj->MapY == hy )
                SCRIPT_ERROR_R0( "Critter already present on this hex." );
        }

        CritData* pnpc = CrMngr.GetProto( pid );
        if( !pnpc )
            SCRIPT_ERROR_R0( "Unknown critter prototype." );
    }
    else if( mobj_type == MAP_OBJECT_ITEM || mobj_type == MAP_OBJECT_SCENERY )
    {
        ProtoItem* proto = ItemMngr.GetProtoItem( pid );
        if( !proto )
            SCRIPT_ERROR_R0( "Invalid item/scenery prototype." );
    }
    else
    {
        SCRIPT_ERROR_R0( "Invalid map object type." );
    }

    MapObject* mobj = new MapObject();
    if( !mobj )
        return NULL;
    mobj->RunTime.FromMap = &pmap;
    mobj->MapObjType = static_cast<uint8>( mobj_type );
    mobj->ProtoId = pid;
    mobj->MapX = hx;
    mobj->MapY = hy;
    if( mobj_type == MAP_OBJECT_CRITTER )
        mobj->MCritter.Cond = CRITTER_CONDITION_LIFE;

    if( Self->CurProtoMap == &pmap )
    {
        MapObject* mobj_ = Self->ParseMapObj( mobj );
        SAFEREL( mobj );
        mobj = mobj_;
    }
    else
    {
        pmap.MObjects.push_back( mobj );
    }
    return mobj;
}

MapObject* FOMapper::SScriptFunc::MapperMap_GetObject( ProtoMap& pmap, uint16 hx, uint16 hy, int mobj_type, uint16 pid, uint skip )
{
    return Self->FindMapObject( pmap, hx, hy, mobj_type, pid, skip );
}

uint FOMapper::SScriptFunc::MapperMap_GetObjects( ProtoMap& pmap, uint16 hx, uint16 hy, uint radius, int mobj_type, uint16 pid, ScriptArray* objects )
{
    MapObjectPtrVec objects_;
    Self->FindMapObjects( pmap, hx, hy, radius, mobj_type, pid, objects_ );
    if( objects )
        Script::AppendVectorToArrayRef( objects_, objects );
    return (uint)objects_.size();
}

void FOMapper::SScriptFunc::MapperMap_UpdateObjects( ProtoMap& pmap )
{
    if( Self->CurProtoMap == &pmap )
    {
        for( auto it = pmap.MObjects.begin(), end = pmap.MObjects.end(); it != end; ++it )
            Self->UpdateMapObject( *it );
    }
}

void FOMapper::SScriptFunc::MapperMap_Resize( ProtoMap& pmap, uint16 width, uint16 height )
{
    if( Self->CurProtoMap == &pmap )
        Self->HexMngr.UnloadMap();

    int maxhx = CLAMP( width, MAXHEX_MIN, MAXHEX_MAX );
    int maxhy = CLAMP( height, MAXHEX_MIN, MAXHEX_MAX );
    ;
    int old_maxhx = pmap.Header.MaxHexX;
    int old_maxhy = pmap.Header.MaxHexY;
    maxhx = CLAMP( maxhx, MAXHEX_MIN, MAXHEX_MAX );
    maxhy = CLAMP( maxhy, MAXHEX_MIN, MAXHEX_MAX );
    if( pmap.Header.WorkHexX >= maxhx )
        pmap.Header.WorkHexX = maxhx - 1;
    if( pmap.Header.WorkHexY >= maxhy )
        pmap.Header.WorkHexY = maxhy - 1;
    pmap.Header.MaxHexX = static_cast<uint16>( maxhx );
    pmap.Header.MaxHexY = static_cast<uint16>( maxhy );

    if( maxhx < old_maxhx || maxhy < old_maxhy )
    {
        // Delete truncated map objects
        if( maxhx < old_maxhx || maxhy < old_maxhy )
        {
            for( auto it = pmap.MObjects.begin(); it != pmap.MObjects.end();)
            {
                MapObject* mobj = *it;
                if( mobj->MapX >= maxhx || mobj->MapY >= maxhy )
                {
                    SAFEREL( mobj );
                    it = pmap.MObjects.erase( it );
                }
                else
                    ++it;
            }
        }

        // Resize tiles
        ProtoMap::TileVecVec tiles_field = pmap.TilesField;
        ProtoMap::TileVecVec roofs_field = pmap.RoofsField;
        pmap.TilesField.clear();
        pmap.TilesField.resize( maxhx * maxhy );
        pmap.RoofsField.clear();
        pmap.RoofsField.resize( maxhx * maxhy );
        for( int hy = 0; hy < min( maxhy, old_maxhy ); hy++ )
        {
            for( int hx = 0; hx < min( maxhx, old_maxhx ); hx++ )
            {
                for( int r = 0; r <= 1; r++ )
                {
                    ProtoMap::TileVecVec& field_from = (!r ? tiles_field : roofs_field);
                    ProtoMap::TileVecVec& field_to = (!r ? pmap.TilesField : pmap.RoofsField);
                    ProtoMap::TileVec&    tiles_from = field_from[hy * old_maxhx + hx];
                    ProtoMap::TileVec&    tiles_to = field_to[hy * maxhx + hx];
                    tiles_to = tiles_from;
                }
            }
        }
    }

    // Update visibility
    if( Self->CurProtoMap == &pmap )
    {
        Self->HexMngr.SetProtoMap( pmap );
        Self->HexMngr.FindSetCenter( pmap.Header.WorkHexX, pmap.Header.WorkHexY );
    }
}

uint FOMapper::SScriptFunc::MapperMap_GetTilesCount( ProtoMap& pmap, uint16 hx, uint16 hy, bool roof )
{
    if( hx >= pmap.Header.MaxHexX )
        SCRIPT_ERROR_R0( "Invalid hex x arg." );
    if( hy >= pmap.Header.MaxHexY )
        SCRIPT_ERROR_R0( "Invalid hex y arg." );

    ProtoMap::TileVec& tiles = pmap.GetTiles( hx, hy, roof );
    return (uint)tiles.size();
}

void FOMapper::SScriptFunc::MapperMap_DeleteTile( ProtoMap& pmap, uint16 hx, uint16 hy, bool roof, uint index )
{
    if( hx >= pmap.Header.MaxHexX )
        SCRIPT_ERROR_R( "Invalid hex x arg." );
    if( hy >= pmap.Header.MaxHexY )
        SCRIPT_ERROR_R( "Invalid hex y arg." );

    ProtoMap::TileVec& tiles = pmap.GetTiles( hx, hy, roof );
    Field&             f = Self->HexMngr.GetField( hx, hy );
    Field::TileVec&    ftiles = (roof ? f.Roofs : f.Tiles);
    if( index == uint( -1 ) )
    {
        ftiles.clear();
        tiles.clear();
    }
    else if( index < tiles.size() )
    {
        ftiles.erase( ftiles.begin() + index );
        tiles.erase( tiles.begin() + index );
    }

    if( Self->CurProtoMap == &pmap )
    {
        if( roof )
            Self->HexMngr.RebuildRoof();
        else
            Self->HexMngr.RebuildTiles();
    }
}

uint FOMapper::SScriptFunc::MapperMap_GetTileHash( ProtoMap& pmap, uint16 hx, uint16 hy, bool roof, uint index )
{
    if( hx >= pmap.Header.MaxHexX )
        SCRIPT_ERROR_R0( "Invalid hex x arg." );
    if( hy >= pmap.Header.MaxHexY )
        SCRIPT_ERROR_R0( "Invalid hex y arg." );

    ProtoMap::TileVec& tiles = pmap.GetTiles( hx, hy, roof );
    return index < tiles.size() ? tiles[index].NameHash : 0;
}

void FOMapper::SScriptFunc::MapperMap_AddTileHash( ProtoMap& pmap, uint16 hx, uint16 hy, int ox, int oy, int layer, bool roof, uint pic_hash )
{
    if( hx >= pmap.Header.MaxHexX )
        SCRIPT_ERROR_R( "Invalid hex x arg." );
    if( hy >= pmap.Header.MaxHexY )
        SCRIPT_ERROR_R( "Invalid hex y arg." );
    if( !pic_hash )
        return;
    const auto x = static_cast<char>( CLAMP( ox, -MAX_MOVE_OX, MAX_MOVE_OX ) );
    const auto y = static_cast<char>( CLAMP( oy, -MAX_MOVE_OY, MAX_MOVE_OY ) );
    const auto tile_layer = static_cast<uint8>( CLAMP( layer, DRAW_ORDER_TILE, DRAW_ORDER_TILE_END ) );

    if( Self->CurProtoMap == &pmap )
        Self->HexMngr.SetTile( pic_hash, hx, hy, x, y, tile_layer, roof, false );
    else
    {
        ProtoMap::TileVec& tiles = pmap.GetTiles( hx, hy, roof );
        tiles.push_back( ProtoMap::Tile( pic_hash, hx, hy, x, y, tile_layer, roof ) );
        tiles.back().IsSelected = false;
    }
}

ScriptString* FOMapper::SScriptFunc::MapperMap_GetTileName( ProtoMap& pmap, uint16 hx, uint16 hy, bool roof, uint index )
{
    if( hx >= pmap.Header.MaxHexX )
        SCRIPT_ERROR_RX( "Invalid hex x arg.", new ScriptString( "" ) );
    if( hy >= pmap.Header.MaxHexY )
        SCRIPT_ERROR_RX( "Invalid hex y arg.", new ScriptString( "" ) );

    ProtoMap::TileVec& tiles = pmap.GetTiles( hx, hy, roof );
    if( index >= tiles.size() )
        return new ScriptString( "" );
    const char* name = Str::GetName( tiles[index].NameHash );
    return new ScriptString( name ? name : "" );
}

void FOMapper::SScriptFunc::MapperMap_AddTileName( ProtoMap& pmap, uint16 hx, uint16 hy, int ox, int oy, int layer, bool roof, ScriptString* pic_name )
{
    if( hx >= pmap.Header.MaxHexX )
        SCRIPT_ERROR_R( "Invalid hex x arg." );
    if( hy >= pmap.Header.MaxHexY )
        SCRIPT_ERROR_R( "Invalid hex y arg." );
    if( !pic_name || !pic_name->length() )
        return;
    MapperMap_AddTileHash( pmap, hx, hy, ox, oy, layer, roof, Str::GetHash( pic_name->c_str() ) );
}

uint FOMapper::SScriptFunc::MapperMap_GetDayTime( ProtoMap& pmap, uint day_part )
{
    if( day_part >= 4 )
        SCRIPT_ERROR_R0( "Invalid day part arg." );
    return pmap.Header.DayTime[day_part];
}

void FOMapper::SScriptFunc::MapperMap_SetDayTime( ProtoMap& pmap, uint day_part, uint time )
{
    if( day_part >= 4 )
        SCRIPT_ERROR_R( "Invalid day part arg." );
    if( time >= 1440 )
        SCRIPT_ERROR_R( "Invalid time arg." );

    pmap.Header.DayTime[day_part] = time;
    if( pmap.Header.DayTime[1] < pmap.Header.DayTime[0] )
        pmap.Header.DayTime[1] = pmap.Header.DayTime[0];
    if( pmap.Header.DayTime[2] < pmap.Header.DayTime[1] )
        pmap.Header.DayTime[2] = pmap.Header.DayTime[1];
    if( pmap.Header.DayTime[3] < pmap.Header.DayTime[2] )
        pmap.Header.DayTime[3] = pmap.Header.DayTime[2];

    // Update visibility
    if( Self->CurProtoMap == &pmap )
    {
        int* dt = Self->HexMngr.GetMapDayTime();
        for( int i = 0; i < 4; i++ )
            dt[i] = pmap.Header.DayTime[i];
        Self->HexMngr.RefreshMap();
    }
}

void FOMapper::SScriptFunc::MapperMap_GetDayColor( ProtoMap& pmap, uint day_part, uint8& r, uint8& g, uint8& b )
{
    if( day_part >= 4 )
        SCRIPT_ERROR_R( "Invalid day part arg." );
    r = pmap.Header.DayColor[0 + day_part];
    g = pmap.Header.DayColor[4 + day_part];
    b = pmap.Header.DayColor[8 + day_part];
}

void FOMapper::SScriptFunc::MapperMap_SetDayColor( ProtoMap& pmap, uint day_part, uint8 r, uint8 g, uint8 b )
{
    if( day_part >= 4 )
        SCRIPT_ERROR_R( "Invalid day part arg." );

    pmap.Header.DayColor[0 + day_part] = r;
    pmap.Header.DayColor[4 + day_part] = g;
    pmap.Header.DayColor[8 + day_part] = b;

    // Update visibility
    if( Self->CurProtoMap == &pmap )
    {
        uint8* dc = Self->HexMngr.GetMapDayColor();
        for( int i = 0; i < 12; i++ )
            dc[i] = pmap.Header.DayColor[i];
        Self->HexMngr.RefreshMap();
    }
}

ScriptString* FOMapper::SScriptFunc::MapperMap_get_ScriptModule( ProtoMap& pmap )
{
    return new ScriptString( pmap.Header.ScriptModule );
}

void FOMapper::SScriptFunc::MapperMap_set_ScriptModule( ProtoMap& pmap, ScriptString* str )
{
    Str::Copy( pmap.Header.ScriptModule, str ? str->c_str() : "" );
}

ScriptString* FOMapper::SScriptFunc::MapperMap_get_ScriptFunc( ProtoMap& pmap )
{
    return new ScriptString( pmap.Header.ScriptFunc );
}

void FOMapper::SScriptFunc::MapperMap_set_ScriptFunc( ProtoMap& pmap, ScriptString* str )
{
    Str::Copy( pmap.Header.ScriptFunc, str ? str->c_str() : "" );
}

ProtoMap* FOMapper::SScriptFunc::Global_LoadMap( ScriptString& file_name, int path_type )
{
    ProtoMap* pmap = new ProtoMap();
    FileManager::SetDataPath( GameOpt.ServerPath.c_str() );
    if( !pmap->Init( 0xFFFF, file_name.c_str(), path_type ) )
    {
        FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );
        return NULL;
    }
    FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );
    Self->LoadedProtoMaps.push_back( pmap );
    return pmap;
}

void FOMapper::SScriptFunc::Global_UnloadMap( ProtoMap* pmap )
{
    if( !pmap )
        SCRIPT_ERROR_R( "Proto map arg nullptr." );
    auto it = std::find( Self->LoadedProtoMaps.begin(), Self->LoadedProtoMaps.end(), pmap );
    if( it != Self->LoadedProtoMaps.end() )
        Self->LoadedProtoMaps.erase( it );
    if( pmap == Self->CurProtoMap )
    {
        Self->HexMngr.UnloadMap();
        Self->SelectedObj.clear();
        SAFEREL( Self->CurProtoMap );
    }
    pmap->Clear();
    pmap->Release();
}

bool FOMapper::SScriptFunc::Global_SaveMap( ProtoMap* pmap, ScriptString& file_name, int path_type )
{
    if( !pmap )
        SCRIPT_ERROR_R0( "Proto map arg nullptr." );
    FileManager::SetDataPath( GameOpt.ServerPath.c_str() );
    bool result = pmap->Save( file_name.c_str(), path_type );
    FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );
    return result;
}

bool FOMapper::SScriptFunc::Global_ShowMap( ProtoMap* pmap )
{
    if( !pmap )
        SCRIPT_ERROR_R0( "Proto map arg nullptr." );
    if( Self->CurProtoMap == pmap )
        return true;                             // Already

    Self->SelectClear();
    if( !Self->HexMngr.SetProtoMap( *pmap ) )
        return false;
    Self->HexMngr.FindSetCenter( pmap->Header.WorkHexX, pmap->Header.WorkHexY );
    Self->CurProtoMap = pmap;
    return true;
}

int FOMapper::SScriptFunc::Global_GetLoadedMaps( ScriptArray* maps )
{
    int index = -1;
    for( int i = 0, j = (int)Self->LoadedProtoMaps.size(); i < j; i++ )
    {
        ProtoMap* pmap = Self->LoadedProtoMaps[i];
        if( pmap == Self->CurProtoMap )
            index = i;
    }
    if( maps )
        Script::AppendVectorToArrayRef( Self->LoadedProtoMaps, maps );
    return index;
}

uint FOMapper::SScriptFunc::Global_GetMapFileNames( ScriptString* dir, ScriptArray* names )
{
    FileManager::SetDataPath( GameOpt.ServerPath.c_str() );
    string dir_ = FileManager::GetFullPath( NULL, PATH_SERVER_MAPS );
    uint   n = 0;
    if( dir )
        dir_ = dir->c_std_str();

    FIND_DATA fd;
    void*     h = FileFindFirst( dir_.c_str(), NULL, fd );
    if( !h )
    {
        FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );
        return 0;
    }

    while( true )
    {
        if( ProtoMap::IsMapFile( Str::FormatBuf( "%s%s", dir_.c_str(), fd.FileName ) ) )
        {
            if( names )
            {
                char  fname[MAX_FOPATH];
                Str::Copy( fname, fd.FileName );
                char* ext = (char*)FileManager::GetExtension( fname );
                if( ext )
                    *(ext - 1) = 0;

                int            len = names->GetSize();
                names->Resize( names->GetSize() + 1 );
                ScriptString** ptr = (ScriptString**)names->At( len );
                *ptr = new ScriptString( fname );
            }
            n++;
        }

        if( !FileFindNext( h, fd ) )
            break;
    }
    FileFindClose( h );

    FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );
    return n;
}
