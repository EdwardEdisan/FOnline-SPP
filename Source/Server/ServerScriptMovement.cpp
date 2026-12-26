#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "Random.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"

using namespace std;

bool FOServer::SScriptFunc::Crit_MoveRandom( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cr->GetMap() )
        SCRIPT_ERROR_R0( "Critter is on global." );
    return MoveRandom( cr );
}

bool FOServer::SScriptFunc::Crit_MoveToDir( Critter* cr, uint8 direction )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    Map* map = MapMngr.GetMap( cr->GetMap() );
    if( !map )
        SCRIPT_ERROR_R0( "Critter is on global." );
    if( direction >= DIRS_COUNT )
        SCRIPT_ERROR_R0( "Invalid direction arg." );

    uint16 hx = cr->GetHexX();
    uint16 hy = cr->GetHexY();
    MoveHexByDir( hx, hy, direction, map->GetMaxHexX(), map->GetMaxHexY() );
    uint16 move_flags = direction | BIN16( 00000000, 00111000 );
    bool   move = Act_Move( cr, hx, hy, move_flags );
    if( !move )
        SCRIPT_ERROR_R0( "Move fail." );
    cr->Send_Move( cr, move_flags );
    return true;
}

bool FOServer::SScriptFunc::Crit_TransitToHex( Critter* cr, uint16 hx, uint16 hy, uint8 dir )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->LockMapTransfers )
        SCRIPT_ERROR_R0( "Transfers locked." );
    Map* map = MapMngr.GetMap( cr->GetMap() );
    if( !map )
        SCRIPT_ERROR_R0( "Critter is on global." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    if( hx != cr->GetHexX() || hy != cr->GetHexY() )
    {
        if( dir < DIRS_COUNT && cr->Data.Dir != dir )
            cr->Data.Dir = dir;
        if( !MapMngr.Transit( cr, map, hx, hy, cr->GetDir(), 2, true ) )
            SCRIPT_ERROR_R0( "Transit fail." );
    }
    else if( dir < DIRS_COUNT && cr->Data.Dir != dir )
    {
        cr->Data.Dir = dir;
        cr->Send_Dir( cr );
        cr->SendA_Dir();
    }
    return true;
}

bool FOServer::SScriptFunc::Crit_TransitToMapHex( Critter* cr, uint map_id, uint16 hx, uint16 hy, uint8 dir, bool with_group )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->LockMapTransfers )
        SCRIPT_ERROR_R0( "Transfers locked." );
    if( !map_id )
        SCRIPT_ERROR_R0( "Map id arg is zero." );
    Map* map = MapMngr.GetMap( map_id );
    if( !map )
        SCRIPT_ERROR_R0( "Map not found." );

    if( !cr->GetMap() )
    {
        if( !with_group )
        {
            MapMngr.GM_LeaveGroup( cr );
            return Crit_TransitToMapHex( cr, map_id, hx, hy, dir, true );
        }
        if( dir < DIRS_COUNT && cr->Data.Dir != dir )
            cr->Data.Dir = dir;
        if( !cr->GroupMove )
            SCRIPT_ERROR_R0( "Group nullptr." );
        if( !MapMngr.GM_GroupToMap( cr->GroupMove, map, 0, hx, hy, cr->GetDir() ) )
            SCRIPT_ERROR_R0( "Transit from global to map fail." );
    }
    else
    {
        if( cr->GetMap() != map_id || cr->GetHexX() != hx || cr->GetHexY() != hy )
        {
            if( dir < DIRS_COUNT && cr->Data.Dir != dir )
                cr->Data.Dir = dir;
            if( !MapMngr.Transit( cr, map, hx, hy, cr->GetDir(), 2, true ) )
                SCRIPT_ERROR_R0( "Transit from map to map fail." );
        }
        else if( dir < DIRS_COUNT && cr->Data.Dir != dir )
        {
            cr->Data.Dir = dir;
            cr->Send_Dir( cr );
            cr->SendA_Dir();
        }
        else
            return true;
    }

    Location* loc = map->GetLocation( true );
    if( loc && DistSqrt( cr->Data.WorldX, cr->Data.WorldY, loc->Data.WX, loc->Data.WY ) > loc->GetRadius() )
    {
        cr->Data.WorldX = loc->Data.WX;
        cr->Data.WorldY = loc->Data.WY;
    }
    return true;
}

