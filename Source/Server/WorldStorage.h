#pragma once

#include <filesystem>
#include <fstream>
#include <array>
#include <atomic>
#include <cstring>
#include <mutex>
#include "FileHandle.h"

namespace WorldStorage
{
    namespace fs = std::filesystem;
    inline std::atomic<bool> locationChanged { false };
    inline std::atomic<bool> failed { false };
    inline std::recursive_mutex publication;
    // Empty for the original installation layout. Set once before worker threads start.
    inline std::string worldRoot;

    inline std::string ClientCacheMarker()
    {
        return worldRoot + "cache_fail";
    }

    inline fs::path Path( const std::string& name )
    {
        #ifdef __cpp_char8_t
        return fs::path( std::u8string( name.begin(), name.end() ) );
        #else
        return fs::u8path( name );
        #endif
    }

    inline void Error( const char* operation )
    {
        failed = true;
        WriteLog( "World storage failure: %s. Check free space, permissions and save-backups.\n", operation );
    }

    // Keep the published file intact until the entire replacement is durable.
    class PendingFile
    {
        std::string target;
        std::string temp;
        FileHandle file;
    public:
        explicit PendingFile( const char* name ) :
            target( name ), temp( target + ".pending" ), file( FileOpen( temp.c_str(), true ) ) {}
        void* Get() { return file.get(); }
        bool Commit()
        {
            if( !file )
                return false;
            #ifdef FO_WINDOWS
            if( !FlushFileBuffers( file.get() ) )
                return false;
            file.reset();
            return MoveFileExW( Path( temp ).c_str(), Path( target ).c_str(),
                                MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH ) != FALSE;
            #else
            file.reset();
            return FileRename( temp.c_str(), target.c_str() );
            #endif
        }
    };

    template<class S, class H, class D, class E, class T>
    bool WriteClient( const char* path, const S& signature, const H& hash, const D& data, const E& ext, const T& events )
    {
        std::lock_guard<std::recursive_mutex> guard( publication );
        PendingFile out( path );
        void* f = out.Get();
        const uint count = static_cast<uint>( events.size() );
        return f && FileWrite( f, &signature, sizeof(signature) ) && FileWrite( f, &hash, sizeof(hash) ) &&
               FileWrite( f, &data, sizeof(data) ) && FileWrite( f, &ext, sizeof(ext) ) &&
               FileWrite( f, &count, sizeof(count) ) &&
               (!count || FileWrite( f, &events[0], static_cast<uint>( count * sizeof(events[0]) ) )) &&
               out.Commit();
    }

    inline void Verify( const fs::path& from, const fs::path& to )
    {
        std::ifstream source( from, std::ios::binary ), copy( to, std::ios::binary );
        std::array<char, 32768> a, b;
        do
        {
            source.read( a.data(), a.size() );
            copy.read( b.data(), b.size() );
            if( source.bad() || copy.bad() || (source.fail() && !source.eof()) ||
                (copy.fail() && !copy.eof()) || source.gcount() != copy.gcount() ||
                std::memcmp( a.data(), b.data(), source.gcount() ) != 0 )
                throw std::runtime_error( "Backup comparison failed" );
        } while( !source.eof() );
    }

    inline void CopyChecked( const fs::path& from, const fs::path& to )
    {
        fs::copy_file( from, to );
        Verify( from, to );
    }

    inline bool Backup( const char* filename )
    {
        try
        {
            const auto world = Path( filename );
            const auto clients = world.parent_path() / "clients";
            const auto root = world.parent_path().parent_path() / "save-backups";
            const auto current = root / "current";
            const auto previous = root / "previous";
            const auto staging = root / "staging";
            // Reopening the same world must not evict the older generation.
            if( fs::exists( current / world.filename() ) )
            {
                Verify( world, current / world.filename() );
                return true;
            }
            fs::create_directories( root );
            fs::remove_all( staging );
            fs::create_directories( staging / "clients" );
            CopyChecked( world, staging / world.filename() );
            if( fs::exists( clients ) )
                for( const auto& entry : fs::directory_iterator( clients ) )
                    if( entry.is_regular_file() && entry.path().extension() != ".pending" )
                        CopyChecked( entry.path(), staging / "clients" / entry.path().filename() );
            if( fs::exists( current ) )
            {
                fs::remove_all( previous );
                fs::rename( current, previous );
            }
            fs::rename( staging, current );
            WriteLog( "Verified world backup <%s>.\n", filename );
            return true;
        }
        catch( const std::exception& e )
        {
            Error( e.what() );
            return false;
        }
    }
}
