#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "Debugger.h"
#include "ItemManager.h"
#include "Map.h"
#include "MapManager.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "ServerScriptSort.h"

using namespace std;

Item* FOServer::SScriptFunc::Map_AddItem( Map* map, uint16 hx, uint16 hy, uint16 proto_id, uint count )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    ProtoItem* proto_item = ItemMngr.GetProtoItem( proto_id );
    if( !proto_item )
        SCRIPT_ERROR_R0( "Invalid proto id arg." );
    if( proto_item->IsBlocks() && !map->IsPlaceForItem( hx, hy, proto_item ) )
        SCRIPT_ERROR_R0( "No place for item." );
    if( !count )
        count = 1;
    return CreateItemOnHex( map, hx, hy, proto_id, count );
}

uint FOServer::SScriptFunc::Map_GetItemsHex( Map* map, uint16 hx, uint16 hy, ScriptArray* items )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    ItemPtrVec items_;
    map->GetItemsHex( hx, hy, items_, items != NULL );
    if( items )
        Script::AppendVectorToArrayRef<Item*>( items_, items );
    return (uint)items_.size();
}

uint FOServer::SScriptFunc::Map_GetItemsHexEx( Map* map, uint16 hx, uint16 hy, uint radius, uint16 pid, ScriptArray* items )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    ItemPtrVec items_;
    map->GetItemsHexEx( hx, hy, radius, pid, items_, items != NULL );
    if( items )
        Script::AppendVectorToArrayRef<Item*>( items_, items );
    return (uint)items_.size();
}

uint FOServer::SScriptFunc::Map_GetItemsByPid( Map* map, uint16 pid, ScriptArray* items )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    ItemPtrVec items_;
    map->GetItemsPid( pid, items_, items != NULL );
    if( items )
        Script::AppendVectorToArrayRef<Item*>( items_, items );
    return (uint)items_.size();
}

uint FOServer::SScriptFunc::Map_GetItemsByType( Map* map, int type, ScriptArray* items )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    ItemPtrVec items_;
    map->GetItemsType( type, items_, items != NULL );
    if( items )
        Script::AppendVectorToArrayRef<Item*>( items_, items );
    return (uint)items_.size();
}

Item* FOServer::SScriptFunc::Map_GetItem( Map* map, uint item_id )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !item_id )
        SCRIPT_ERROR_R0( "Item id arg is zero." );
    return map->GetItem( item_id );
}

Item* FOServer::SScriptFunc::Map_GetItemHex( Map* map, uint16 hx, uint16 hy, uint16 pid )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    return map->GetItemHex( hx, hy, pid, NULL );
}

Critter* FOServer::SScriptFunc::Map_GetCritterHex( Map* map, uint16 hx, uint16 hy )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    Critter* cr = map->GetHexCritter( hx, hy, false, true );
    if( !cr )
        cr = map->GetHexCritter( hx, hy, true, true );
    return cr;
}

Item* FOServer::SScriptFunc::Map_GetDoor( Map* map, uint16 hx, uint16 hy )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    return map->GetItemDoor( hx, hy );
}

Item* FOServer::SScriptFunc::Map_GetCar( Map* map, uint16 hx, uint16 hy )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    return map->GetItemCar( hx, hy );
}

MapObject* FOServer::SScriptFunc::Map_GetSceneryHex( Map* map, uint16 hx, uint16 hy, uint16 pid )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    return map->Proto->GetMapScenery( hx, hy, pid );
}

uint FOServer::SScriptFunc::Map_GetSceneriesHex( Map* map, uint16 hx, uint16 hy, ScriptArray* sceneries )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    MapObjectPtrVec mobjs;
    map->Proto->GetMapSceneriesHex( hx, hy, mobjs );
    if( !mobjs.size() )
        return 0;
    if( sceneries )
        Script::AppendVectorToArrayRef( mobjs, sceneries );
    return (uint)mobjs.size();
}

uint FOServer::SScriptFunc::Map_GetSceneriesHexEx( Map* map, uint16 hx, uint16 hy, uint radius, uint16 pid, ScriptArray* sceneries )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    MapObjectPtrVec mobjs;
    map->Proto->GetMapSceneriesHexEx( hx, hy, radius, pid, mobjs );
    if( !mobjs.size() )
        return 0;
    if( sceneries )
        Script::AppendVectorToArrayRef( mobjs, sceneries );
    return (uint)mobjs.size();
}

uint FOServer::SScriptFunc::Map_GetSceneriesByPid( Map* map, uint16 pid, ScriptArray* sceneries )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    MapObjectPtrVec mobjs;
    map->Proto->GetMapSceneriesByPid( pid, mobjs );
    if( !mobjs.size() )
        return 0;
    if( sceneries )
        Script::AppendVectorToArrayRef( mobjs, sceneries );
    return (uint)mobjs.size();
}

