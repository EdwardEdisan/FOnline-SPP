#include "Core.h"

#include "ItemManager.h"
#include "Mapper.h"
#include "MapperScriptError.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "Text.h"
#include "Utils.h"

using namespace std;

ScriptString* FOMapper::SScriptFunc::MapperObject_get_ScriptName( MapObject& mobj )
{
    return new ScriptString( mobj.ScriptName );
}

void FOMapper::SScriptFunc::MapperObject_set_ScriptName( MapObject& mobj, ScriptString* str )
{
    Str::Copy( mobj.ScriptName, str ? str->c_str() : NULL );
}

ScriptString* FOMapper::SScriptFunc::MapperObject_get_FuncName( MapObject& mobj )
{
    return new ScriptString( mobj.FuncName );
}

void FOMapper::SScriptFunc::MapperObject_set_FuncName( MapObject& mobj, ScriptString* str )
{
    Str::Copy( mobj.FuncName, str ? str->c_str() : NULL );
}

uint8 FOMapper::SScriptFunc::MapperObject_get_Critter_Cond( MapObject& mobj )
{
    if( mobj.MapObjType != MAP_OBJECT_CRITTER )
        SCRIPT_ERROR_R0( "Map object is not critter." );
    return mobj.MCritter.Cond;
}

void FOMapper::SScriptFunc::MapperObject_set_Critter_Cond( MapObject& mobj, uint8 value )
{
    if( mobj.MapObjType != MAP_OBJECT_CRITTER )
        SCRIPT_ERROR_R( "Map object is not critter." );
    if( !mobj.RunTime.FromMap )
        return;
    if( value < CRITTER_CONDITION_LIFE || value > CRITTER_CONDITION_DEAD )
        return;
    if( mobj.MCritter.Cond == CRITTER_CONDITION_DEAD && value != CRITTER_CONDITION_LIFE )
    {
        for( auto it = mobj.RunTime.FromMap->MObjects.begin(); it != mobj.RunTime.FromMap->MObjects.end(); ++it )
        {
            MapObject* mobj_ = *it;
            if( mobj_->MapObjType == MAP_OBJECT_CRITTER && mobj_->MCritter.Cond != CRITTER_CONDITION_DEAD && mobj_->MapX == mobj.MapX && mobj_->MapY == mobj.MapY )
                return;
        }
    }
    mobj.MCritter.Cond = value;
}

ScriptString* FOMapper::SScriptFunc::MapperObject_get_PicMap( MapObject& mobj )
{
    if( mobj.MapObjType != MAP_OBJECT_ITEM && mobj.MapObjType != MAP_OBJECT_SCENERY )
        SCRIPT_ERROR_RX( "Map object is not item or scenery.", new ScriptString( "" ) );
    if( mobj.RunTime.PicMapName[0] )
        return new ScriptString( mobj.RunTime.PicMapName );
    ProtoItem* proto_item = ItemMngr.GetProtoItem( mobj.ProtoId );
    if( !proto_item )
        SCRIPT_ERROR_RX( "Proto item not found.", new ScriptString( "" ) );
    const char* name = Str::GetName( proto_item->PicMap );
    if( !name )
        SCRIPT_ERROR_RX( "Name not found.", new ScriptString( "" ) );
    return new ScriptString( name );
}

void FOMapper::SScriptFunc::MapperObject_set_PicMap( MapObject& mobj, ScriptString* str )
{
    if( mobj.MapObjType != MAP_OBJECT_ITEM && mobj.MapObjType != MAP_OBJECT_SCENERY )
        SCRIPT_ERROR_R( "Map object is not item or scenery." );
    Str::Copy( mobj.RunTime.PicMapName, str->c_str() );
    mobj.MItem.PicMapHash = Str::GetHash( mobj.RunTime.PicMapName );
}

ScriptString* FOMapper::SScriptFunc::MapperObject_get_PicInv( MapObject& mobj )
{
    if( mobj.MapObjType != MAP_OBJECT_ITEM && mobj.MapObjType != MAP_OBJECT_SCENERY )
        SCRIPT_ERROR_RX( "Map object is not item or scenery.", new ScriptString( "" ) );
    return new ScriptString( mobj.RunTime.PicInvName );
}

void FOMapper::SScriptFunc::MapperObject_set_PicInv( MapObject& mobj, ScriptString* str )
{
    if( mobj.MapObjType != MAP_OBJECT_ITEM && mobj.MapObjType != MAP_OBJECT_SCENERY )
        SCRIPT_ERROR_R( "Map object is not item or scenery." );
    Str::Copy( mobj.RunTime.PicInvName, str->c_str() );
    mobj.MItem.PicInvHash = Str::GetHash( mobj.RunTime.PicInvName );
}

void FOMapper::SScriptFunc::MapperObject_Update( MapObject& mobj )
{
    if( mobj.RunTime.FromMap && mobj.RunTime.FromMap == Self->CurProtoMap )
        Self->UpdateMapObject( &mobj );
}

