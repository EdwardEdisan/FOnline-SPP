#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "Map.h"
#include "MapManager.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "ServerScriptSort.h"

using namespace std;

int SortCritterHx = 0, SortCritterHy = 0;
bool SortCritterByDistPred( Critter* cr1, Critter* cr2 )
{
    return DistGame( SortCritterHx, SortCritterHy, cr1->GetHexX(), cr1->GetHexY() ) < DistGame( SortCritterHx, SortCritterHy, cr2->GetHexX(), cr2->GetHexY() );
}
void SortCritterByDist( Critter* cr, CrVec& critters )
{
    SortCritterHx = cr->GetHexX();
    SortCritterHy = cr->GetHexY();
    std::sort( critters.begin(), critters.end(), SortCritterByDistPred );
}
void SortCritterByDist( int hx, int hy, CrVec& critters )
{
    SortCritterHx = hx;
    SortCritterHy = hy;
    std::sort( critters.begin(), critters.end(), SortCritterByDistPred );
}

void FOServer::SScriptFunc::Crit_RefreshVisible( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    cr->ProcessVisibleCritters();
    cr->ProcessVisibleItems();
}

void FOServer::SScriptFunc::Crit_ViewMap( Critter* cr, Map* map, uint look, uint16 hx, uint16 hy, uint8 dir )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( map->IsNotValid )
        SCRIPT_ERROR_R( "Map arg nullptr." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid hexes args." );
    if( !cr->IsPlayer() )
        return;
    if( dir >= DIRS_COUNT )
        dir = cr->GetDir();
    if( !look )
        look = cr->GetLook();

    if( look > UINT16_MAX )
        SCRIPT_ERROR_R( "View distance out of range." );
    cr->ViewMapId = map->GetId();
    cr->ViewMapPid = map->GetPid();
    cr->ViewMapLook = static_cast<uint16>( look );
    cr->ViewMapHx = hx;
    cr->ViewMapHy = hy;
    cr->ViewMapDir = dir;
    cr->ViewMapLocId = 0;
    cr->ViewMapLocEnt = 0;
    cr->Send_LoadMap( map );
}

uint FOServer::SScriptFunc::Crit_GetCritters( Critter* cr, bool look_on_me, int find_type, ScriptArray* critters )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );

    CrVec cr_vec;
    for( auto it = (look_on_me ? cr->VisCr.begin() : cr->VisCrSelf.begin() ), end = (look_on_me ? cr->VisCr.end() : cr->VisCrSelf.end() ); it != end; ++it )
    {
        Critter* cr_ = *it;
        if( cr_->CheckFind( find_type ) )
            cr_vec.push_back( cr_ );
    }

    if( critters )
    {
        SortCritterByDist( cr, cr_vec );
        for( auto it = cr_vec.begin(), end = cr_vec.end(); it != end; ++it )
            SYNC_LOCK( *it );
        Script::AppendVectorToArrayRef<Critter*>( cr_vec, critters );
    }
    return (uint)cr_vec.size();
}

uint FOServer::SScriptFunc::Crit_GetFollowGroup( Critter* cr, int find_type, ScriptArray* critters )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );

    CrVec cr_vec;
    for( auto it = cr->VisCrSelf.begin(), end = cr->VisCrSelf.end(); it != end; ++it )
    {
        Critter* cr_ = *it;
        if( cr_->GetFollowCrId() == cr->GetId() && cr_->CheckFind( find_type ) )
            cr_vec.push_back( cr_ );
    }

    if( critters )
    {
        SortCritterByDist( cr, cr_vec );
        for( auto it = cr_vec.begin(), end = cr_vec.end(); it != end; ++it )
            SYNC_LOCK( *it );
        Script::AppendVectorToArrayRef<Critter*>( cr_vec, critters );
    }
    return (uint)cr_vec.size();
}

Critter* FOServer::SScriptFunc::Crit_GetFollowLeader( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    uint leader_id = cr->GetFollowCrId();
    if( !leader_id )
        return NULL;
    return cr->GetCritSelf( leader_id, true );
}

ScriptArray* FOServer::SScriptFunc::Crit_GetGlobalGroup( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->GetMap() || !cr->GroupMove )
        return NULL;
    ScriptArray* result = MapMngr.GM_CreateGroupArray( cr->GroupMove );
    if( !result )
        SCRIPT_ERROR_R0( "Fail to create group." );
    return result;
}

bool FOServer::SScriptFunc::Crit_IsGlobalGroupLeader( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return !cr->GetMap() && cr->GroupMove && cr->GroupMove->Rule == cr;
}

void FOServer::SScriptFunc::Crit_LeaveGlobalGroup( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    // if(cr->GetMap() || !cr->GroupMove || cr->GroupMove->GetSize()<2) return;
    MapMngr.GM_LeaveGroup( cr );
}

void FOServer::SScriptFunc::Crit_GiveGlobalGroupLead( Critter* cr, Critter* to_cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( to_cr->IsNotValid )
        SCRIPT_ERROR_R( "To critter this nullptr." );
    // if(cr->GetMap() || !cr->GroupMove || cr->GroupMove->GetSize()<2 || cr==to_cr) return;
    MapMngr.GM_GiveRule( cr, to_cr );
}

uint FOServer::SScriptFunc::Npc_GetTalkedPlayers( Critter* cr, ScriptArray* players )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cr->IsNpc() )
        SCRIPT_ERROR_R0( "Critter is not npc." );

    uint  talk = 0;
    CrVec players_;
    for( auto it = cr->VisCr.begin(), end = cr->VisCr.end(); it != end; ++it )
    {
        Critter* member = *it;
        if( !member->IsPlayer() )
            continue;

        Client* cl = (Client*)member;
        if( cl->Talk.TalkType == TALK_WITH_NPC && cl->Talk.TalkNpc == member->GetId() )
        {
            talk++;
            if( players )
                players_.push_back( cl );
        }
    }

    if( players )
    {
        SortCritterByDist( cr, players_ );
        for( auto it = players_.begin(), end = players_.end(); it != end; ++it )
            SYNC_LOCK( *it );
        Script::AppendVectorToArrayRef<Critter*>( players_, players );
    }
    return talk;
}

bool FOServer::SScriptFunc::Crit_IsSeeCr( Critter* cr, Critter* cr_ )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr_->IsNotValid )
        return false;
    if( cr == cr_ )
        return true;
    CrVec& critters = (cr->GetMap() ? cr->VisCrSelf : cr->GroupMove->CritMove);
    return std::find( critters.begin(), critters.end(), cr_ ) != critters.end();
}

bool FOServer::SScriptFunc::Crit_IsSeenByCr( Critter* cr, Critter* cr_ )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr_->IsNotValid )
        return false;
    if( cr == cr_ )
        return true;
    CrVec& critters = (cr->GetMap() ? cr->VisCr : cr->GroupMove->CritMove);
    return std::find( critters.begin(), critters.end(), cr_ ) != critters.end();
}

bool FOServer::SScriptFunc::Crit_IsSeeItem( Critter* cr, Item* item )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( item->IsNotValid )
        return false;
    return cr->CountIdVisItem( item->GetId() );
}