Critter* FOServer::SScriptFunc::Map_GetCritterById( Map* map, uint crid )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    Critter* cr = map->GetCritter( crid, true );
    // if(!cr) SCRIPT_ERROR_R0("Critter not found.");
    return cr;
}

uint FOServer::SScriptFunc::Map_GetCritters( Map* map, uint16 hx, uint16 hy, uint radius, int find_type, ScriptArray* critters )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    CrVec cr_vec;
    map->GetCrittersHex( hx, hy, radius, find_type, cr_vec, true /*critters!=NULL*/ );
    if( critters )
    {
        SortCritterByDist( hx, hy, cr_vec );
        Script::AppendVectorToArrayRef<Critter*>( cr_vec, critters );
    }
    return (uint)cr_vec.size();
}

uint FOServer::SScriptFunc::Map_GetCrittersByPids( Map* map, uint16 pid, int find_type, ScriptArray* critters )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );

    CrVec cr_vec;
    if( !pid )
    {
        CrVec map_critters;
        map->GetCritters( map_critters, true );
        cr_vec.reserve( map_critters.size() );
        for( auto it = map_critters.begin(), end = map_critters.end(); it != end; ++it )
        {
            Critter* cr = *it;
            if( cr->CheckFind( find_type ) )
                cr_vec.push_back( cr );
        }
    }
    else
    {
        PcVec map_npcs;
        map->GetNpcs( map_npcs, true );
        cr_vec.reserve( map_npcs.size() );
        for( auto it = map_npcs.begin(), end = map_npcs.end(); it != end; ++it )
        {
            Npc* npc = *it;
            if( npc->GetProtoId() == pid && npc->CheckFind( find_type ) )
                cr_vec.push_back( npc );
        }
    }

    if( critters )
    {
        // for(auto it=cr_vec.begin(),end=cr_vec.end();it!=end;++it) SYNC_LOCK(*it);
        Script::AppendVectorToArrayRef<Critter*>( cr_vec, critters );
    }
    return (uint)cr_vec.size();
}

uint FOServer::SScriptFunc::Map_GetCrittersInPath( Map* map, uint16 from_hx, uint16 from_hy, uint16 to_hx, uint16 to_hy, float angle, uint dist, int find_type, ScriptArray* critters )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    CrVec     cr_vec;
    TraceData trace;
    trace.TraceMap = map;
    trace.BeginHx = from_hx;
    trace.BeginHy = from_hy;
    trace.EndHx = to_hx;
    trace.EndHy = to_hy;
    trace.Dist = dist;
    trace.Angle = angle;
    trace.Critters = &cr_vec;
    trace.FindType = find_type;
    MapMngr.TraceBullet( trace );
    if( critters )
    {
        for( auto it = cr_vec.begin(), end = cr_vec.end(); it != end; ++it )
            SYNC_LOCK( *it );
        Script::AppendVectorToArrayRef<Critter*>( cr_vec, critters );
    }
    return (uint)cr_vec.size();
}

uint FOServer::SScriptFunc::Map_GetCrittersInPathBlock( Map* map, uint16 from_hx, uint16 from_hy, uint16 to_hx, uint16 to_hy, float angle, uint dist, int find_type, ScriptArray* critters, uint16& pre_block_hx, uint16& pre_block_hy, uint16& block_hx, uint16& block_hy )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    CrVec      cr_vec;
    UInt16Pair block, pre_block;
    TraceData  trace;
    trace.TraceMap = map;
    trace.BeginHx = from_hx;
    trace.BeginHy = from_hy;
    trace.EndHx = to_hx;
    trace.EndHy = to_hy;
    trace.Dist = dist;
    trace.Angle = angle;
    trace.Critters = &cr_vec;
    trace.FindType = find_type;
    trace.PreBlock = &pre_block;
    trace.Block = &block;
    MapMngr.TraceBullet( trace );
    if( critters )
    {
        for( auto it = cr_vec.begin(), end = cr_vec.end(); it != end; ++it )
            SYNC_LOCK( *it );
        Script::AppendVectorToArrayRef<Critter*>( cr_vec, critters );
    }
    pre_block_hx = pre_block.first;
    pre_block_hy = pre_block.second;
    block_hx = block.first;
    block_hy = block.second;
    return (uint)cr_vec.size();
}

