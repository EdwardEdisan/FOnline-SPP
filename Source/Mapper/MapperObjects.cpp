#include "Core.h"

#include "CritterManager.h"
#include "GameOptions.h"
#include "ItemManager.h"
#include "Mapper.h"
#include "ResourceManager.h"
#include "Utils.h"

using namespace std;

MapObject* FOMapper::FindMapObject( ProtoMap& pmap, uint16 hx, uint16 hy, int mobj_type, uint16 pid, uint skip )
{
    for( uint i = 0, j = (uint)pmap.MObjects.size(); i < j; i++ )
    {
        MapObject* mo = pmap.MObjects[i];

        if( mo->MapX == hx && mo->MapY == hy && mo->MapObjType == mobj_type && (!pid || mo->ProtoId == pid) && !mo->ContainerUID )
        {
            if( skip )
                skip--;
            else
                return mo;
        }
    }
    return NULL;
}

void FOMapper::FindMapObjects( ProtoMap& pmap, uint16 hx, uint16 hy, uint radius, int mobj_type, uint16 pid, MapObjectPtrVec& objects )
{
    for( uint i = 0, j = (uint)pmap.MObjects.size(); i < j; i++ )
    {
        MapObject* mo = pmap.MObjects[i];

        if( mo->MapObjType == mobj_type && DistGame( mo->MapX, mo->MapY, hx, hy ) <= radius && (!pid || mo->ProtoId == pid) && !mo->ContainerUID )
        {
            objects.push_back( mo );
        }
    }
}

MapObject* FOMapper::FindMapObject( uint16 hx, uint16 hy, uint8 mobj_type, uint pid, bool skip_selected )
{
    for( uint i = 0, j = (uint)CurProtoMap->MObjects.size(); i < j; i++ )
    {
        MapObject* mo = CurProtoMap->MObjects[i];

        if( mo->MapX == hx && mo->MapY == hy && mo->MapObjType == mobj_type && mo->ProtoId == pid && !mo->ContainerUID &&
            (!skip_selected || std::find( SelectedObj.begin(), SelectedObj.end(), mo ) == SelectedObj.end() ) )
        {
            return mo;
        }
    }
    return NULL;
}

void FOMapper::UpdateMapObject( MapObject* mobj )
{
    if( !mobj->RunTime.MapObjId )
        return;

    if( mobj->MapObjType == MAP_OBJECT_CRITTER )
    {
        CritterCl* cr = HexMngr.GetCritter( mobj->RunTime.MapObjId );
        if( cr )
            HexMngr.AffectCritter( mobj, cr );
    }
    else if( mobj->MapObjType == MAP_OBJECT_ITEM || mobj->MapObjType == MAP_OBJECT_SCENERY )
    {
        ItemHex* item = HexMngr.GetItemById( mobj->RunTime.MapObjId );
        if( item )
            HexMngr.AffectItem( mobj, item );
    }
}

