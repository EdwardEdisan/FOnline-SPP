#include "Core.h"
#include "App.h"
#include "DataFile/Dat.h"
#include <cstdio>
#include <cstring>
#include <type_traits>
#include <utility>

static_assert( !std::is_copy_constructible_v<FileHandle> );
static_assert( sizeof(FileHandle) == sizeof(void*) );

// The standalone test links Shared without the engine's global logger.
static void IgnoreLog( const char*, const char*, ... ) {}
AppData::AppData() : Type( APP_TYPE_UNKNOWN ), Render( APP_RENDER_NONE ), OS( APP_OS_WINDOWS ),
    Bits( 64 ), WriteLog( nullptr ), WriteLogF( IgnoreLog ), WriteLogX( nullptr ) {}
AppData App;

int main()
{
    const auto path = "file-handle-" + std::to_string( GetCurrentProcessId() ) + ".tmp";
    if( FileHandle( FileOpen( path.c_str(), false ) ) )
        return 1;
    {
        FileHandle output( FileOpen( path.c_str(), true ) );
        if( !output || !FileWrite( output.get(), "abc", 3 ) )
            return 2;
    }
    DataFileDat archive;
    for( int i = 0; i < 32; ++i )
    {
        if( archive.Init( path.c_str() ) )
            return 3;
        FileHandle append( FileOpenForAppend( path.c_str() ) );
        if( !append )
            return 4;
    }
    {
        FileHandle input( FileOpen( path.c_str(), false ) );
        FileHandle owner( std::move( input ) );
        char buf[4] = {};
        uint count = 0;
        if( input || !owner || FileRead( owner.get(), buf, sizeof(buf), &count ) ||
            count != 3 || std::string( buf, 3 ) != "abc" )
            return 5;
    }
    // DAT 2.0 with one uncompressed four-byte entry named "x".
    const uint8 fixture[] = {
        'd','a','t','a', 1,0,0,0, 1,0,0,0,'x', 0,
        4,0,0,0, 4,0,0,0, 0,0,0,0, 22,0,0,0, 34,0,0,0
    };
    {
        FileHandle output( FileOpen( path.c_str(), true ) );
        if( !output || !FileWrite( output.get(), fixture, sizeof(fixture) ) )
            return 6;
    }
    for( int i = 0; i < 2; ++i )
    {
        if( !archive.Init( path.c_str() ) )
            return 7;
        uint size = 0;
        std::unique_ptr<uint8[]> data( archive.OpenFile( "x", size ) );
        if( !data || size != 4 || std::memcmp( data.get(), fixture, size ) != 0 )
            return 8;
    }
    if( archive.Init( (path + ".missing").c_str() ) || std::remove( path.c_str() ) != 0 )
        return 9;
    std::puts( "File handles: open, short read, failed DAT initialization and DAT round trip passed" );
    return 0;
}
