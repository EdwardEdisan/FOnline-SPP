#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "CritterType.h"
#include "Map.h"
#include "MapManager.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"

using namespace std;

bool FOServer::SScriptFunc::Crit_IsPlayer( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->IsPlayer();
}

bool FOServer::SScriptFunc::Crit_IsNpc( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->IsNpc();
}

bool FOServer::SScriptFunc::Crit_IsCanWalk( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->IsCanWalk();
}

bool FOServer::SScriptFunc::Crit_IsCanRun( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->IsCanRun();
}

bool FOServer::SScriptFunc::Crit_IsCanRotate( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return CritType::IsCanRotate( cr->GetCrType() );
}

bool FOServer::SScriptFunc::Crit_IsCanAim( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return CritType::IsCanAim( cr->GetCrType() ) && !cr->IsRawParam( MODE_NO_AIM );
}

bool FOServer::SScriptFunc::Crit_IsAnim1( Critter* cr, uint index )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return CritType::IsAnim1( cr->GetCrType(), index );
}

uint8 FOServer::SScriptFunc::Cl_GetAccess( Critter* cl )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cl->IsPlayer() )
        SCRIPT_ERROR_R0( "Critter is not player." );
    return ( (Client*)cl )->Access;
}

void FOServer::SScriptFunc::Cl_SetAccess( Critter* cl, uint8 access )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( !cl->IsPlayer() )
        SCRIPT_ERROR_R( "Critter is not player." );

    ( (Client*)cl )->Access = access;
}

uint FOServer::SScriptFunc::Cl_GetUID( Critter* cl, uint8 index )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cl->IsPlayer() )
        SCRIPT_ERROR_R0( "Critter is not player." );

    if( index >= 5 ) // magic number
        SCRIPT_ERROR_R0( "Invalid index arg." );

    return ( (Client*)cl )->UID[index];
}

uint FOServer::SScriptFunc::Cl_GetIp( Critter* cl )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cl->IsPlayer() )
        SCRIPT_ERROR_R0( "Critter is not player." );

    return ( (Client*)cl )->GetIp();
}

ScriptString* FOServer::SScriptFunc::Cl_GetIpString( Critter* cl )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cl->IsPlayer() )
        SCRIPT_ERROR_R0( "Critter is not player." );

    return new ScriptString( ( (Client*)cl )->GetIpStr() );
}

bool FOServer::SScriptFunc::Cl_get_IsDisconnected( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cr->IsPlayer() )
        SCRIPT_ERROR_R0( "Critter is not player." );

    return ( (Client*)cr )->IsDisconnected;
}

void FOServer::SScriptFunc::Cl_DropTimers( Critter* cl )
{
    if( cl->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( !cl->IsPlayer() )
        return;
    Client* cl_ = (Client*)cl;
    cl_->DropTimers( true );
}

bool FOServer::SScriptFunc::Crit_IsLife( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->IsLife();
}

bool FOServer::SScriptFunc::Crit_IsKnockout( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->IsKnockout();
}

bool FOServer::SScriptFunc::Crit_IsDead( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->IsDead();
}

bool FOServer::SScriptFunc::Crit_IsFree( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->IsFree() && !cr->IsWait();
}

bool FOServer::SScriptFunc::Crit_IsBusy( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->IsBusy() || cr->IsWait();
}

void FOServer::SScriptFunc::Crit_Wait( Critter* cr, uint ms )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    cr->SetWait( ms );
    if( cr->IsPlayer() )
    {
        Client* cl = (Client*)cr;
        cl->SetBreakTime( ms );
        cl->Send_ParamOther( OTHER_BREAK_TIME, ms );
    }
}

/*uint FOServer::SScriptFunc::Crit_GetWait(Critter* cr)
   {
        if(cr->IsNotValid) SCRIPT_ERROR_R0("This nullptr.");
        if(cr->IsPlayer())
        {
                cr->SetBreakTime(ms);
                cr->Send_ParamOther(OTHER_BREAK_TIME,cr->GetBreakTime());
        }
        else if(cr->IsNpc())
        {
                ((Npc*)cr)->SetWait(ms);
        }
   }*/