void FOMapper::MoveMapObject( MapObject* mobj, uint16 hx, uint16 hy )
{
    if( hx >= HexMngr.GetMaxHexX() || hy >= HexMngr.GetMaxHexY() )
        return;
    if( !mobj->RunTime.MapObjId )
        return;

    if( Self->CurProtoMap == mobj->RunTime.FromMap )
    {
        if( mobj->MapObjType == MAP_OBJECT_CRITTER )
        {
            CritterCl* cr = HexMngr.GetCritter( mobj->RunTime.MapObjId );
            if( cr && (cr->IsDead() || !HexMngr.GetField( hx, hy ).Crit) )
            {
                HexMngr.RemoveCrit( cr );
                cr->HexX = hx;
                cr->HexY = hy;
                mobj->MapX = hx;
                mobj->MapY = hy;
                HexMngr.SetCrit( cr );
            }
        }
        else if( mobj->MapObjType == MAP_OBJECT_ITEM || mobj->MapObjType == MAP_OBJECT_SCENERY )
        {
            ItemHex* item = HexMngr.GetItemById( mobj->RunTime.MapObjId );
            if( item )
            {
                HexMngr.DeleteItem( item, false );
                item->HexX = hx;
                item->HexY = hy;
                mobj->MapX = hx;
                mobj->MapY = hy;
                HexMngr.PushItem( item );
            }
        }
    }
    else if( hx < mobj->RunTime.FromMap->Header.MaxHexX && hy < mobj->RunTime.FromMap->Header.MaxHexY )
    {
        if( mobj->MapObjType == MAP_OBJECT_CRITTER && mobj->MCritter.Cond != CRITTER_CONDITION_DEAD )
        {
            for( auto it = mobj->RunTime.FromMap->MObjects.begin(); it != mobj->RunTime.FromMap->MObjects.end(); ++it )
            {
                MapObject* mobj_ = *it;
                if( mobj_->MapObjType == MAP_OBJECT_CRITTER && mobj_->MCritter.Cond != CRITTER_CONDITION_DEAD &&
                    mobj_->MapX == hx && mobj_->MapY == hy )
                    return;
            }
        }

        mobj->MapX = hx;
        mobj->MapY = hy;
    }
}

void FOMapper::DeleteMapObject( MapObject* mobj )
{
    ProtoMap* pmap = mobj->RunTime.FromMap;
    if( !pmap )
        return;

    SelectClear();

    // Delete container items
    if( mobj->UID )
    {
        for( auto it = pmap->MObjects.begin(); it != pmap->MObjects.end();)
        {
            MapObject* mobj_ = *it;
            if( mobj_->ContainerUID && mobj_->ContainerUID == mobj->UID )
            {
                mobj_->Release();
                it = pmap->MObjects.erase( it );
            }
            else
                ++it;
        }
    }

    // Delete on active map
    if( pmap == CurProtoMap && mobj->RunTime.MapObjId )
    {
        if( mobj->MapObjType == MAP_OBJECT_CRITTER )
        {
            CritterCl* cr = HexMngr.GetCritter( mobj->RunTime.MapObjId );
            if( cr )
                HexMngr.EraseCrit( cr->GetId() );
        }
        else if( mobj->MapObjType == MAP_OBJECT_ITEM || mobj->MapObjType == MAP_OBJECT_SCENERY )
        {
            ItemHex* item = HexMngr.GetItemById( mobj->RunTime.MapObjId );
            if( item )
                HexMngr.FinishItem( item->GetId(), 0 );
        }
    }

    // Delete
    auto it = std::find( pmap->MObjects.begin(), pmap->MObjects.end(), mobj );
    if( it != pmap->MObjects.end() )
        pmap->MObjects.erase( it );

    // Delete childs
    if( mobj->ParentUID || mobj->UID )
    {
        for( uint i = 0, j = (uint)pmap->MObjects.size(); i < j; i++ )
        {
            MapObject* mobj_ = *it;
            if( (mobj->ParentUID && mobj_->UID == mobj->ParentUID) || (mobj->UID && mobj_->ParentUID == mobj->UID) )
            {
                DeleteMapObject( mobj_ );               // Recursive deleting
                return;
            }
        }
    }

    // Free
    mobj->Release();
}

