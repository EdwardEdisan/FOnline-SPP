#pragma once

// Keep the output size outside GameOptions: scripts and DLLs share its ABI
// and use ScreenWidth/Height for layout, drawing and hit testing.
struct DisplayScale
{
    int width, height;
    int logicalWidth, logicalHeight;

    static DisplayScale Calculate( int w, int h, int dpi, int percent )
    {
        double scale = percent / 100.0;
        if( !percent )
        {
            scale = dpi / 96.0;
            if( scale * 1920 < w ) scale = w / 1920.0;
            if( scale * 1080 < h ) scale = h / 1080.0;
        }
        // Keep the skin's minimum layout available, even at high system DPI.
        if( scale * 1024 > w ) scale = w / 1024.0;
        if( scale * 768 > h ) scale = h / 768.0;
        if( scale < 1.0 ) scale = 1.0;
        return { w, h, int( w / scale + 0.5 ), int( h / scale + 0.5 ) };
    }

    static int Logical( int pixel, int extent, int logical )
    {
        if( pixel <= 0 || extent <= 0 ) return 0;
        if( pixel >= extent ) return logical - 1;
        return int( (2LL * pixel + 1) * logical / (2LL * extent) );
    }

    static int Pixel( int coord, int extent, int logical )
    {
        if( coord < 0 || extent <= 0 ) return 0;
        if( coord >= logical ) return extent - 1;
        return int( (2LL * coord + 1) * extent / (2LL * logical) );
    }
};

inline DisplayScale GameDisplay {};
