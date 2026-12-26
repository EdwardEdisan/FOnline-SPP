#include "Core.h"

#include "CritterManager.h"
#include "GameOptions.h"
#include "ItemManager.h"
#include "Mapper.h"
#include "MapperScriptError.h"
#include "Script.h"
#include "ScriptUtils.h"

using namespace std;

uint FOMapper::SScriptFunc::Global_TabGetTileDirs( int tab, ScriptArray* dir_names, ScriptArray* include_subdirs )
{
    if( tab < 0 || tab >= TAB_COUNT )
        SCRIPT_ERROR_R0( "Wrong tab arg." );

    TileTab& ttab = Self->TabsTiles[tab];
    if( dir_names )
    {
        asUINT i = dir_names->GetSize();
        dir_names->Resize( dir_names->GetSize() + (uint)ttab.TileDirs.size() );
        for( uint k = 0, l = (uint)ttab.TileDirs.size(); k < l; k++, i++ )
        {
            ScriptString** p = (ScriptString**)dir_names->At( i );
            *p = new ScriptString( ttab.TileDirs[k] );
        }
    }
    if( include_subdirs )
        Script::AppendVectorToArray( ttab.TileSubDirs, include_subdirs );
    return (uint)ttab.TileDirs.size();
}

uint FOMapper::SScriptFunc::Global_TabGetItemPids( int tab, ScriptString* sub_tab, ScriptArray* item_pids )
{
    if( tab < 0 || tab >= TAB_COUNT )
        SCRIPT_ERROR_R0( "Wrong tab arg." );
    if( sub_tab && sub_tab->length() && !Self->Tabs[tab].count( sub_tab->c_std_str() ) )
        return 0;

    SubTab& stab = Self->Tabs[tab][sub_tab && sub_tab->length() ? sub_tab->c_std_str() : DEFAULT_SUB_TAB];
    if( item_pids )
        Script::AppendVectorToArray( stab.ItemProtos, item_pids );
    return (uint)stab.ItemProtos.size();
}

uint FOMapper::SScriptFunc::Global_TabGetCritterPids( int tab, ScriptString* sub_tab, ScriptArray* critter_pids )
{
    if( tab < 0 || tab >= TAB_COUNT )
        SCRIPT_ERROR_R0( "Wrong tab arg." );
    if( sub_tab && sub_tab->length() && !Self->Tabs[tab].count( sub_tab->c_std_str() ) )
        return 0;

    SubTab& stab = Self->Tabs[tab][sub_tab && sub_tab->length() ? sub_tab->c_std_str() : DEFAULT_SUB_TAB];
    if( critter_pids )
        Script::AppendVectorToArray( stab.NpcProtos, critter_pids );
    return (uint)stab.NpcProtos.size();
}

void FOMapper::SScriptFunc::Global_TabSetTileDirs( int tab, ScriptArray* dir_names, ScriptArray* include_subdirs )
{
    if( tab < 0 || tab >= TAB_COUNT )
        SCRIPT_ERROR_R( "Wrong tab arg." );
    if( dir_names && include_subdirs && dir_names->GetSize() != include_subdirs->GetSize() )
        return;

    TileTab& ttab = Self->TabsTiles[tab];
    ttab.TileDirs.clear();
    ttab.TileSubDirs.clear();

    if( dir_names )
    {
        for( uint i = 0, j = dir_names->GetSize(); i < j; i++ )
        {
            ScriptString* name = *(ScriptString**)dir_names->At( i );
            if( name && name->length() )
            {
                ttab.TileDirs.push_back( name->c_std_str() );
                ttab.TileSubDirs.push_back( include_subdirs ? *(bool*)include_subdirs->At( i ) : false );
            }
        }
    }

    if( Self->IsMapperStarted )
        Self->RefreshTiles( tab );
}

