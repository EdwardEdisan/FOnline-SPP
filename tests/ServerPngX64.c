#include <png.h>
#include <stdio.h>
#include <string.h>

int ReadServerPng( png_structp png, png_infop info, const unsigned char* data, size_t size );

static int CheckPixel( png_uint_32 format, const unsigned char* pixel, const unsigned char* expected, int channels )
{
    unsigned char bytes[512];
    size_t size = sizeof(bytes);
    png_image image = { 0 };
    image.version = PNG_IMAGE_VERSION;
    image.width = image.height = 1;
    image.format = format;
    if( !png_image_write_to_memory( &image, bytes, &size, 0, pixel, 0, NULL ) )
        return 0;

    for( int truncated = 0; truncated <= 1; ++truncated )
    {
        png_structp png = png_create_read_struct( PNG_LIBPNG_VER_STRING, NULL, NULL, NULL );
        png_infop info = png ? png_create_info_struct( png ) : NULL;
        if( !info )
        {
            png_destroy_read_struct( &png, NULL, NULL );
            return 0;
        }
        int decoded = ReadServerPng( png, info, bytes, truncated ? size / 2 : size );
        int ok = truncated ? !decoded : decoded && png_get_channels( png, info ) == channels &&
                 memcmp( png_get_rows( png, info )[0], expected, (size_t)channels ) == 0;
        png_destroy_read_struct( &png, &info, NULL );
        if( !ok )
            return 0;
    }
    return 1;
}

int main( void )
{
    const unsigned char rgba[] = { 11, 23, 47, 99 };
    const unsigned char bgra[] = { 47, 23, 11, 99 };
    const unsigned char gray[] = { 11, 11, 11, 23 };
    if( !CheckPixel( PNG_FORMAT_RGBA, rgba, bgra, 4 ) || !CheckPixel( PNG_FORMAT_RGB, rgba, bgra, 3 ) ||
        !CheckPixel( PNG_FORMAT_GRAY, rgba, gray, 3 ) || !CheckPixel( PNG_FORMAT_GA, rgba, gray, 4 ) )
        return 1;
    puts( "Server PNG channel order and truncated input checks passed" );
    return 0;
}
