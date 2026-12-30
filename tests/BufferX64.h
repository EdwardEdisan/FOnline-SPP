#pragma once
#include "BufferManager.h"
#include "TurnClock.h"
#include "FileManager.h"
#include "FileHandle.h"
#include "NetProtocol.h"
#include "App.h"
#include "Script.h"
#include <chrono>
#include <thread>
#include <cstring>
#include <string>
#include <type_traits>
#include <utility>

static bool CheckBufferOwnershipX64()
{
    static_assert( !std::is_copy_constructible_v<FileManager> );
    static_assert( std::is_nothrow_move_constructible_v<FileManager> );
    const uint8 input[] = { 'a', 0, 'b', 'c' };
    FileManager source;
    if( !source.LoadStream( input, sizeof(input) ) )
        return false;
    char field[4]{};
    source.GetStr( field );
    if( std::strcmp( field, "a" ) || source.GetCurPos() != 2 )
        return false;
    const std::string payload( 8192, 'x' );
    const std::string expected = "prefix:" + payload + ":42";
    source.SetStr( "prefix:%s:%u", payload.c_str(), 42u );
    auto* read = source.GetBuf();
    auto* write = source.GetOutBuf();
    FileManager moved( std::move( source ) );
    FileManager cache;
    cache.SetUChar( 7 );
    cache.LoadStream( input, sizeof(input) );
    cache = std::move( moved );
    if( source.IsLoaded() || moved.IsLoaded() || source.GetOutBufLen() || moved.GetOutBufLen() ||
        cache.GetBuf() != read || cache.GetOutBuf() != write || cache.GetCurPos() != 2 ||
        cache.GetOutBufLen() != expected.size() || std::memcmp( write, expected.data(), expected.size() ) )
        return false;
    cache.GetStr( field );
    if( std::strcmp( field, "bc" ) || cache.GetCurPos() != sizeof(input) )
        return false;
    cache.SwitchToRead();
    std::unique_ptr<uint8[]> released( cache.ReleaseBuffer() );
    if( released.get() != write || cache.IsLoaded() || cache.GetFsize() || cache.GetOutBufLen() )
        return false;
    source.SetUChar( 9 );
    source.SwitchToRead();
    if( source.GetUChar() != 9 )
        return false;

    const std::string lines = std::string( 4096, '\n' ) + "#skip\r\nabc;comment\nxyz";
    if( !moved.LoadStream( reinterpret_cast<const uint8*>( lines.data() ), static_cast<uint>( lines.size() ) ) ||
        !moved.GetLine( field, sizeof(field) ) || std::strcmp( field, "abc" ) ||
        !moved.GetLine( field, sizeof(field) ) || std::strcmp( field, "xyz" ) ||
        moved.GetLine( field, sizeof(field) ) )
        return false;
    BufferManager packet( 1 );
    packet.Push( reinterpret_cast<char*>( released.get() ), static_cast<uint>( expected.size() ) );
    BufferManager copy = packet;
    packet.Reset();
    return !copy.IsError() && copy.GetEndPos() == expected.size() && packet.IsEmpty() &&
           std::memcmp( copy.GetData(), expected.data(), expected.size() ) == 0;
}

// Run only in the isolated --CheckBuffers process, before loading a world.
static bool CheckWorldCachesX64()
{
    constexpr uint id = 123;
    FOServer::HolodiskInfo.try_emplace( id, true, "Original", "Contents" );
    FOServer::HolodiskInfo.try_emplace( id, false, "Duplicate", "" );
    const auto* record = FOServer::GetHoloInfo( id );
    const bool preserved = record && record->CanRewrite && record->Title == "Original" &&
                           record->Text == "Contents" && FOServer::HolodiskInfo.size() == 1;
    FOServer::ClearWorldCaches();
    return preserved && !FOServer::GetHoloInfo( id );
}

// A valid header reaches LoadGameInfoFile, where the missing payload fails.
// Windows refuses deletion if LoadWorld retained its read handle.
static bool CheckFailedWorldLoadX64()
{
    BINARY_SIGNATURE( signature, BINARY_TYPE_WORLDSAVE, WORLD_SAVE_LAST );
    const auto path = "world-load-" + std::to_string( GetCurrentProcessId() ) + ".tmp";
    HANDLE raw = CreateFileA( path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr );
    if( raw == INVALID_HANDLE_VALUE )
        return false;
    FileHandle output( raw );
    const bool written = FileWrite( output.get(), signature, sizeof(signature) );
    output.reset();
    const bool rejected = written && !FOServer::LoadWorld( path.c_str() );
    return FileDelete( path.c_str() ) && rejected;
}

// Exercise the actual server operators without opening sockets or starting a game.
static bool CheckScriptShutdownX64()
{
    using namespace std::chrono;
    for( uint interval : { 60000u, 1u, 0u } )
    {
        Script::Profiler::SetData( interval, 0, true );
        if( !Script::Init( false, APP_TYPE_SERVER ) )
            return false;
        std::this_thread::sleep_for( milliseconds( 20 ) );
        const auto start = steady_clock::now();
        Script::Finish();
        Script::Finish();
        if( Script::GetEngine() || steady_clock::now() - start > seconds( 5 ) )
            return false;
    }
    return true;
}

