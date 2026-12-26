#include "Core.h"
#include "App.h"

#include <png.h> // Global_LoadImage

#include "Critter.h"
#include "FileSystem.h"
#include "Map.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "Text.h"

using namespace std;

extern "C" int ReadServerPng( png_structp png, png_infop info, const unsigned char* data, size_t size );

struct ServerImage
{
    UInt8Vec Data;
    uint     Width;
    uint     Height;
    uint     Depth;
};
vector<ServerImage*> ServerImages;
bool FOServer::SScriptFunc::Global_LoadImage( uint index, ScriptString* image_name, uint image_depth, int path_type [[maybe_unused]] )
{
    // Delete old
    if( index >= ServerImages.size() )
        ServerImages.resize( index + 1 );
    if( ServerImages[index] )
    {
        MEMORY_PROCESS( MEMORY_IMAGE, -(int)ServerImages[index]->Data.capacity() );
        delete ServerImages[index];
        ServerImages[index] = NULL;
    }
    if( !image_name || !image_name->length() )
        return true;

    // Check depth
    if( image_depth < 1 || image_depth > 4 )
        SCRIPT_ERROR_R0( "Wrong image depth arg." );

    // Check extension
    const char* ext = FileManager::GetExtension( image_name->c_str() );
    if( !ext || !Str::CompareCase( ext, "png" ) )
        SCRIPT_ERROR_R0( "Wrong extension. Allowed only PNG." );

    // Load file to memory
    FileManager fm;
    if( !fm.LoadFile( image_name->c_str(), PATH_SERVER_MAPS ) )
        SCRIPT_ERROR_R0( "File not found." );

    // Load PNG from memory
    struct PngReader
    {
        png_structp png = png_create_read_struct( PNG_LIBPNG_VER_STRING, NULL, NULL, NULL );
        png_infop info = png ? png_create_info_struct( png ) : NULL;
        ~PngReader() { png_destroy_read_struct( &png, &info, NULL ); }
    } reader;
    if( !reader.info )
        SCRIPT_ERROR_R0( "Cannot allocate memory to read PNG data." );
    if( !ReadServerPng( reader.png, reader.info, fm.GetBuf(), fm.GetFsize() ) )
        SCRIPT_ERROR_R0( "PNG data contains errors." );

    const uint width = png_get_image_width( reader.png, reader.info );
    const uint height = png_get_image_height( reader.png, reader.info );
    const uint channels = png_get_channels( reader.png, reader.info );
    const auto rows = png_get_rows( reader.png, reader.info );
    if( !rows || (channels != 3 && channels != 4) || !width || !height ||
        width > (INT_MAX - 3u) / image_depth / height )
        SCRIPT_ERROR_R0( "Unsupported PNG dimensions or format." );

    // Server pixels use BGR(A). Missing channels and the final padding stay zero.
    ServerImage* simg = new ServerImage();
    simg->Width = width;
    simg->Height = height;
    simg->Depth = image_depth;
    simg->Data.resize( static_cast<size_t>( width ) * height * image_depth + 3 );
    const size_t copy_size = MIN( channels, image_depth );
    uint8* dest = simg->Data.data();
    for( uint y = 0; y < height; y++ )
    {
        const uint8* src = rows[y];
        for( uint x = 0; x < width; x++, src += channels, dest += image_depth )
            memcpy( dest, src, copy_size );
    }

    ServerImages[index] = simg;
    MEMORY_PROCESS( MEMORY_IMAGE, (int)ServerImages[index]->Data.capacity() );
    return true;
}

uint FOServer::SScriptFunc::Global_GetImageColor( uint index, uint x, uint y )
{
    if( index >= ServerImages.size() || !ServerImages[index] )
        SCRIPT_ERROR_R0( "Image not loaded." );
    ServerImage* simg = ServerImages[index];
    if( x >= simg->Width || y >= simg->Height )
        SCRIPT_ERROR_R0( "Invalid coords arg." );

    uint* data = (uint*)(&simg->Data[0] + y * simg->Width * simg->Depth + x * simg->Depth);
    uint  result = *data;
    switch( simg->Depth )
    {
        case 1:
            result &= 0xFF;
            break;
        case 2:
            result &= 0xFFFF;
            break;
        case 3:
            result &= 0xFFFFFF;
            break;
        default:
            break;
    }
    return result;
}
