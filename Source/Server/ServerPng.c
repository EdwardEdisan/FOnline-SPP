#include <png.h>
#include <string.h>

typedef struct
{
    const unsigned char* data;
    size_t remaining;
} PngInput;

static void PNGCBAPI ReadBytes( png_structp png, png_bytep dest, png_size_t count )
{
    PngInput* input = (PngInput*)png_get_io_ptr( png );
    if( count > input->remaining )
        png_error( png, "Truncated PNG" );
    memcpy( dest, input->data, count );
    input->data += count;
    input->remaining -= count;
}

// Keep libpng's longjmp inside C. The caller owns png and info, including decoded rows.
int ReadServerPng( png_structp png, png_infop info, const unsigned char* data, size_t size )
{
    PngInput input = { data, size };
    if( setjmp( png_jmpbuf( png ) ) )
        return 0;

    png_set_read_fn( png, &input, ReadBytes );
    png_read_png( png, info, PNG_TRANSFORM_STRIP_16 | PNG_TRANSFORM_EXPAND |
                  PNG_TRANSFORM_GRAY_TO_RGB | PNG_TRANSFORM_BGR, NULL );
    return 1;
}