MapObject* FOMapper::SScriptFunc::MapperObject_AddChild( MapObject& mobj, uint16 pid )
{
    ProtoItem* proto_item = ItemMngr.GetProtoItem( pid );
    if( !proto_item || !proto_item->IsContainer() )
        SCRIPT_ERROR_R0( "Object is not container item." );
    ProtoItem* proto_item_ = ItemMngr.GetProtoItem( pid );
    if( !proto_item_ || !proto_item_->IsItem() )
        SCRIPT_ERROR_R0( "Added child is not item." );

    MapObject* mobj_ = new MapObject();
    if( !mobj_ )
        return NULL;
    mobj_->RunTime.FromMap = mobj.RunTime.FromMap;
    mobj_->MapObjType = MAP_OBJECT_ITEM;
    mobj_->ProtoId = pid;
    mobj_->MapX = mobj.MapX;
    mobj_->MapY = mobj.MapY;
    if( !mobj.UID )
        mobj.UID = ++mobj.RunTime.FromMap->LastObjectUID;
    mobj_->ContainerUID = mobj.UID;
    return mobj_;
}

uint FOMapper::SScriptFunc::MapperObject_GetChilds( MapObject& mobj, ScriptArray* objects )
{
    if( !mobj.RunTime.FromMap )
        return 0;
    if( mobj.MapObjType != MAP_OBJECT_ITEM && mobj.MapObjType != MAP_OBJECT_CRITTER )
        return 0;
    MapObjectPtrVec objects_;
    if( mobj.UID )
    {
        for( auto it = mobj.RunTime.FromMap->MObjects.begin(); it != mobj.RunTime.FromMap->MObjects.end(); ++it )
        {
            MapObject* mobj_ = *it;
            if( mobj_->ContainerUID == mobj.UID )
                objects_.push_back( mobj_ );
        }
    }
    if( objects )
        Script::AppendVectorToArrayRef( objects_, objects );
    return (uint)objects_.size();
}

void FOMapper::SScriptFunc::MapperObject_MoveToHex( MapObject& mobj, uint16 hx, uint16 hy )
{
    ProtoMap* pmap = mobj.RunTime.FromMap;
    if( !pmap )
        return;
    if( mobj.ContainerUID )
        return;

    if( hx >= pmap->Header.MaxHexX )
        hx = pmap->Header.MaxHexX - 1;
    if( hy >= pmap->Header.MaxHexY )
        hy = pmap->Header.MaxHexY - 1;
    Self->MoveMapObject( &mobj, hx, hy );
}

void FOMapper::SScriptFunc::MapperObject_MoveToHexOffset( MapObject& mobj, int x, int y )
{
    ProtoMap* pmap = mobj.RunTime.FromMap;
    if( !pmap )
        return;
    if( mobj.ContainerUID )
        return;

    int64 hx = static_cast<int64>( mobj.MapX ) + x;
    int64 hy = static_cast<int64>( mobj.MapY ) + y;
    hx = CLAMP( hx, 0, pmap->Header.MaxHexX - 1 );
    hy = CLAMP( hy, 0, pmap->Header.MaxHexY - 1 );
    Self->MoveMapObject( &mobj, static_cast<uint16>( hx ), static_cast<uint16>( hy ) );
}

void FOMapper::SScriptFunc::MapperObject_MoveToDir( MapObject& mobj, uint8 dir )
{
    ProtoMap* pmap = mobj.RunTime.FromMap;
    if( !pmap )
        return;
    if( mobj.ContainerUID )
        return;

    int hx = mobj.MapX;
    int hy = mobj.MapY;
    MoveHexByDirUnsafe( hx, hy, dir );
    hx = CLAMP( hx, 0, pmap->Header.MaxHexX - 1 );
    hy = CLAMP( hy, 0, pmap->Header.MaxHexY - 1 );
    Self->MoveMapObject( &mobj, static_cast<uint16>( hx ), static_cast<uint16>( hy ) );
}

void FOMapper::SScriptFunc::Global_DeleteObject( MapObject* mobj )
{
    if( mobj )
        Self->DeleteMapObject( mobj );
}

void FOMapper::SScriptFunc::Global_DeleteObjects( ScriptArray& objects )
{
    for( int i = 0, j = objects.GetSize(); i < j; i++ )
    {
        MapObject* mobj = *(MapObject**)objects.At( i );
        if( mobj )
            Self->DeleteMapObject( mobj );
    }
}

void FOMapper::SScriptFunc::Global_SelectObject( MapObject* mobj, bool set )
{
    if( mobj )
    {
        if( set )
            Self->SelectAdd( mobj );
        else
            Self->SelectErase( mobj );
    }
}

void FOMapper::SScriptFunc::Global_SelectObjects( ScriptArray& objects, bool set )
{
    for( int i = 0, j = objects.GetSize(); i < j; i++ )
    {
        MapObject* mobj = *(MapObject**)objects.At( i );
        if( mobj )
        {
            if( set )
                Self->SelectAdd( mobj );
            else
                Self->SelectErase( mobj );
        }
    }
}

MapObject* FOMapper::SScriptFunc::Global_GetSelectedObject()
{
    return Self->SelectedObj.size() ? Self->SelectedObj[0].MapObj : NULL;
}

uint FOMapper::SScriptFunc::Global_GetSelectedObjects( ScriptArray* objects )
{
    MapObjectPtrVec objects_;
    objects_.reserve( Self->SelectedObj.size() );
    for( uint i = 0, j = (uint)Self->SelectedObj.size(); i < j; i++ )
        objects_.push_back( Self->SelectedObj[i].MapObj );
    if( objects )
        Script::AppendVectorToArrayRef( objects_, objects );
    return (uint)objects_.size();
}
