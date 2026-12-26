#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "Ini.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"

using namespace std;

uint FOServer::SScriptFunc::Location_GetId( Location* loc )
{
    if( loc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return loc->GetId();
}

uint16 FOServer::SScriptFunc::Location_GetProtoId( Location* loc )
{
    if( loc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return loc->GetPid();
}

bool FOServer::SScriptFunc::Location_SetEvent( Location* loc, int event_type, ScriptString* func_name )
{
    if( loc->IsNotValid )
        SCRIPT_ERROR_R0( "Location nullptr." );
    if( event_type < 0 || event_type >= LOCATION_EVENT_MAX )
        SCRIPT_ERROR_R0( "Invalid event type arg for location." );
    if( !func_name || !func_name->length() )
        loc->FuncId[event_type] = 0;
    else
        loc->FuncId[event_type] = Script::Bind( func_name->c_str(), LocationEventFuncName[event_type], false );

    if( func_name && func_name->length() && loc->FuncId[event_type] <= 0 )
        SCRIPT_ERROR_R0( "Function not found." );
    return true;
}

uint FOServer::SScriptFunc::Location_GetMapCount( Location* loc )
{
    if( loc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return loc->GetMapsCount();
}

Map* FOServer::SScriptFunc::Location_GetMap( Location* loc, uint16 map_pid )
{
    if( loc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    MapVec& maps = loc->GetMapsNoLock();
    for( auto it = maps.begin(), end = maps.end(); it != end; ++it )
    {
        Map* map = *it;
        if( map->GetPid() == map_pid )
        {
            SYNC_LOCK( map );
            return map;
        }
    }
    return NULL;
}

Map* FOServer::SScriptFunc::Location_GetMapByIndex( Location* loc, uint index )
{
    if( loc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    MapVec& maps = loc->GetMapsNoLock();
    if( index >= maps.size() )
        SCRIPT_ERROR_R0( "Invalid index arg." );
    Map* map = maps[index];
    SYNC_LOCK( map );
    return map;
}

uint FOServer::SScriptFunc::Location_GetMaps( Location* loc, ScriptArray* maps )
{
    if( loc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    MapVec maps_;
    loc->GetMaps( maps_, maps != NULL );
    if( maps )
        Script::AppendVectorToArrayRef<Map*>( maps_, maps );
    return (uint)maps_.size();
}

bool FOServer::SScriptFunc::Location_Reload( Location* loc )
{
    if( loc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    MapVec maps;
    loc->GetMaps( maps, true );
    for( auto it = maps.begin(), end = maps.end(); it != end; ++it )
    {
        Map* map = *it;
        if( !RegenerateMap( map ) )
            SCRIPT_ERROR_R0( "Reload map in location fail." );
    }
    return true;
}

void FOServer::SScriptFunc::Location_Update( Location* loc )
{
    if( loc->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    loc->Update();
}

void FOServer::SScriptFunc::Location_EventFinish( Location* loc, bool deleted )
{
    if( loc->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    loc->EventFinish( deleted );
}

bool FOServer::SScriptFunc::Location_EventEnter( Location* loc, ScriptArray& group, uint8 entrance )
{
    if( loc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return loc->EventEnter( &group, entrance );
}

uint FOServer::SScriptFunc::Global_CreateLocation( uint16 loc_pid, uint16 wx, uint16 wy, ScriptArray* critters )
{
    if( !MapMngr.IsInitProtoLocation( loc_pid ) )
        SCRIPT_ERROR_R0( "Proto location is not init." );

    // Create and generate location
    Location* loc = MapMngr.CreateLocation( loc_pid, wx, wy, 0 );
    if( !loc )
    {
        WriteLogF( _FUNC_, " - Unable to create location, pid<%u>.\n", loc_pid );
        SCRIPT_ERROR_R0( "Unable to create location." );
    }

    // Add Known locations to critters
    if( !critters )
        return loc->GetId();
    for( uint i = 0, j = critters->GetSize(); i < j; i++ )
    {
        Critter* cr = *(Critter**)critters->At( i );
        if( cr->IsPlayer() )
        {
            Client* cl = (Client*)cr;
            cl->AddKnownLoc( loc->GetId() );
            if( !cl->GetMap() )
                cl->Send_GlobalLocation( loc, true );
            if( loc->IsAutomaps() )
                cl->Send_AutomapsInfo( NULL, loc );

            const auto zx = static_cast<uint16>( GM_ZONE( loc->Data.WX ) );
            const auto zy = static_cast<uint16>( GM_ZONE( loc->Data.WY ) );
            if( cl->GMapFog.Get2Bit( zx, zy ) == WORLDMAP_FOG_FULL )
            {
                cl->GMapFog.Set2Bit( zx, zy, WORLDMAP_FOG_HALF );
                if( !cl->GetMap() )
                    cl->Send_GlobalMapFog( zx, zy, WORLDMAP_FOG_HALF );
            }
        }
    }
    return loc->GetId();
}

void FOServer::SScriptFunc::Global_DeleteLocation( uint loc_id )
{
    Location* loc = MapMngr.GetLocation( loc_id );
    if( loc )
        loc->Data.ToGarbage = true;
    MapMngr.RunGarbager();
}

Map* FOServer::SScriptFunc::Global_GetMap( uint map_id )
{
    if( !map_id )
        SCRIPT_ERROR_R0( "Map id arg is zero." );
    return MapMngr.GetMap( map_id );
}

Map* FOServer::SScriptFunc::Global_GetMapByPid( uint16 map_pid, uint skip_count )
{
    if( !map_pid || map_pid >= MAX_PROTO_MAPS )
        SCRIPT_ERROR_R0( "Invalid map proto id arg." );
    return MapMngr.GetMapByPid( map_pid, skip_count );
}

Location* FOServer::SScriptFunc::Global_GetLocation( uint loc_id )
{
    if( !loc_id )
        SCRIPT_ERROR_R0( "Location id arg is zero." );
    return MapMngr.GetLocation( loc_id );
}

Location* FOServer::SScriptFunc::Global_GetLocationByPid( uint16 loc_pid, uint skip_count )
{
    if( !loc_pid || loc_pid >= MAX_PROTO_LOCATIONS )
        SCRIPT_ERROR_R0( "Invalid location proto id arg." );
    return MapMngr.GetLocationByPid( loc_pid, skip_count );
}

uint FOServer::SScriptFunc::Global_GetLocations( uint16 wx, uint16 wy, uint radius, ScriptArray* locations )
{
    LocVec locs;
    MapMngr.GetLocations( locs, false );
    LocVec locs_;
    locs_.reserve( locs.size() );
    for( auto it = locs.begin(), end = locs.end(); it != end; ++it )
    {
        Location* loc = *it;
        if( DistSqrt( wx, wy, loc->Data.WX, loc->Data.WY ) <= radius + loc->GetRadius() )
            locs_.push_back( loc );
    }

    if( locations )
    {
        for( auto it = locs_.begin(), end = locs_.end(); it != end; ++it )
            SYNC_LOCK( *it );
        Script::AppendVectorToArrayRef<Location*>( locs_, locations );
    }
    return (uint)locs_.size();
}

uint FOServer::SScriptFunc::Global_GetVisibleLocations( uint16 wx, uint16 wy, uint radius, Critter* cr, ScriptArray* locations )
{
    LocVec locs;
    MapMngr.GetLocations( locs, false );
    LocVec locs_;
    locs_.reserve( locs.size() );
    for( auto it = locs.begin(), end = locs.end(); it != end; ++it )
    {
        Location* loc = *it;
        if( DistSqrt( wx, wy, loc->Data.WX, loc->Data.WY ) <= radius + loc->GetRadius() &&
            (loc->IsVisible() || (cr && cr->IsPlayer() && ( (Client*)cr )->CheckKnownLocById( loc->GetId() ) ) ) )
            locs_.push_back( loc );
    }

    if( locations )
    {
        for( auto it = locs_.begin(), end = locs_.end(); it != end; ++it )
            SYNC_LOCK( *it );
        Script::AppendVectorToArrayRef<Location*>( locs_, locations );
    }
    return (uint)locs_.size();
}

uint FOServer::SScriptFunc::Global_GetZoneLocationIds( uint16 zx, uint16 zy, uint zone_radius, ScriptArray* locations )
{
    UIntVec loc_ids;
    MapMngr.GetZoneLocations( zx, zy, zone_radius, loc_ids );

    if( locations )
        Script::AppendVectorToArray<uint>( loc_ids, locations );
    return (uint)loc_ids.size();
}

uint FOServer::SScriptFunc::Global_GetAllMaps( uint16 pid, ScriptArray* maps )
{
    MapVec maps_;
    MapMngr.GetMaps( maps_, false );
    MapVec maps__;
    maps__.reserve( maps_.size() );
    for( auto it = maps_.begin(), end = maps_.end(); it != end; ++it )
    {
        Map* map = *it;
        if( !pid || pid == map->GetPid() )
            maps__.push_back( map );
    }

    if( maps )
    {
        for( auto it = maps__.begin(), end = maps__.end(); it != end; ++it )
            SYNC_LOCK( *it );
        Script::AppendVectorToArrayRef<Map*>( maps__, maps );
    }
    return (uint)maps__.size();
}

uint FOServer::SScriptFunc::Global_GetAllLocations( uint16 pid, ScriptArray* locations )
{
    LocVec locs;
    MapMngr.GetLocations( locs, false );
    LocVec locs_;
    locs_.reserve( locs.size() );
    for( auto it = locs.begin(), end = locs.end(); it != end; ++it )
    {
        Location* loc = *it;
        if( !pid || pid == loc->GetPid() )
            locs_.push_back( loc );
    }

    if( locations )
    {
        for( auto it = locs_.begin(), end = locs_.end(); it != end; ++it )
            SYNC_LOCK( *it );
        Script::AppendVectorToArrayRef<Location*>( locs_, locations );
    }
    return (uint)locs_.size();
}