bool FOServer::SScriptFunc::Crit_TransitToMapEntire( Critter* cr, uint map_id, int entire, bool with_group )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->LockMapTransfers )
        SCRIPT_ERROR_R0( "Transfers locked." );
    if( !map_id )
        SCRIPT_ERROR_R0( "Map id arg is zero." );
    // if(cr->GetMap()==map_id) SCRIPT_ERROR_R0("Critter already on need map.");
    Map* map = MapMngr.GetMap( map_id );
    if( !map )
        SCRIPT_ERROR_R0( "Map not found." );

    uint16 hx, hy;
    uint8  dir;
    if( !map->GetStartCoord( hx, hy, dir, entire ) )
        SCRIPT_ERROR_R0( "Entire not found." );
    if( !cr->GetMap() )
    {
        if( !with_group )
        {
            MapMngr.GM_LeaveGroup( cr );
            return Crit_TransitToMapEntire( cr, map_id, entire, true );
        }
        if( !cr->GroupMove )
            SCRIPT_ERROR_R0( "Group nullptr." );
        if( !MapMngr.GM_GroupToMap( cr->GroupMove, map, 0, hx, hy, dir ) )
            SCRIPT_ERROR_R0( "Transit from global to map fail." );
    }
    else
    {
        if( !MapMngr.Transit( cr, map, hx, hy, dir, 2, true ) )
            SCRIPT_ERROR_R0( "Transit from map to map fail." );
    }

    Location* loc = map->GetLocation( true );
    if( loc && DistSqrt( cr->Data.WorldX, cr->Data.WorldY, loc->Data.WX, loc->Data.WY ) > loc->GetRadius() )
    {
        cr->Data.WorldX = loc->Data.WX;
        cr->Data.WorldY = loc->Data.WY;
    }

    return true;
}

bool FOServer::SScriptFunc::Crit_TransitToGlobal( Critter* cr, bool request_group )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->LockMapTransfers )
        SCRIPT_ERROR_R0( "Transfers locked." );
    if( !cr->GetMap() )
        return true;                   // SCRIPT_ERROR_R0("Critter already on global.");
    if( !MapMngr.TransitToGlobal( cr, 0, request_group ? FOLLOW_PREP : FOLLOW_FORCE, true ) )
        SCRIPT_ERROR_R0( "Transit fail." );
    return true;
}

bool FOServer::SScriptFunc::Crit_TransitToGlobalWithGroup( Critter* cr, ScriptArray& group )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->LockMapTransfers )
        SCRIPT_ERROR_R0( "Transfers locked." );
    if( !cr->GetMap() )
        SCRIPT_ERROR_R0( "Critter already on global." );
    if( !MapMngr.TransitToGlobal( cr, 0, FOLLOW_FORCE, true ) )
        SCRIPT_ERROR_R0( "Transit fail." );
    for( int i = 0, j = group.GetSize(); i < j; i++ )
    {
        Critter* cr_ = *(Critter**)group.At( i );
        if( !cr_ || cr_->IsNotValid || !cr_->GetMap() )
            continue;
        MapMngr.TransitToGlobal( cr_, cr->GetId(), FOLLOW_FORCE, true );
    }
    return true;
}

bool FOServer::SScriptFunc::Crit_TransitToGlobalGroup( Critter* cr, uint critter_id )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->LockMapTransfers )
        SCRIPT_ERROR_R0( "Transfers locked." );
    if( !cr->GetMap() )
        SCRIPT_ERROR_R0( "Critter already on global." );
    Critter* cr_global = CrMngr.GetCritter( critter_id, true );
    if( !cr_global )
        SCRIPT_ERROR_R0( "Critter on global not found." );
    if( cr_global->GetMap() || !cr_global->GroupMove )
        SCRIPT_ERROR_R0( "Founded critter is not on global." );
    if( !MapMngr.TransitToGlobal( cr, cr_global->GroupMove->Rule->GetId(), FOLLOW_FORCE, true ) )
        SCRIPT_ERROR_R0( "Transit fail." );
    return true;
}

int FOServer::SScriptFunc::Crit_GetPlayerCurrentAction(Critter* cr)
{
	if (cr->IsNotValid)
		SCRIPT_ERROR_R0("This nullptr.");
	return cr->GetCurrentAction();
}

bool FOServer::SScriptFunc::Crit_IsMoving(Critter* cr)
{
	if (cr->IsNotValid)
		SCRIPT_ERROR_R0("This nullptr.");
	uint tick = Timer::GameTick();
	//WriteLog("Critter::Crit_IsMoving - \t%s:\t gameTick = %u, PrevHexTick = %u", cr->GetName(), tick, cr->PrevHexTick);
	return (int)tick - (int)(cr->PrevHexTick) < 400;
}

bool FOServer::SScriptFunc::Crit_IsWalking(Critter* cr)
{
	if (cr->IsNotValid)
		SCRIPT_ERROR_R0("This nullptr.");
	return Crit_IsMoving(cr) && !cr->IsRuning;
}

bool FOServer::SScriptFunc::Crit_IsRunning(Critter* cr)
{
	if (cr->IsNotValid)
		SCRIPT_ERROR_R0("This nullptr.");
	return Crit_IsMoving(cr) && cr->IsRuning;
}