void FOServer::SScriptFunc::Crit_ToDead( Critter* cr, uint anim2, Critter* killer )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( cr->IsDead() )
        return;                  // SCRIPT_ERROR_R("Critter already dead.");

    KillCritter( cr, anim2, killer );
}

bool FOServer::SScriptFunc::Crit_ToLife( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->IsLife() )
        return true;                  // SCRIPT_ERROR_R("Critter already life.");

    if( cr->IsDead() )
    {
        if( !cr->GetMap() )
            SCRIPT_ERROR_R0( "Critter on global map." );
        Map* map = MapMngr.GetMap( cr->GetMap() );
        if( !map )
            SCRIPT_ERROR_R0( "Map not found." );
        if( !map->IsHexesPassed( cr->GetHexX(), cr->GetHexY(), cr->GetMultihex() ) )
            SCRIPT_ERROR_R0( "Position busy." );
        RespawnCritter( cr );
    }
    else
    {
        if( cr->Data.Params[ST_CURRENT_HP] <= 0 )
            cr->Data.Params[ST_CURRENT_HP] = 1;
        if( cr->Data.Params[ST_CURRENT_AP] <= 0 )
            cr->Data.Params[ST_CURRENT_AP] = AP_DIVIDER;
        cr->KnockoutAp = 0;
        cr->TryUpOnKnockout();
    }

    if( !cr->IsLife() )
        SCRIPT_ERROR_R0( "Respawn critter fail." );
    return true;
}

bool FOServer::SScriptFunc::Crit_ToKnockout( Critter* cr, uint anim2begin, uint anim2idle, uint anim2end, uint lost_ap, uint16 knock_hx, uint16 knock_hy )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( cr->IsDead() )
        SCRIPT_ERROR_R0( "Critter is dead." );

    if( cr->IsKnockout() )
    {
        cr->KnockoutAp += lost_ap;
        return true;
    }

    Map* map = MapMngr.GetMap( cr->GetMap() );
    if( !map )
        SCRIPT_ERROR_R0( "Critter map not found." );
    if( knock_hx >= map->GetMaxHexX() || knock_hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );

    if( cr->GetHexX() != knock_hx || cr->GetHexY() != knock_hy )
    {
        bool passed = false;
        uint multihex = cr->GetMultihex();
        if( multihex )
        {
            map->UnsetFlagCritter( cr->GetHexX(), cr->GetHexY(), multihex, false );
            passed = map->IsHexesPassed( knock_hx, knock_hy, multihex );
            map->SetFlagCritter( cr->GetHexX(), cr->GetHexY(), multihex, false );
        }
        else
        {
            passed = map->IsHexPassed( knock_hx, knock_hy );
        }
        if( !passed )
            SCRIPT_ERROR_R0( "Knock hexes is busy." );
    }

    KnockoutCritter( cr, anim2begin, anim2idle, anim2end, lost_ap, knock_hx, knock_hy );
    return true;
}

void FOServer::SScriptFunc::Crit_AddScore( Critter* cr, uint score, int val )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( score >= SCORES_MAX )
        SCRIPT_ERROR_R( "Score arg is greater than max scores." );
    SetScore( score, cr, val );
}

int FOServer::SScriptFunc::Crit_GetScore( Critter* cr, uint score )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( score >= SCORES_MAX )
        SCRIPT_ERROR_R0( "Score arg is greater than max scores." );
    return cr->Data.Scores[score];
}

void FOServer::SScriptFunc::Crit_AddHolodiskInfo( Critter* cr, uint holodisk_num )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    AddPlayerHoloInfo( cr, holodisk_num, true );
}

void FOServer::SScriptFunc::Crit_EraseHolodiskInfo( Critter* cr, uint holodisk_num )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    ErasePlayerHoloInfo( cr, holodisk_num, true );
}

bool FOServer::SScriptFunc::Crit_IsHolodiskInfo( Critter* cr, uint holodisk_num )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    for( int i = 0; i < cr->Data.HoloInfoCount; i++ )
        if( cr->Data.HoloInfo[i] == holodisk_num )
            return true;
    return false;
}