uint FOServer::SScriptFunc::Map_GetCrittersWhoViewPath( Map* map, uint16 from_hx, uint16 from_hy, uint16 to_hx, uint16 to_hy, int find_type, ScriptArray* critters )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );

    CrVec cr_vec;
    if( critters )
        Script::AssignScriptArrayInVector<Critter*>( cr_vec, critters );

    CrVec map_critters;
    map->GetCritters( map_critters, true );
    for( auto it = map_critters.begin(), end = map_critters.end(); it != end; ++it )
    {
        Critter* cr = *it;
        if( cr->CheckFind( find_type ) &&
            std::find( cr_vec.begin(), cr_vec.end(), cr ) == cr_vec.end() &&
            IntersectCircleLine( cr->GetHexX(), cr->GetHexY(), cr->GetLook(), from_hx, from_hy, to_hx, to_hy ) )
            cr_vec.push_back( cr );
    }

    if( critters )
    {
        // for(auto it=cr_vec.begin(),end=cr_vec.end();it!=end;++it) SYNC_LOCK(*it);
        Script::AppendVectorToArrayRef<Critter*>( cr_vec, critters );
    }
    return (uint)cr_vec.size();
}

uint FOServer::SScriptFunc::Map_GetCrittersSeeing( Map* map, ScriptArray& critters, bool look_on_them, int find_type, ScriptArray* result_critters )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );

    CrVec cr_vec;
    Script::AssignScriptArrayInVector<Critter*>( cr_vec, &critters );

    for( int i = 0, j = critters.GetSize(); i < j; i++ )
    {
        Critter* cr = *(Critter**)critters.At( i );
        cr->GetCrFromVisCr( cr_vec, find_type, !look_on_them, true );
    }

    if( result_critters )
        Script::AppendVectorToArrayRef<Critter*>( cr_vec, result_critters );
    return (uint)cr_vec.size();
}

void FOServer::SScriptFunc::Map_GetHexInPath( Map* map, uint16 from_hx, uint16 from_hy, uint16& to_hx, uint16& to_hy, float angle, uint dist )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    UInt16Pair pre_block, block;
    TraceData  trace;
    trace.TraceMap = map;
    trace.BeginHx = from_hx;
    trace.BeginHy = from_hy;
    trace.EndHx = to_hx;
    trace.EndHy = to_hy;
    trace.Dist = dist;
    trace.Angle = angle;
    trace.PreBlock = &pre_block;
    trace.Block = &block;
    MapMngr.TraceBullet( trace );
    to_hx = pre_block.first;
    to_hy = pre_block.second;
}

void FOServer::SScriptFunc::Map_GetHexInPathWall( Map* map, uint16 from_hx, uint16 from_hy, uint16& to_hx, uint16& to_hy, float angle, uint dist )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    UInt16Pair last_passed;
    TraceData  trace;
    trace.TraceMap = map;
    trace.BeginHx = from_hx;
    trace.BeginHy = from_hy;
    trace.EndHx = to_hx;
    trace.EndHy = to_hy;
    trace.Dist = dist;
    trace.Angle = angle;
    trace.LastPassed = &last_passed;
    MapMngr.TraceBullet( trace );
    if( trace.IsHaveLastPassed )
    {
        to_hx = last_passed.first;
        to_hy = last_passed.second;
    }
    else
    {
        to_hx = from_hx;
        to_hy = from_hy;
    }
}

uint FOServer::SScriptFunc::Map_GetPathLengthHex( Map* map, uint16 from_hx, uint16 from_hy, uint16 to_hx, uint16 to_hy, uint cut )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( from_hx >= map->GetMaxHexX() || from_hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid from hexes args." );
    if( to_hx >= map->GetMaxHexX() || to_hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid to hexes args." );

    PathFindData pfd;
    pfd.Clear();
    pfd.MapId = map->GetId();
    pfd.FromX = from_hx;
    pfd.FromY = from_hy;
    pfd.ToX = to_hx;
    pfd.ToY = to_hy;
    pfd.Cut = cut;
    uint result = MapMngr.FindPath( pfd );
    if( result != FPATH_OK )
        return 0;
    PathStepVec& path = MapMngr.GetPath( pfd.PathNum );
    return (uint)path.size();
}

uint FOServer::SScriptFunc::Map_GetPathLengthCr( Map* map, Critter* cr, uint16 to_hx, uint16 to_hy, uint cut )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "Critter arg nullptr." );
    if( to_hx >= map->GetMaxHexX() || to_hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid to hexes args." );

    PathFindData pfd;
    pfd.Clear();
    pfd.MapId = map->GetId();
    pfd.FromCritter = cr;
    pfd.FromX = cr->GetHexX();
    pfd.FromY = cr->GetHexY();
    pfd.ToX = to_hx;
    pfd.ToY = to_hy;
    pfd.Multihex = cr->GetMultihex();
    pfd.Cut = cut;
    uint result = MapMngr.FindPath( pfd );
    if( result != FPATH_OK )
        return 0;
    PathStepVec& path = MapMngr.GetPath( pfd.PathNum );
    return (uint)path.size();
}
