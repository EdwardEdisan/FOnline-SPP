#include "Core.h"

#include "FileSystem.h"
#include "GameOptions.h"
#include "GraphicLoader.h"
#include "Mapper.h"
#include "Text.h"

using namespace std;

void FOMapper::RefreshTiles( int tab )
{
    const char* formats[] =
    {
        "frm", "fofrm", "bmp", "dds", "dib", "hdr", "jpg",
        "jpeg", "pfm", "png", "tga", "spr", "til", "zar", "art"
    };
    size_t      formats_count = sizeof(formats) / sizeof(formats[0]);

    // Clear old tile names
    for( auto it = Tabs[tab].begin(); it != Tabs[tab].end();)
    {
        SubTab& stab = (*it).second;
        if( stab.TileNames.size() )
        {
            if( TabsActive[tab] == &stab )
                TabsActive[tab] = NULL;
            Tabs[tab].erase( it++ );
        }
        else
            ++it;
    }

    // Find names
    TileTab& ttab = TabsTiles[tab];
    if( ttab.TileDirs.empty() )
        return;

    Tabs[tab].clear();
    Tabs[tab][DEFAULT_SUB_TAB].Index = 0;     // Add default

    StrUIntMap PathIndex;

    for( uint t = 0, tt = (uint)ttab.TileDirs.size(); t < tt; t++ )
    {
        string& path = ttab.TileDirs[t];
        bool    include_subdirs = ttab.TileSubDirs[t];

        StrVec  tiles;
        FileManager::GetFolderFileNames( path.c_str(), include_subdirs, NULL, tiles );
        FileManager::GetDatsFileNames( path.c_str(), include_subdirs, NULL, tiles );

        struct StrComparator_
        {
            static bool StrComparator( const string& left, const string& right )
            {
                for( auto lit = left.begin(), rit = right.begin(); lit != left.end() && rit != right.end(); ++lit, ++rit )
                {
                    int lc = tolower( *lit );
                    int rc = tolower( *rit );
                    if( lc < rc ) return true;
                    else if( lc > rc ) return false;
                }
                return left.size() < right.size();
            }
        };
        std::sort( tiles.begin(), tiles.end(), StrComparator_::StrComparator );

        for( auto it = tiles.begin(), end = tiles.end(); it != end; ++it )
        {
            const string& fname = *it;
            const char*   ext = FileManager::GetExtension( fname.c_str() );
            if( !ext )
                continue;

            // Check format availability
            bool format_aviable = false;
            for( uint i = 0; i < formats_count; i++ )
            {
                if( Str::CompareCase( formats[i], ext ) )
                {
                    format_aviable = true;
                    break;
                }
            }
            if( !format_aviable )
                format_aviable = GraphicLoader::IsExtensionSupported( ext );

            if( format_aviable )
            {
                // Make primary collection name
                char path_[MAX_FOPATH];
                FileManager::ExtractPath( fname.c_str(), path_ );
                if( !path_[0] )
                    Str::Copy( path_, "root" );
                uint path_index = PathIndex[path_];
                if( !path_index )
                {
                    path_index = (uint)PathIndex.size();
                    PathIndex[path_] = path_index;
                }
                string collection_name = Str::FormatBuf( "%03d - %s", path_index, path_ );

                // Make secondary collection name
                string collection_name_ex;
                if( GameOpt.SplitTilesCollection )
                {
                    size_t pos = fname.find_last_of( '\\' );
                    if( pos == string::npos )
                        pos = 0;
                    else
                        pos++;
                    for( uint i = (uint)pos, j = (uint)fname.size(); i < j; i++ )
                    {
                        if( fname[i] >= '0' && fname[i] <= '9' )
                        {
                            if( i - pos )
                            {
                                collection_name_ex += collection_name;
                                collection_name_ex += fname.substr( pos, i - pos );
                            }
                            break;
                        }
                    }
                    if( !collection_name_ex.length() )
                    {
                        collection_name_ex += collection_name;
                        collection_name_ex += "<other>";
                    }
                }

                // Write tile
                uint hash = Str::GetHash( fname.c_str() );
                Tabs[tab][DEFAULT_SUB_TAB].TileHashes.push_back( hash );
                Tabs[tab][DEFAULT_SUB_TAB].TileNames.push_back( fname );
                Tabs[tab][collection_name].TileHashes.push_back( hash );
                Tabs[tab][collection_name].TileNames.push_back( fname );
                Tabs[tab][collection_name_ex].TileHashes.push_back( hash );
                Tabs[tab][collection_name_ex].TileNames.push_back( fname );
            }
        }
    }

    // Set default active tab
    TabsActive[tab] = &(*Tabs[tab].begin() ).second;
}

