#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "ItemManager.h"
#include "Map.h"
#include "Server.h"
#include "Script.h"
#include "ScriptBind.h"
#include "ScriptUtils.h"

using namespace std;

AIDataPlane* FOServer::SScriptFunc::NpcPlane_GetCopy( AIDataPlane* plane )
{
    return plane->GetCopy();
}

AIDataPlane* FOServer::SScriptFunc::NpcPlane_SetChild( AIDataPlane* plane, AIDataPlane* child_plane )
{
    if( child_plane->Assigned )
        child_plane = child_plane->GetCopy();
    else
        child_plane->AddRef();
    plane->ChildPlane = child_plane;
    return child_plane;
}

AIDataPlane* FOServer::SScriptFunc::NpcPlane_GetChild( AIDataPlane* plane, uint index )
{
    AIDataPlane* result = plane->ChildPlane;
    for( uint i = 0; i < index && result; i++ )
        result = result->ChildPlane;
    return result;
}

bool FOServer::SScriptFunc::NpcPlane_Misc_SetScript( AIDataPlane* plane, ScriptString& func_name )
{
    int bind_id = Script::Bind( func_name.c_str(), "void %s(Critter&)", false );
    if( bind_id <= 0 )
        SCRIPT_ERROR_R0( "Script not found." );
    plane->Misc.ScriptBindId = bind_id;
    return true;
}