void FOServer::SScriptFunc::Crit_SetDir( Critter* cr, uint8 dir )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( dir >= DIRS_COUNT )
        SCRIPT_ERROR_R( "Invalid direction arg." );
    if( cr->Data.Dir == dir )
        return;                      // SCRIPT_ERROR_R("Direction already set.");

    cr->Data.Dir = dir;
    if( cr->GetMap() )
    {
        cr->Send_Dir( cr );
        cr->SendA_Dir();
    }
}

bool FOServer::SScriptFunc::Crit_PickItem( Critter* cr, uint16 hx, uint16 hy, uint16 pid )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    Map* map = MapMngr.GetMap( cr->GetMap() );
    if( !map )
        SCRIPT_ERROR_R0( "Map not found." );
    if( hx >= map->GetMaxHexX() || hy >= map->GetMaxHexY() )
        SCRIPT_ERROR_R0( "Invalid hexes args." );
    bool pick = Act_PickItem( cr, hx, hy, pid );
    if( !pick )
        SCRIPT_ERROR_R0( "Pick fail." );
    return true;
}

void FOServer::SScriptFunc::Crit_SetFavoriteItem( Critter* cr, int slot, uint16 pid )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    switch( slot )
    {
        case SLOT_HAND1:
            cr->Data.FavoriteItemPid[SLOT_HAND1] = pid;
            break;
        case SLOT_HAND2:
            cr->Data.FavoriteItemPid[SLOT_HAND2] = pid;
            break;
        case SLOT_ARMOR:
            cr->Data.FavoriteItemPid[SLOT_ARMOR] = pid;
            break;
        default:
            SCRIPT_ERROR( "Invalid slot arg." );
            break;
    }
}

uint16 FOServer::SScriptFunc::Crit_GetFavoriteItem( Critter* cr, int slot )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    switch( slot )
    {
        case SLOT_HAND1:
            return cr->Data.FavoriteItemPid[SLOT_HAND1];
        case SLOT_HAND2:
            return cr->Data.FavoriteItemPid[SLOT_HAND2];
        case SLOT_ARMOR:
            return cr->Data.FavoriteItemPid[SLOT_ARMOR];
        default:
            SCRIPT_ERROR( "Invalid slot arg." );
            break;
    }
    return 0;
}

bool FOServer::SScriptFunc::Crit_SetScript( Critter* cr, ScriptString* script )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !script || !script->length() )
    {
        cr->Data.ScriptId = 0;
    }
    else
    {
        if( !cr->ParseScript( script->c_str(), true ) )
            SCRIPT_ERROR_R0( "Script function not found." );
    }
    return true;
}

uint FOServer::SScriptFunc::Crit_GetScriptId( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->Data.ScriptId;
}

uint16 FOServer::SScriptFunc::Crit_GetProtoId( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->Data.ProtoId;
}

uint FOServer::SScriptFunc::Crit_GetMultihex( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->GetMultihex();
}

void FOServer::SScriptFunc::Crit_SetMultihex( Critter* cr, int value )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( value < -1 || value > MAX_HEX_OFFSET )
        SCRIPT_ERROR_R( "Invalid multihex arg value." );
    if( cr->Data.Multihex == value )
        return;

    uint old_mh = cr->GetMultihex();
    cr->Data.Multihex = static_cast<short>( value );
    uint new_mh = cr->GetMultihex();

    if( old_mh != new_mh && cr->GetMap() && !cr->IsDead() )
    {
        Map* map = MapMngr.GetMap( cr->GetMap() );
        if( map )
        {
            map->UnsetFlagCritter( cr->GetHexX(), cr->GetHexY(), old_mh, false );
            map->SetFlagCritter( cr->GetHexX(), cr->GetHexY(), new_mh, false );
        }
    }

    cr->Send_ParamOther( OTHER_MULTIHEX, value );
    cr->SendA_ParamOther( OTHER_MULTIHEX, value );
}