MapObject* FOMapper::ParseProto( uint16 pid, uint16 hx, uint16 hy, MapObject* owner, bool is_child /* = false */ )
{
    // Checks
    ProtoItem* proto_item = ItemMngr.GetProtoItem( pid );
    if( !proto_item )
        return NULL;
    if( proto_item->Dir < SHRT_MIN || proto_item->Dir > SHRT_MAX )
        return NULL;
    if( owner && !proto_item->IsCanPickUp() )
        return NULL;
    if( hx >= HexMngr.GetMaxHexX() || hy >= HexMngr.GetMaxHexY() )
        return NULL;
    if( (proto_item->IsScen() || proto_item->IsGrid() || proto_item->IsWall() ) && owner )
        return NULL;

    // Clear selection
    SelectClear();

    // Create object
    MapObject* mobj = new MapObject();
    mobj->RunTime.FromMap = CurProtoMap;
    mobj->MapObjType = MAP_OBJECT_ITEM;
    if( proto_item->IsScen() || proto_item->IsGrid() || proto_item->IsWall() )
        mobj->MapObjType = MAP_OBJECT_SCENERY;
    mobj->ProtoId = pid;
    mobj->MapX = hx;
    mobj->MapY = hy;
    mobj->Dir = static_cast<short>( proto_item->Dir );
    mobj->LightDistance = proto_item->LightDistance;
    mobj->LightIntensity = proto_item->LightIntensity;

    // Object in container or inventory
    if( owner )
    {
        if( !owner->UID )
            owner->UID = ++CurProtoMap->LastObjectUID;
        mobj->ContainerUID = owner->UID;
        CurProtoMap->MObjects.push_back( mobj );
        return mobj;
    }

    // Add base object
    mobj->RunTime.MapObjId = ++AnyId;
    if( !HexMngr.AddItem( AnyId, pid, hx, hy, 0, NULL ) )
        return NULL;
    CurProtoMap->MObjects.push_back( mobj );

    // Add childs
    for( int i = 0; i < ITEM_MAX_CHILDS; i++ )
    {
        if( !proto_item->ChildPid[i] )
            continue;

        ProtoItem* child = ItemMngr.GetProtoItem( proto_item->ChildPid[i] );
        if( !child )
            continue;

        uint16 child_hx = hx, child_hy = hy;
        FOREACH_PROTO_ITEM_LINES( proto_item->ChildLines[i], child_hx, child_hy, HexMngr.GetMaxHexX(), HexMngr.GetMaxHexY(),;
                                  );

        MapObject* mobj_child = ParseProto( proto_item->ChildPid[i], child_hx, child_hy, NULL, true );
        if( mobj_child )
        {
            if( !mobj->UID )
                mobj->UID = ++CurProtoMap->LastObjectUID;
            mobj_child->ParentUID = mobj->UID;
            mobj_child->ParentChildIndex = i;
        }
    }

    // Finish
    if( !is_child )
    {
        SelectAdd( mobj );
        HexMngr.RefreshMap();
        CurMode = CUR_MODE_DEFAULT;
    }
    else
    {
        // mobj->Ru
    }

    return mobj;
}

void FOMapper::ParseTile( uint name_hash, uint16 hx, uint16 hy, short ox, short oy, uint8 layer, bool is_roof )
{
    if( hx >= HexMngr.GetMaxHexX() || hy >= HexMngr.GetMaxHexY() )
        return;

    SelectClear();

    HexMngr.SetTile( name_hash, hx, hy, ox, oy, layer, is_roof, false );
    CurMode = CUR_MODE_DEFAULT;
}