uint FOServer::SScriptFunc::Npc_ErasePlane( Critter* npc, int plane_type, bool all )
{
    if( npc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R0( "Critter is not npc." );

    Npc*            npc_ = (Npc*)npc;
    AIDataPlaneVec& planes = npc_->GetPlanes();
    uint            result = 0;
    for( auto it = planes.begin(); it != planes.end();)
    {
        AIDataPlane* p = *it;
        if( p->Type == plane_type || plane_type == -1 )
        {
            if( !result && it == planes.begin() )
                npc->SendA_XY();

            p->Assigned = false;
            p->Release();
            it = planes.erase( it );

            result++;
            if( !all )
                break;
        }
        else
            ++it;
    }

    return result;
}

bool FOServer::SScriptFunc::Npc_ErasePlaneIndex( Critter* npc, uint index )
{
    if( npc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R0( "Critter is not npc." );

    Npc*            npc_ = (Npc*)npc;
    AIDataPlaneVec& planes = npc_->GetPlanes();
    if( index >= planes.size() )
        SCRIPT_ERROR_R0( "Invalid index arg." );

    AIDataPlane* p = planes[index];
    if( !index )
        npc->SendA_XY();
    p->Assigned = false;
    p->Release();
    planes.erase( planes.begin() + index );
    return true;
}

void FOServer::SScriptFunc::Npc_DropPlanes( Critter* npc )
{
    if( npc->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R( "Critter is not npc." );

    Npc*            npc_ = (Npc*)npc;
    npc_->GetPlanes();
    npc_->DropPlanes();
}

bool FOServer::SScriptFunc::Npc_IsNoPlanes( Critter* npc )
{
    if( npc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R0( "Critter is not npc." );
    return ( (Npc*)npc )->IsNoPlanes();
}

bool FOServer::SScriptFunc::Npc_IsCurPlane( Critter* npc, int plane_type )
{
    if( npc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R0( "Critter is not npc." );
    Npc* npc_ = (Npc*)npc;
    return npc_->IsCurPlane( plane_type );
}

AIDataPlane* FOServer::SScriptFunc::Npc_GetCurPlane( Critter* npc )
{
    if( npc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R0( "Critter is not npc." );
    Npc* npc_ = (Npc*)npc;
    if( npc_->IsNoPlanes() )
        return NULL;
    return npc_->GetPlanes()[0];
}

uint FOServer::SScriptFunc::Npc_GetPlanes( Critter* npc, ScriptArray* arr )
{
    if( npc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R0( "Critter is not npc." );
    Npc* npc_ = (Npc*)npc;
    if( npc_->IsNoPlanes() )
        return 0;
    if( arr )
        Script::AppendVectorToArrayRef<AIDataPlane*>( npc_->GetPlanes(), arr );
    return (uint)npc_->GetPlanes().size();
}

uint FOServer::SScriptFunc::Npc_GetPlanesIdentifier( Critter* npc, int identifier, ScriptArray* arr )
{
    if( npc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R0( "Critter is not npc." );
    Npc* npc_ = (Npc*)npc;
    if( npc_->IsNoPlanes() )
        return 0;
    AIDataPlaneVec planes = npc_->GetPlanes();   // Copy
    for( auto it = planes.begin(); it != planes.end();)
        if( (*it)->Identifier != identifier )
            it = planes.erase( it );
        else
            ++it;
    if( !arr )
        return (uint)planes.size();
    Script::AppendVectorToArrayRef<AIDataPlane*>( planes, arr );
    return (uint)planes.size();
}

uint FOServer::SScriptFunc::Npc_GetPlanesIdentifier2( Critter* npc, int identifier, uint identifier_ext, ScriptArray* arr )
{
    if( npc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R0( "Critter is not npc." );
    Npc* npc_ = (Npc*)npc;
    if( npc_->IsNoPlanes() )
        return 0;
    AIDataPlaneVec planes = npc_->GetPlanes();   // Copy
    for( auto it = planes.begin(); it != planes.end();)
        if( (*it)->Identifier != identifier || (*it)->IdentifierExt != identifier_ext )
            it = planes.erase( it );
        else
            ++it;
    if( !arr )
        return (uint)planes.size();
    Script::AppendVectorToArrayRef<AIDataPlane*>( planes, arr );
    return (uint)planes.size();
}

bool FOServer::SScriptFunc::Npc_AddPlane( Critter* npc, AIDataPlane& plane )
{
    if( npc->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R0( "Critter is not npc." );
    Npc* npc_ = (Npc*)npc;
    if( npc_->IsNoPlanes() )
        npc_->SetWait( 0 );
    if( plane.Assigned )
    {
        npc_->AddPlane( REASON_FROM_SCRIPT, plane.GetCopy(), false );
    }
    else
    {
        plane.AddRef();
        npc_->AddPlane( REASON_FROM_SCRIPT, &plane, false );
    }
    return true;
}

void FOServer::SScriptFunc::Crit_AddEnemyInStack( Critter* cr, uint critter_id )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    cr->AddEnemyInStack( critter_id );
}

bool FOServer::SScriptFunc::Crit_CheckEnemyInStack( Critter* cr, uint critter_id )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return cr->CheckEnemyInStack( critter_id );
}

void FOServer::SScriptFunc::Crit_EraseEnemyFromStack( Critter* cr, uint critter_id )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    cr->EraseEnemyInStack( critter_id );
}

void FOServer::SScriptFunc::Crit_ChangeEnemyStackSize( Critter* cr, uint new_size )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( new_size > MAX_ENEMY_STACK )
        SCRIPT_ERROR_R( "New size arg is greater than max enemy stack size." );
    for( int i = cr->Data.EnemyStackCount; i < MAX_ENEMY_STACK; i++ )
        cr->Data.EnemyStack[i] = 0;
    cr->Data.EnemyStackCount = new_size;
}

void FOServer::SScriptFunc::Crit_GetEnemyStack( Critter* cr, ScriptArray& arr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    int     stack_count = MIN( cr->Data.EnemyStackCount, MAX_ENEMY_STACK );
    UIntVec dw;
    dw.resize( stack_count );
    for( int i = 0; i < stack_count; i++ )
        dw[i] = cr->Data.EnemyStack[i];
    Script::AppendVectorToArray( dw, &arr );
}

void FOServer::SScriptFunc::Crit_ClearEnemyStack( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    for( int i = 0; i < MAX_ENEMY_STACK; i++ )
        cr->Data.EnemyStack[i] = 0;
}

void FOServer::SScriptFunc::Crit_ClearEnemyStackNpc( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    for( int i = 0; i < MAX_ENEMY_STACK; i++ )
    {
        if( CRITTER_ID_IS_NPC( cr->Data.EnemyStack[i] ) )
        {
            cr->Data.EnemyStack[i] = 0;
            for( int j = i; j < MAX_ENEMY_STACK - 1; j++ )
                cr->Data.EnemyStack[j] = cr->Data.EnemyStack[j + 1];
            cr->Data.EnemyStack[MAX_ENEMY_STACK - 1] = 0;
        }
    }
}

void FOServer::SScriptFunc::Crit_SetBagRefreshTime( Critter* cr, uint real_minutes )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    // Existing scripts use uint(-1) to disable inventory refresh.
    if( real_minutes == UINT32_MAX )
        cr->Data.BagRefreshTime = -1;
    else if( real_minutes <= SHRT_MAX )
        cr->Data.BagRefreshTime = static_cast<short>( real_minutes );
    else
        SCRIPT_ERROR_R( "Bag refresh time out of range." );
}

uint FOServer::SScriptFunc::Crit_GetBagRefreshTime( Critter* cr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    return (uint)cr->Data.BagRefreshTime;
}

void FOServer::SScriptFunc::Crit_SetInternalBag( Critter* cr, ScriptArray& pids, ScriptArray* min_counts, ScriptArray* max_counts, ScriptArray* slots )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( pids.GetSize() >= MAX_NPC_BAGS )
        SCRIPT_ERROR_R( "Pids count arg is greater than maximum." );
    if( min_counts && min_counts->GetSize() != pids.GetSize() )
        SCRIPT_ERROR_R( "Different sizes in pids and minCounts args." );
    if( max_counts && max_counts->GetSize() != pids.GetSize() )
        SCRIPT_ERROR_R( "Different sizes in pids and maxCounts args." );
    if( slots && slots->GetSize() != pids.GetSize() )
        SCRIPT_ERROR_R( "Different sizes in pids and slots args." );

    uint count = pids.GetSize();
    static_assert( MAX_NPC_BAGS <= UINT8_MAX );
    uint8 end_count = 0;
    for( uint i = 0; i < count; i++ )
    {
        uint16     pid = *(uint16*)pids.At( i );
        ProtoItem* proto_item = ItemMngr.GetProtoItem( pid );
        if( !proto_item )
        {
            SCRIPT_ERROR( "Proto item not found, skip." );
            continue;
        }
        uint min_count = (min_counts ? *(uint*)min_counts->At( i ) : 1);
        uint max_count = (max_counts ? *(uint*)max_counts->At( i ) : 1);
        uint slot = (slots ? *(int*)slots->At( i ) : SLOT_INV);
        if( min_count > max_count )
        {
            SCRIPT_ERROR( "MIN count is greater than max count, skip." );
            continue;
        }

        NpcBagItem& item = cr->Data.Bag[end_count];
        item.ItemPid = pid;
        item.MinCnt = min_count;
        item.MaxCnt = max_count;
        item.ItemSlot = slot;
        end_count++;
    }
    cr->Data.BagSize = end_count;
}

uint FOServer::SScriptFunc::Crit_GetInternalBag( Critter* cr, ScriptArray* pids, ScriptArray* min_counts, ScriptArray* max_counts, ScriptArray* slots )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R0( "This nullptr." );
    if( !cr->Data.BagSize )
        return 0;

    uint count = cr->Data.BagSize;
    for( uint i = 0; i < count; ++i )
        if( cr->Data.Bag[i].ItemPid > UINT16_MAX )
            SCRIPT_ERROR_R0( "Bag item pid out of range." );
    if( pids || min_counts || max_counts || slots )
    {
        if( pids )
            pids->Resize( pids->GetSize() + count );
        if( min_counts )
            min_counts->Resize( min_counts->GetSize() + count );
        if( max_counts )
            max_counts->Resize( max_counts->GetSize() + count );
        if( slots )
            slots->Resize( slots->GetSize() + count );
        for( uint i = 0; i < count; i++ )
        {
            NpcBagItem& item = cr->Data.Bag[i];
            if( pids )
                *(uint16*)pids->At( pids->GetSize() - count + i ) = static_cast<uint16>( item.ItemPid );
            if( min_counts )
                *(uint*)min_counts->At( min_counts->GetSize() - count + i ) = item.MinCnt;
            if( max_counts )
                *(uint*)max_counts->At( max_counts->GetSize() - count + i ) = item.MaxCnt;
            if( slots )
                *(int*)slots->At( slots->GetSize() - count + i ) = item.ItemSlot;
        }
    }
    return count;
}

AIDataPlane* FOServer::SScriptFunc::Global_CreatePlane()
{
    return new AIDataPlane( 0, 0 );
}

uint FOServer::SScriptFunc::Global_GetBagItems( uint bag_id, ScriptArray* pids, ScriptArray* min_counts, ScriptArray* max_counts, ScriptArray* slots )
{
    NpcBag& bag = AIMngr.GetBag( bag_id );
    if( bag.empty() )
        return 0;

    UIntVec bag_data;
    bag_data.reserve( 100 );
    for( uint i = 0, j = (uint)bag.size(); i < j; i++ )
    {
        NpcBagCombination& bc = bag[i];
        for( uint k = 0, l = (uint)bc.size(); k < l; k++ )
        {
            NpcBagItems& bci = bc[k];
            for( uint m = 0, n = (uint)bci.size(); m < n; m++ )
            {
                NpcBagItem& item = bci[m];
                if( item.ItemPid > UINT16_MAX )
                    SCRIPT_ERROR_R0( "Bag item pid out of range." );
                bag_data.push_back( item.ItemPid );
                bag_data.push_back( item.MinCnt );
                bag_data.push_back( item.MaxCnt );
                bag_data.push_back( item.ItemSlot );
            }
        }
    }

    uint count = (uint)bag_data.size() / 4;
    if( pids || min_counts || max_counts || slots )
    {
        if( pids )
            pids->Resize( pids->GetSize() + count );
        if( min_counts )
            min_counts->Resize( min_counts->GetSize() + count );
        if( max_counts )
            max_counts->Resize( max_counts->GetSize() + count );
        if( slots )
            slots->Resize( slots->GetSize() + count );
        for( uint i = 0; i < count; i++ )
        {
            if( pids )
                *(uint16*)pids->At( pids->GetSize() - count + i ) = static_cast<uint16>( bag_data[i * 4] );
            if( min_counts )
                *(uint*)min_counts->At( min_counts->GetSize() - count + i ) = bag_data[i * 4 + 1];
            if( max_counts )
                *(uint*)max_counts->At( max_counts->GetSize() - count + i ) = bag_data[i * 4 + 2];
            if( slots )
                *(int*)slots->At( slots->GetSize() - count + i ) = bag_data[i * 4 + 3];
        }
    }
    return count;
}
