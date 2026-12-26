#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "Map.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"

using namespace std;

void FOServer::SScriptFunc::Map_EventFinish( Map* map, bool deleted )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map->EventFinish( deleted );
}

void FOServer::SScriptFunc::Map_EventLoop0( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map->EventLoop( 0 );
}

void FOServer::SScriptFunc::Map_EventLoop1( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map->EventLoop( 1 );
}

void FOServer::SScriptFunc::Map_EventLoop2( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map->EventLoop( 2 );
}

void FOServer::SScriptFunc::Map_EventLoop3( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map->EventLoop( 3 );
}

void FOServer::SScriptFunc::Map_EventLoop4( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map->EventLoop( 4 );
}

void FOServer::SScriptFunc::Map_EventInCritter( Map* map, Critter* cr )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "Critter arg nullptr." );
    map->EventInCritter( cr );
}

void FOServer::SScriptFunc::Map_EventOutCritter( Map* map, Critter* cr )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "Critter arg nullptr." );
    map->EventOutCritter( cr );
}

void FOServer::SScriptFunc::Map_EventCritterDead( Map* map, Critter* cr, Critter* killer )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "Critter arg nullptr." );
    if( killer && killer->IsNotValid )
        SCRIPT_ERROR_R( "Killer arg nullptr." );
    map->EventCritterDead( cr, killer );
}

void FOServer::SScriptFunc::Map_EventTurnBasedBegin( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map->EventTurnBasedBegin();
}

void FOServer::SScriptFunc::Map_EventTurnBasedEnd( Map* map )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    map->EventTurnBasedEnd();
}

void FOServer::SScriptFunc::Map_EventTurnBasedProcess( Map* map, Critter* cr, bool begin_turn )
{
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "Critter arg nullptr." );
    map->EventTurnBasedProcess( cr, begin_turn );
}