static bool CheckTurnClockX64()
{
    const unsigned start = 0xFFFFFF00u;
    const TurnClock timed { start, TurnClock::PlayerDuration( false, 3 ) };
    const TurnClock rejoined { 900, timed.Remaining( start + 1200 ) };
    const TurnClock solo { start, TurnClock::PlayerDuration( true, 3 ) };
    const TurnClock hosted { start, TurnClock::PlayerDuration( false, 0 ) };
    const TurnClock longest { start, TurnClock::PlayerDuration( false, 4294967 ) };
    return timed.Remaining( start + 2999 ) == 1 && !timed.Remaining( start + 3000 ) &&
           rejoined.duration == 1800 && !rejoined.Remaining( 2700 ) &&
           solo.Remaining( start + 32000 ) == TurnClock::Unlimited &&
           hosted.Remaining( start + 32000 ) == TurnClock::Unlimited &&
           longest.Remaining( start + 30000 ) == 4294937000u && !TurnClock{}.Remaining( start );
}

static bool CheckBuffersX64()
{
    if( !CheckTurnClockX64() || !CheckScriptShutdownX64() )
        return false;
    if( !CheckBufferOwnershipX64() || !CheckWorldCachesX64() || !CheckFailedWorldLoadX64() )
        return false;
    #if !defined (USE_LIBEVENT)
    auto input = std::make_unique<Client::NetIOArg>( nullptr, WSAOP_RECV );
    auto output = std::make_unique<Client::NetIOArg>( nullptr, WSAOP_FREE );
    char* original = input->Buffer.buf;
    std::swap( input, output );
    if( output->Buffer.buf != original || original != output->Storage ||
        output->Buffer.len != WSA_BUF_SIZE || output->Operation != WSAOP_RECV ||
        input->Buffer.buf == original || input->Operation != WSAOP_FREE )
        return false;
    #endif

    BufferManager source( 1 );
    source << 11u << 22u;
    uint value = 0;
    source >> value;
    BufferManager copy( source );
    BufferManager assigned;
    assigned = source;
    assigned = assigned;
    if( copy.GetData() == source.GetData() || assigned.GetData() == source.GetData() )
        return false;
    source.Reset();
    source << 33u << 44u;
    copy >> value;
    if( value != 22u || copy.IsError() )
        return false;
    assigned >> value;
    if( value != 22u || assigned.IsError() )
        return false;

    FileManager file;
    const uint8 first = 42;
    file.SetUChar( 0 );
    if( !file.LoadStream( &first, 1 ) )
        return false;
    file.SwitchToWrite();
    file.SetLEUInt( 0x12345678u );
    file.SetBEUInt( 0x87654321u );
    if( file.GetOutBufLen() != 9 || !file.LoadStream( &first, 1 ) )
        return false;
    file.SwitchToRead();
    if( file.GetUChar() != first || file.GetLEUInt() != 0x12345678u || file.GetBEUInt() != 0x87654321u )
        return false;
    if( !FileManager::SetPathType( PATH_CACHE, "temporary-cache-directory" ) ||
        !FileManager::SetPathType( PATH_CACHE, "cache" ) ||
        std::strcmp( FileManager::GetPath( PATH_CACHE ), "cache" DIR_SLASH_S ) != 0 )
        return false;

    constexpr unsigned char expected[] = {
        0x34, 0x12, 0x78, 0x56, 0x34, 0x12, 0xfe, 0xff, 0xfd, 0xff, 0xff, 0xff, 1
    };
    for( uint offset = 0; offset < 8; ++offset )
    {
        BufferManager buf( 0 );
        char padding[8] = {};
        buf.Push( padding, offset );
        buf << uint16( 0x1234 ) << 0x12345678u << short( -2 ) << -3 << true;
        if( buf.IsError() || buf.GetEndPos() != offset + sizeof(expected) ||
            std::memcmp( buf.GetData() + offset, expected, sizeof(expected) ) != 0 )
            return false;
        buf.Pop( padding, offset );
        uint16 a = 0;
        uint b = 0;
        short c = 0;
        int d = 0;
        bool e = false;
        buf >> a >> b >> c >> d >> e;
        if( buf.IsError() || !buf.IsEmpty() || a != 0x1234 || b != 0x12345678u || c != -2 || d != -3 || !e )
            return false;

        char src[16] = {}, dest[16] = {}, mask[16] = {};
        for( uint i = 0; i < 8; ++i )
        {
            src[offset + i] = static_cast<char>( 32 + i );
            mask[offset + i] = 15;
        }
        buf.Push( src + offset, mask + offset, 8 );
        buf.Pop( dest + offset, 8 );
        for( int i = 0; i < 8; ++i )
            if( dest[offset + i] != i )
                return false;
        buf << 0x11223344u;
        buf.Push( src + offset, 8 );
        buf.Cut( 4 );
        buf.Pop( dest + offset, 8 );
        if( std::memcmp( src + offset, dest + offset, 8 ) != 0 )
            return false;
        if( buf.IsError() || !buf.IsEmpty() || buf.IsHaveSize( UINT_MAX ) )
            return false;
    }

    BufferManager packet;
    packet << uint8( 0 ) << uint( NETMSG_SEND_TEXT ) << 12u;
    packet.MoveReadPos( 1 );
    if( packet.NeedProcess() )
        return false;
    packet << 1u;
    if( !packet.NeedProcess() )
        return false;
    uint msg = 0;
    packet >> msg;
    packet.SkipMsg( msg );
    if( !packet.IsEmpty() || packet.IsError() )
        return false;

    BufferManager limit;
    limit << 1u;
    return !limit.GrowBuf( UINT_MAX ) && limit.IsError() && limit.GetEndPos() == sizeof(uint);
}
