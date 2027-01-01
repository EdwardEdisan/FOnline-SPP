#pragma once

#include <algorithm>
#include <regex>
#include <sha2.h>
#include "WorldStorage.h"
#include "WorldSaveHeader.h"

// Offline operations run while MainServer owns server.lock. Slots are immutable.
namespace WorldSlots
{
    namespace fs = std::filesystem;
    using WorldStorage::CopyChecked;

    inline void Require( bool ok, const char* reason )
    {
        if( !ok ) throw std::runtime_error( reason );
    }

    inline bool ValidName( const std::string& name )
    {
        static const std::regex valid( "[A-Za-z0-9][A-Za-z0-9_-]{0,47}" );
        static const std::regex device( "CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9]", std::regex::icase );
        return std::regex_match( name, valid ) && !std::regex_match( name, device );
    }

    inline void CheckPath( const fs::path& path )
    {
        const DWORD attrs = GetFileAttributesW( path.c_str() );
        Require( attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_REPARSE_POINT), "Missing or linked slot path" );
    }

    inline void CheckTree( const fs::path& root )
    {
        CheckPath( root );
        for( const auto& entry : fs::recursive_directory_iterator( root ) )
            CheckPath( entry.path() );
    }

    inline bool IsWorld( const fs::path& path )
    {
        static const std::wregex pattern( L"world[0-9]{4}\\.fo", std::regex::icase );
        return std::regex_match( path.filename().wstring(), pattern );
    }

    inline fs::path WorldFile( const fs::path& dir, bool single )
    {
        fs::path result;
        for( const auto& entry : fs::directory_iterator( dir ) )
        {
            const auto& path = entry.path();
            Require( path.extension() != ".pending" && path.filename() != "publishing", "Incomplete publication" );
            if( !IsWorld( path ) ) continue;
            Require( !single || result.empty(), "Multiple world files" );
            if( result.empty() || path > result ) result = path;
        }
        Require( !result.empty() && HasWorldSaveHeader( result ), "Missing or invalid world data" );
        return result;
    }

    inline std::vector<fs::path> Clients( const fs::path& dir )
    {
        std::vector<fs::path> files;
        for( const auto& entry : fs::directory_iterator( dir / "clients" ) )
        {
            Require( entry.is_regular_file() && entry.path().extension() != ".pending", "Incomplete client data" );
            files.push_back( entry.path().filename() );
        }
        std::sort( files.begin(), files.end() );
        return files;
    }

    inline void CopyGeneration( const fs::path& from, const fs::path& to )
    {
        const auto world = WorldFile( from, true );
        fs::create_directory( to );
        fs::create_directory( to / "clients" );
        CopyChecked( world, to / world.filename() );
        for( const auto& name : Clients( from ) )
            CopyChecked( from / "clients" / name, to / "clients" / name );
    }

    // Client saves start with a signature, password hash and character ID.
    // A slot contains zeroes in the password field. Only live accounts supply it.
    inline void SetCredentials( const fs::path& dir, const fs::path& live = {} )
    {
        BINARY_SIGNATURE( signature, BINARY_TYPE_CLIENTSAVE, CLIENT_SAVE_LAST );
        for( const auto& name : Clients( dir ) )
        {
            if( _wcsicmp( name.extension().c_str(), L".client" ) ) continue;
            std::fstream target( dir / "clients" / name, std::ios::binary | std::ios::in | std::ios::out );
            std::array<char, PASS_HASH_SIZE> password {};
            uint8 header[sizeof(signature)] {};
            uint id = 0;
            target.read( reinterpret_cast<char*>( header ), sizeof(header) );
            target.seekg( PASS_HASH_SIZE, std::ios::cur );
            target.read( reinterpret_cast<char*>( &id ), sizeof(id) );
            Require( target && BINARY_SIGNATURE_VALID( signature, header ) && id, "Invalid client header" );
            if( !live.empty() )
            {
                std::ifstream source( live / "clients" / name, std::ios::binary );
                uint currentId = 0;
                source.seekg( sizeof(header) );
                source.read( password.data(), password.size() );
                source.read( reinterpret_cast<char*>( &currentId ), sizeof(currentId) );
                Require( source && currentId == id, "Character identity changed" );
            }
            target.seekp( sizeof(header) );
            target.write( password.data(), password.size() );
            target.close();
            Require( !target.fail(), "Cannot update client credentials" );
        }
    }

    // Hash the exact file set. Lengths separate variable-sized names and contents.
    using Digest = std::array<unsigned char, SHA256_DIGEST_SIZE>;
    inline Digest Fingerprint( const fs::path& dir, const std::string& id, const std::string& slot )
    {
        sha256_ctx hash;
        sha256_init( &hash );
        auto field = [&]( const std::wstring& value ) {
            const auto bytes = static_cast<unsigned>( (value.size() + 1) * sizeof(wchar_t) );
            sha256_update( &hash, reinterpret_cast<const unsigned char*>( value.c_str() ), bytes );
        };
        field( fs::path( id ).wstring() );
        field( fs::path( slot ).wstring() );
        auto file = [&]( const fs::path& path ) {
            field( path.filename().wstring() );
            const uint64 size = fs::file_size( path );
            sha256_update( &hash, reinterpret_cast<const unsigned char*>( &size ), sizeof(size) );
            std::ifstream input( path, std::ios::binary );
            std::array<unsigned char, 65536> buffer;
            uint64 read = 0;
            while( input )
            {
                input.read( reinterpret_cast<char*>( buffer.data() ), buffer.size() );
                const unsigned n = static_cast<unsigned>( input.gcount() );
                if( n ) sha256_update( &hash, buffer.data(), n );
                read += n;
            }
            Require( input.eof() && !input.bad() && read == size, "Incomplete slot read" );
        };
        file( WorldFile( dir, true ) );
        for( const auto& name : Clients( dir ) ) file( dir / "clients" / name );
        Digest result {};
        sha256_final( &hash, result.data() );
        return result;
    }

    inline void VerifySlot( const fs::path& slot, const std::string& id, const std::string& name )
    {
        CheckTree( slot );
        const auto digest = Fingerprint( slot / "data", id, name );
        std::ifstream file( slot / "sha256", std::ios::binary );
        Digest stored {};
        file.read( reinterpret_cast<char*>( stored.data() ), stored.size() );
        Require( file && file.peek() == EOF && stored == digest, "Slot checksum mismatch" );
    }

    inline fs::path ArchiveName( const fs::path& root )
    {
        for( unsigned i = 1; i <= 100000; ++i )
        {
            auto path = root / ("save-recovery-slot-" + std::to_string( i ));
            if( !fs::exists( path ) ) return path;
        }
        throw std::runtime_error( "No recovery name available" );
    }

    // The only point where save can be absent is between two same-volume renames.
    inline void Recover( const fs::path& root )
    {
        const auto transaction = root / ".slot-restore";
        if( !fs::exists( transaction ) ) return;
        CheckTree( transaction );
        if( !fs::exists( root / "save" ) )
        {
            if( fs::exists( transaction / "previous-backups" ) )
            {
                if( fs::exists( root / "save-backups" ) )
                    fs::rename( root / "save-backups", transaction / "new-backups" );
                fs::rename( transaction / "previous-backups", root / "save-backups" );
            }
            fs::rename( transaction / "previous", root / "save" );
        }
        fs::rename( transaction, ArchiveName( root ) );
    }

    // Only generations explicitly marked at creation participate in rotation.
    inline void Rotate( const std::string& id, const std::string& newest, unsigned keep )
    {
        if( !keep ) return;
        const auto slots = fs::path( "Worlds" ) / id / "slots";
        const std::regex pattern( newest.substr( 0, newest.find( '-' ) ) + "-[0-9]{8}-[0-9]{6}-[0-9]{3}" );
        std::vector<std::string> older;
        for( const auto& entry : fs::directory_iterator( slots ) )
        {
            const auto name = entry.path().filename().string();
            if( name < newest && std::regex_match( name, pattern ) && fs::is_regular_file( entry.path() / "managed" ) )
                older.push_back( name );
        }
        std::sort( older.rbegin(), older.rend() );
        unsigned valid = 1;
        for( const auto& name : older )
        {
            const auto path = slots / name;
            try
            {
                VerifySlot( path, id, name );
                if( ++valid <= keep ) continue;
                const auto retired = slots / (".retired-" + name);
                fs::rename( path, retired );
                fs::remove_all( retired );
            }
            catch( const std::exception& e ) { WriteLog( "Slot rotation skipped <%s>: %s\n", name.c_str(), e.what() ); }
        }
    }

    inline void ArchiveManual( const std::string& id, const std::string& name )
    {
        Require( ValidName( name ), "Invalid slot name" );
        const auto root = fs::path( "Worlds" ) / id;
        const auto slot = root / "slots" / name;
        CheckPath( "Worlds" );
        CheckPath( root );
        CheckPath( root / "slots" );
        Require( !fs::exists( root / "hosted" ) && !fs::exists( slot / "managed" ), "Protected slot" );
        static const std::regex generated( "(Quick|Auto)-[0-9]{8}-[0-9]{6}-[0-9]{3}", std::regex::icase );
        Require( !std::regex_match( name, generated ), "Protected slot" );
        VerifySlot( slot, id, name );
        auto archive = root / "slot-archive";
        fs::create_directory( archive );
        CheckPath( archive );
        auto dest = archive / name;
        for( unsigned n = 1; fs::exists( dest ); ++n )
            dest = archive / (name + "-" + std::to_string( n ));
        fs::rename( slot, dest );
    }

    inline void Run( const std::string& id, const std::string& operation, const std::string& name,
                     bool managed = false, const std::string& title = {}, const std::string& replace = {} )
    {
        const auto root = fs::path( "Worlds" ) / id;
        const auto live = root / "save";
        const auto slots = root / "slots";
        CheckPath( "Worlds" );
        CheckPath( root );
        if( fs::exists( slots ) ) CheckPath( slots );
        if( operation == "ListSlots" )
        {
            if( fs::exists( slots ) )
                for( const auto& entry : fs::directory_iterator( slots ) )
                    if( entry.is_directory() && ValidName( entry.path().filename().string() ) )
                        printf( "%s\n", entry.path().filename().string().c_str() );
            return;
        }
        Require( ValidName( name ), "Invalid slot name" );
        const auto slot = slots / name;
        if( operation == "VerifySlot" ) return VerifySlot( slot, id, name );

        CheckTree( live );
        const auto current = root / "save-backups" / "current";
        CheckPath( root / "save-backups" );
        CheckTree( current );
        const auto world = WorldFile( live, false );
        const auto backup = WorldFile( current, true );
        Require( world.filename() == backup.filename(), "Latest world is not backed up" );
        WorldStorage::Verify( world, backup );
        const auto roster = Clients( live );
        Require( roster == Clients( current ), "Client file list differs from backup" );
        for( const auto& file : roster )
            if( !_wcsicmp( file.extension().c_str(), L".client" ) )
                WorldStorage::Verify( live / "clients" / file, current / "clients" / file );

        if( operation == "SaveSlot" )
        {
            Require( !fs::exists( slot ), "Slot already exists" );
            fs::create_directory( slots );
            auto stage = slots / (".new-" + name);
            for( unsigned i = 1; fs::exists( stage ); ++i )
                stage = slots / (".new-" + name + "-" + std::to_string( i ));
            Require( fs::create_directory( stage ), "Slot staging directory exists" );
            try
            {
                CopyGeneration( current, stage / "data" );
                SetCredentials( stage / "data" );
                const auto digest = Fingerprint( stage / "data", id, name );
                WorldStorage::PendingFile out( (stage / "sha256").string().c_str() );
                Require( out.Get() && FileWrite( out.Get(), digest.data(), sizeof(digest) ) && out.Commit(), "Cannot write slot checksum" );
                if( managed )
                {
                    std::ofstream marker( stage / "managed" );
                    Require( marker.good(), "Cannot mark rotating slot" );
                }
                if( !title.empty() )
                {
                    Require( title.size() <= 128 && title.find_first_of( "\r\n\t" ) == std::string::npos &&
                             MultiByteToWideChar( CP_UTF8, MB_ERR_INVALID_CHARS, title.data(), (int)title.size(), nullptr, 0 ),
                             "Invalid slot title" );
                    WorldStorage::PendingFile label( (stage / "title.txt").string().c_str() );
                    Require( label.Get() && FileWrite( label.Get(), title.data(), (uint)title.size() ) && label.Commit(),
                             "Cannot save slot title" );
                }
                VerifySlot( stage, id, name );
                Require( _stricmp( replace.c_str(), name.c_str() ) != 0, "Invalid replacement" );
                fs::rename( stage, slot );
                if( !replace.empty() )
                {
                    try { ArchiveManual( id, replace ); }
                    catch( ... )
                    {
                        fs::rename( slot, stage );
                        throw;
                    }
                }
            }
            catch( ... )
            {
                fs::remove_all( stage );
                throw;
            }
            return;
        }

        Require( operation == "LoadSlot" && !fs::exists( root / "hosted" ), "Shared rollback is disabled" );
        VerifySlot( slot, id, name );
        const auto data = slot / "data";
        Require( roster == Clients( data ), "Roster changes require a separate restore policy" );
        const auto transaction = root / ".slot-restore";
        const auto next = transaction / "incoming";
        Require( fs::create_directory( transaction ), "Restore already pending" );
        try
        {
            CopyGeneration( data, next );
            // Continue ranks the live generation by publication time, not the age of the slot.
            fs::last_write_time( WorldFile( next, true ), fs::file_time_type::clock::now() );
            SetCredentials( next, live );
            for( const auto& entry : fs::directory_iterator( live ) )
            {
                const auto filename = entry.path().filename();
                if( filename != "clients" && !IsWorld( filename ) )
                    fs::copy( entry.path(), next / filename, fs::copy_options::recursive );
            }
            fs::create_directory( transaction / "new-backups" );
            CopyGeneration( next, transaction / "new-backups" / "current" );
            fs::rename( live, transaction / "previous" );
            fs::rename( root / "save-backups", transaction / "previous-backups" );
            fs::rename( transaction / "new-backups", root / "save-backups" );
            // Publishing the live directory commits both generations.
            fs::rename( next, live );
        }
        catch( ... )
        {
            Recover( root );
            throw;
        }
        Recover( root );
    }
}