void FOMapper::SScriptFunc::Global_TabSetItemPids( int tab, ScriptString* sub_tab, ScriptArray* item_pids )
{
    if( tab < 0 || tab >= TAB_COUNT )
        SCRIPT_ERROR_R( "Wrong tab arg." );
    if( !sub_tab || !sub_tab->length() || sub_tab->c_std_str() == DEFAULT_SUB_TAB )
        return;

    // Add protos to sub tab
    if( item_pids && item_pids->GetSize() )
    {
        ProtoItemVec proto_items;
        for( int i = 0, j = item_pids->GetSize(); i < j; i++ )
        {
            uint16     pid = *(uint16*)item_pids->At( i );
            ProtoItem* proto_item = ItemMngr.GetProtoItem( pid );
            if( proto_item )
                proto_items.push_back( *proto_item );
        }

        if( proto_items.size() )
        {
            SubTab& stab = Self->Tabs[tab][sub_tab->c_std_str()];
            stab.ItemProtos = proto_items;
        }
    }
    // Delete sub tab
    else
    {
        auto it = Self->Tabs[tab].find( sub_tab->c_std_str() );
        if( it != Self->Tabs[tab].end() )
        {
            if( Self->TabsActive[tab] == &(*it).second )
                Self->TabsActive[tab] = NULL;
            Self->Tabs[tab].erase( it );
        }
    }

    // Recalculate whole pids
    SubTab& stab_default = Self->Tabs[tab][DEFAULT_SUB_TAB];
    stab_default.ItemProtos.clear();
    for( auto it = Self->Tabs[tab].begin(), end = Self->Tabs[tab].end(); it != end; ++it )
    {
        SubTab& stab = (*it).second;
        if( &stab == &stab_default )
            continue;
        for( uint i = 0, j = (uint)stab.ItemProtos.size(); i < j; i++ )
            stab_default.ItemProtos.push_back( stab.ItemProtos[i] );
    }
    if( !Self->TabsActive[tab] )
        Self->TabsActive[tab] = &stab_default;

    // Refresh
    if( Self->IsMapperStarted )
        Self->RefreshCurProtos();
}

void FOMapper::SScriptFunc::Global_TabSetCritterPids( int tab, ScriptString* sub_tab, ScriptArray* critter_pids )
{
    if( tab < 0 || tab >= TAB_COUNT )
        SCRIPT_ERROR_R( "Wrong tab arg." );
    if( !sub_tab || !sub_tab->length() || sub_tab->c_std_str() == DEFAULT_SUB_TAB )
        return;

    // Add protos to sub tab
    if( critter_pids && critter_pids->GetSize() )
    {
        CritDataVec cr_protos;
        for( int i = 0, j = critter_pids->GetSize(); i < j; i++ )
        {
            uint16    pid = *(uint16*)critter_pids->At( i );
            CritData* cr_data = CrMngr.GetProto( pid );
            if( cr_data )
                cr_protos.push_back( cr_data );
        }

        if( cr_protos.size() )
        {
            SubTab& stab = Self->Tabs[tab][sub_tab->c_std_str()];
            stab.NpcProtos = cr_protos;
        }
    }
    // Delete sub tab
    else
    {
        auto it = Self->Tabs[tab].find( sub_tab->c_std_str() );
        if( it != Self->Tabs[tab].end() )
        {
            if( Self->TabsActive[tab] == &(*it).second )
                Self->TabsActive[tab] = NULL;
            Self->Tabs[tab].erase( it );
        }
    }

    // Recalculate whole pids
    SubTab& stab_default = Self->Tabs[tab][DEFAULT_SUB_TAB];
    stab_default.NpcProtos.clear();
    for( auto it = Self->Tabs[tab].begin(), end = Self->Tabs[tab].end(); it != end; ++it )
    {
        SubTab& stab = (*it).second;
        if( &stab == &stab_default )
            continue;
        for( uint i = 0, j = (uint)stab.NpcProtos.size(); i < j; i++ )
            stab_default.NpcProtos.push_back( stab.NpcProtos[i] );
    }
    if( !Self->TabsActive[tab] )
        Self->TabsActive[tab] = &stab_default;

    // Refresh
    if( Self->IsMapperStarted )
        Self->RefreshCurProtos();
}

void FOMapper::SScriptFunc::Global_TabDelete( int tab )
{
    if( tab < 0 || tab >= TAB_COUNT )
        SCRIPT_ERROR_R( "Wrong tab arg." );

    Self->Tabs[tab].clear();
    SubTab& stab_default = Self->Tabs[tab][DEFAULT_SUB_TAB];
    Self->TabsActive[tab] = &stab_default;
}

void FOMapper::SScriptFunc::Global_TabSelect( int tab, ScriptString* sub_tab, bool show )
{
    if( tab < 0 || tab >= INT_MODE_COUNT )
        SCRIPT_ERROR_R( "Wrong tab arg." );

    if( show )
        Self->IntSetMode( tab );

    if( tab < 0 || tab >= TAB_COUNT )
        return;

    auto it = Self->Tabs[tab].find( sub_tab && sub_tab->length() ? sub_tab->c_std_str() : DEFAULT_SUB_TAB );
    if( it != Self->Tabs[tab].end() )
        Self->TabsActive[tab] = &(*it).second;
}

void FOMapper::SScriptFunc::Global_TabSetName( int tab, ScriptString* tab_name )
{
    if( tab < 0 || tab >= INT_MODE_COUNT )
        SCRIPT_ERROR_R( "Wrong tab arg." );

    Self->TabsName[tab] = (tab_name ? tab_name->c_std_str() : "");
}
