#pragma once

#include "FileManager.h"
#include "Text.h"
#include <deque>
#include <optional>
#include <string>
#include <utility>

// Keep the last small SPR independently of the FIFO of large critter files.
class SpriteFileCache
{
    friend struct GraphicsResourcesX64;
    struct Entry
    {
        std::string name;
        int pathType;
        FileManager file;

        bool Matches( const char* key, int path ) const
        {
            return pathType == path && Str::CompareCase( name.c_str(), key );
        }
    };

    std::deque<Entry> large;
    std::optional<Entry> small;

    FileManager* Find( const char* name, int path )
    {
        for( auto& entry : large )
            if( entry.Matches( name, path ) )
                return &entry.file;
        return small && small->Matches( name, path ) ? &small->file : nullptr;
    }

    FileManager& Store( const char* name, int path, FileManager&& file )
    {
        if( file.GetFsize() <= 1'000'000 )
            return small.emplace( Entry{ name, path, std::move( file ) } ).file;

        large.push_back( Entry{ name, path, std::move( file ) } );
        if( large.size() > 10 )
            large.pop_front();
        return large.back().file;
    }

public:
    FileManager* Open( const char* name, int path )
    {
        auto* cached = Find( name, path );
        if( !cached )
        {
            FileManager file;
            if( !file.LoadFile( name, path ) )
                return nullptr;
            cached = &Store( name, path, std::move( file ) );
        }
        cached->SetCurPos( 0 );
        return cached;
    }

    void Clear()
    {
        small.reset();
        large.clear();
    }
};
