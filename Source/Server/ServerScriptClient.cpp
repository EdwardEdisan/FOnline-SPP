#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "Map.h"
#include "MapManager.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"

using namespace std;

bool FOServer::SScriptFunc::Cl_IsKnownLoc( Critter* cl, bool by_id, uint loc_num )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cl->IsPlayer() )
        SCRIPT_ERROR_R0( "Critter is not player." );
    Client* cl_ = (Client*)cl;
    if( by_id )
        return cl_->CheckKnownLocById( loc_num );
    return cl_->CheckKnownLocByPid( (uint16)loc_num );
}

bool FOServer::SScriptFunc::Cl_SetKnownLoc( Critter* cl, bool by_id, uint loc_num )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cl->IsPlayer() )
        SCRIPT_ERROR_R0( "Critter is not player." );
    Client*   cl_ = (Client*)cl;
    Location* loc = (by_id ? MapMngr.GetLocation( loc_num ) : MapMngr.GetLocationByPid( (uint16)loc_num, 0 ) );
    if( !loc )
        SCRIPT_ERROR_R0( "Location not found." );

    cl_->AddKnownLoc( loc->GetId() );
    if( loc->IsAutomaps() )
        cl_->Send_AutomapsInfo( NULL, loc );
    if( !cl_->GetMap() )
        cl_->Send_GlobalLocation( loc, true );

    const auto zx = static_cast<uint16>( GM_ZONE( loc->Data.WX ) );
    const auto zy = static_cast<uint16>( GM_ZONE( loc->Data.WY ) );
    if( cl_->GMapFog.Get2Bit( zx, zy ) == WORLDMAP_FOG_FULL )
    {
        cl_->GMapFog.Set2Bit( zx, zy, WORLDMAP_FOG_HALF );
        if( !cl_->GetMap() )
            cl_->Send_GlobalMapFog( zx, zy, WORLDMAP_FOG_HALF );
    }
    return true;
}

bool FOServer::SScriptFunc::Cl_UnsetKnownLoc( Critter* cl, bool by_id, uint loc_num )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cl->IsPlayer() )
        SCRIPT_ERROR_R0( "Critter is not player." );

    Client*   cl_ = (Client*)cl;
    Location* loc = (by_id ? MapMngr.GetLocation( loc_num ) : MapMngr.GetLocationByPid( (uint16)loc_num, 0 ) );
    if( !loc )
        SCRIPT_ERROR_R0( "Location not found." );
    if( !cl_->CheckKnownLocById( loc->GetId() ) )
        SCRIPT_ERROR_R0( "Player is not know this location." );

    cl_->EraseKnownLoc( loc->GetId() );
    if( !cl_->GetMap() )
        cl_->Send_GlobalLocation( loc, false );
    return true;
}

void FOServer::SScriptFunc::Cl_SetFog( Critter* cl, uint16 zone_x, uint16 zone_y, int fog )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( !cl->IsPlayer() )
        SCRIPT_ERROR_R( "Critter is not player." );
    if( zone_x >= GameOpt.GlobalMapWidth || zone_y >= GameOpt.GlobalMapHeight )
        SCRIPT_ERROR_R( "Invalid world map pos arg." );
    if( fog < WORLDMAP_FOG_FULL || fog > WORLDMAP_FOG_NONE )
        SCRIPT_ERROR_R( "Invalid fog arg." );

    Client* cl_ = (Client*)cl;
    cl_->GetDataExt();     // Generate ext data
    cl_->GMapFog.Set2Bit( zone_x, zone_y, fog );
    if( !cl_->GetMap() )
        cl_->Send_GlobalMapFog( zone_x, zone_y, static_cast<uint8>( fog ) );
}

int FOServer::SScriptFunc::Cl_GetFog( Critter* cl, uint16 zone_x, uint16 zone_y )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cl->IsPlayer() )
        SCRIPT_ERROR_R0( "Critter is not player." );
    if( zone_x >= GameOpt.GlobalMapWidth || zone_y >= GameOpt.GlobalMapHeight )
        SCRIPT_ERROR_R0( "Invalid world map pos arg." );

    Client* cl_ = (Client*)cl;
    cl_->GetDataExt();     // Generate ext data
    return cl_->GMapFog.Get2Bit( zone_x, zone_y );
}

void FOServer::SScriptFunc::Cl_ShowContainer( Critter* cl, Critter* cr_cont, Item* item_cont, uint8 transfer_type )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( !cl->IsPlayer() )
        return;                     // SCRIPT_ERROR_R("Critter is not player.");
    if( cr_cont )
    {
        if( cr_cont->IsNotValid )
            SCRIPT_ERROR_R( "Critter container nullptr." );
        ( (Client*)cl )->Send_ContainerInfo( cr_cont, transfer_type, true );
    }
    else if( item_cont )
    {
        if( item_cont->IsNotValid )
            SCRIPT_ERROR_R( "Item container nullptr." );
        ( (Client*)cl )->Send_ContainerInfo( item_cont, transfer_type, true );
    }
    else
    {
        ( (Client*)cl )->Send_ContainerInfo();
    }
}

void FOServer::SScriptFunc::Cl_ShowScreen( Critter* cl, int screen_type, uint param, ScriptString* func_name )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( !cl->IsPlayer() )
        return;                     // SCRIPT_ERROR_R("Critter is not player.");

    int bind_id = 0;
    if( func_name && func_name->length() )
    {
        bind_id = Script::Bind( func_name->c_str(), "void %s(Critter&,uint,string&)", false );
        if( bind_id <= 0 )
            SCRIPT_ERROR_R( "Function not found." );
    }

    Client* cl_ = (Client*)cl;
    cl_->ScreenCallbackBindId = bind_id;
    cl_->Send_ShowScreen( screen_type, param, bind_id != 0 );
}

void FOServer::SScriptFunc::Cl_RunClientScript( Critter* cl, ScriptString& func_name, int p0, int p1, int p2, ScriptString* p3, ScriptArray* p4 )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( !cl->IsPlayer() )
        SCRIPT_ERROR_R( "Critter is not player." );

    UIntVec dw;
    if( p4 )
        Script::AssignScriptArrayInVector<uint>( dw, p4 );

    Client* cl_ = (Client*)cl;
    cl_->Send_RunClientScript( func_name.c_str(), p0, p1, p2, p3 ? p3->c_str() : NULL, dw );
}

void FOServer::SScriptFunc::Cl_Disconnect( Critter* cl )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( !cl->IsPlayer() )
        SCRIPT_ERROR_R( "Critter is not player." );
    Client* cl_ = (Client*)cl;
    if( cl_->IsOnline() )
        cl_->Disconnect();
}