void FOMapper::ParseNpc( uint16 pid, uint16 hx, uint16 hy )
{
    CritData* pnpc = CrMngr.GetProto( pid );
    if( !pnpc )
        return;

    if( hx >= HexMngr.GetMaxHexX() || hy >= HexMngr.GetMaxHexY() )
        return;
    if( HexMngr.GetField( hx, hy ).Crit )
        return;

    uint spr_id = ResMngr.GetCritSprId( pnpc->BaseType, 1, 1, NpcDir );
    if( !spr_id )
        return;

    SelectClear();

    MapObject* mobj = new MapObject();
    mobj->RunTime.FromMap = CurProtoMap;
    mobj->RunTime.MapObjId = ++AnyId;
    mobj->MapObjType = MAP_OBJECT_CRITTER;
    mobj->ProtoId = pid;
    mobj->MapX = hx;
    mobj->MapY = hy;
    mobj->Dir = NpcDir;
    mobj->MCritter.Cond = CRITTER_CONDITION_LIFE;
    CurProtoMap->MObjects.push_back( mobj );

    CritterCl* cr = new CritterCl();
    cr->SetBaseType( pnpc->BaseType );
    cr->DefItemSlotHand->Init( ItemMngr.GetProtoItem( ITEM_DEF_SLOT ) );
    cr->DefItemSlotArmor->Init( ItemMngr.GetProtoItem( ITEM_DEF_ARMOR ) );
    cr->HexX = hx;
    cr->HexY = hy;
    cr->SetDir( NpcDir );
    cr->Cond = CRITTER_CONDITION_LIFE;
    cr->Flags = pid;
    memcpy( cr->Params, pnpc->Params, sizeof(pnpc->Params) );
    cr->Id = AnyId;
    cr->Init();

    // Default parameters
    for( int i = 0; i < MAPOBJ_CRITTER_PARAMS; i++ )
    {
        int param = DefaultCritterParam[i];
        mobj->MCritter.ParamIndex[i] = -1;
        if( param >= 0 && param < MAX_PARAMS )
        {
            static_assert( MAX_PARAMS - 1 <= SHRT_MAX );
            mobj->MCritter.ParamIndex[i] = static_cast<short>( param );
            mobj->MCritter.ParamValue[i] = cr->Params[param];
        }
    }

    HexMngr.AddCrit( cr );
    SelectAdd( mobj );

    HexMngr.RefreshMap();
    CurMode = CUR_MODE_DEFAULT;
}

MapObject* FOMapper::ParseMapObj( MapObject* mobj )
{
    if( mobj->MapX >= HexMngr.GetMaxHexX() || mobj->MapY >= HexMngr.GetMaxHexY() )
        return NULL;

    if( mobj->MapObjType == MAP_OBJECT_CRITTER )
    {
        if( HexMngr.GetField( mobj->MapX, mobj->MapY ).Crit )
            return NULL;
        CritData* pnpc = CrMngr.GetProto( mobj->ProtoId );
        if( !pnpc )
            return NULL;

        CurProtoMap->MObjects.push_back( new MapObject( *mobj ) );
        mobj = CurProtoMap->MObjects[CurProtoMap->MObjects.size() - 1];
        mobj->RunTime.FromMap = CurProtoMap;
        mobj->RunTime.MapObjId = ++AnyId;

        CritterCl* cr = new CritterCl();
        cr->SetBaseType( pnpc->BaseType );
        cr->DefItemSlotHand->Init( ItemMngr.GetProtoItem( ITEM_DEF_SLOT ) );
        cr->DefItemSlotArmor->Init( ItemMngr.GetProtoItem( ITEM_DEF_ARMOR ) );
        cr->HexX = mobj->MapX;
        cr->HexY = mobj->MapY;
        cr->SetDir( (uint8)mobj->Dir );
        cr->Cond = CRITTER_CONDITION_LIFE;
        cr->Flags = mobj->ProtoId;
        memcpy( cr->Params, pnpc->Params, sizeof(pnpc->Params) );
        cr->Id = AnyId;
        cr->Init();
        HexMngr.AddCrit( cr );
        HexMngr.AffectCritter( mobj, cr );
        SelectAdd( mobj );
    }
    else if( mobj->MapObjType == MAP_OBJECT_ITEM || mobj->MapObjType == MAP_OBJECT_SCENERY )
    {
        ProtoItem* proto = ItemMngr.GetProtoItem( mobj->ProtoId );
        if( !proto )
            return NULL;

        CurProtoMap->MObjects.push_back( new MapObject( *mobj ) );
        mobj = CurProtoMap->MObjects.back();
        mobj->RunTime.FromMap = CurProtoMap;

        if( mobj->MapObjType == MAP_OBJECT_ITEM && mobj->ContainerUID )
            return mobj;

        mobj->RunTime.MapObjId = ++AnyId;
        if( HexMngr.AddItem( AnyId, mobj->ProtoId, mobj->MapX, mobj->MapY, 0, NULL ) )
        {
            HexMngr.AffectItem( mobj, HexMngr.GetItemById( AnyId ) );
            SelectAdd( mobj );
        }
    }
    return mobj;
}