uint FOMapper::GetTabIndex()
{
    if( IntMode < TAB_COUNT )
        return TabsActive[IntMode]->Index;
    return TabIndex[IntMode];
}

void FOMapper::SetTabIndex( uint index )
{
    if( IntMode < TAB_COUNT )
        TabsActive[IntMode]->Index = index;
    TabIndex[IntMode] = index;
}

void FOMapper::RefreshCurProtos()
{
    // Select protos and scroll
    CurItemProtos = NULL;
    CurProtoScroll = NULL;
    CurTileHashes = NULL;
    CurTileNames = NULL;
    CurNpcProtos = NULL;
    InContObject = NULL;

    if( IntMode >= 0 && IntMode < TAB_COUNT )
    {
        SubTab* stab = TabsActive[IntMode];
        if( stab->TileNames.size() )
        {
            CurTileNames = &stab->TileNames;
            CurTileHashes = &stab->TileHashes;
        }
        else if( stab->NpcProtos.size() )
        {
            CurNpcProtos = &stab->NpcProtos;
        }
        else
        {
            CurItemProtos = &stab->ItemProtos;
        }
        CurProtoScroll = &stab->Scroll;
    }

    if( IntMode == INT_MODE_INCONT )
        InContScroll = 0;

    // Update fast pids
    HexMngr.ClearFastPids();
    ProtoItemVec& fast_pids = TabsActive[INT_MODE_FAST]->ItemProtos;
    for( uint i = 0, j = (uint)fast_pids.size(); i < j; i++ )
        HexMngr.AddFastPid( fast_pids[i].ProtoId );

    // Update ignore pids
    HexMngr.ClearIgnorePids();
    ProtoItemVec& ignore_pids = TabsActive[INT_MODE_IGNORE]->ItemProtos;
    for( uint i = 0, j = (uint)ignore_pids.size(); i < j; i++ )
        HexMngr.AddIgnorePid( ignore_pids[i].ProtoId );

    // Refresh map
    if( HexMngr.IsMapLoaded() )
        HexMngr.RefreshMap();
}

void FOMapper::IntSetMode( int mode )
{
    if( SubTabsActive && mode == SubTabsActiveTab )
    {
        SubTabsActive = false;
        return;
    }

    if( !SubTabsActive && mode == IntMode && mode >= 0 && mode < TAB_COUNT )
    {
        // Show sub tabs screen
        SubTabsActive = true;
        SubTabsActiveTab = mode;

        // Calculate position
        if( mode <= INT_MODE_CUSTOM9 )
            SubTabsX = IntBCust[mode - INT_MODE_CUSTOM0].CX(), SubTabsY = IntBCust[mode - INT_MODE_CUSTOM0].T;
        else if( mode == INT_MODE_ITEM )
            SubTabsX = IntBItem.CX(), SubTabsY = IntBItem.T;
        else if( mode == INT_MODE_TILE )
            SubTabsX = IntBTile.CX(), SubTabsY = IntBTile.T;
        else if( mode == INT_MODE_CRIT )
            SubTabsX = IntBCrit.CX(), SubTabsY = IntBCrit.T;
        else if( mode == INT_MODE_FAST )
            SubTabsX = IntBFast.CX(), SubTabsY = IntBFast.T;
        else if( mode == INT_MODE_IGNORE )
            SubTabsX = IntBIgnore.CX(), SubTabsY = IntBIgnore.T;
        else
            SubTabsX = SubTabsY = 0;
        SubTabsX += IntX - SubTabsRect.W() / 2;
        SubTabsY += IntY - SubTabsRect.H();
        if( SubTabsX < 0 )
            SubTabsX = 0;
        if( SubTabsX + SubTabsRect.W() > MODE_WIDTH )
            SubTabsX -= SubTabsX + SubTabsRect.W() - MODE_WIDTH;
        if( SubTabsY < 0 )
            SubTabsY = 0;
        if( SubTabsY + SubTabsRect.H() > MODE_HEIGHT )
            SubTabsY -= SubTabsY + SubTabsRect.H() - MODE_HEIGHT;

        return;
    }

    IntMode = mode;
    IntHold = INT_NONE;

    RefreshCurProtos();

    if( SubTabsActive )
    {
        // Reinit sub tabs
        SubTabsActive = false;
        IntSetMode( IntMode );
    }
}
