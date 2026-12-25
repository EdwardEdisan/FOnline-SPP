#include "Core.h"

#include "FL/Fl.H"
#include "FL/x.H"

#include "ConfigFile.h"
#include "GameOptions.h"
#include "Ini.h"
#include "Log.h"
#include "SinglePlayer.h"
#include "Text.h"
#include "Window.h"

using namespace std;

#pragma TODO("Move to Text.cpp")
void ReplaceString( string& str, const string& from,     const string& to )
{
    size_t pos = 0;
    while( (pos = str.find( from, pos ) ) != string::npos )
    {
        str.replace( pos, from.length(), to );
        pos += to.length();
    }
}

const char* GetWindowName()
{
    // Default config names
    static char window_name[MAX_FOPATH] =
    {
        #if defined (FOCLASSIC_SERVER)
        "FOClassic Server\0--default-server-name--"
        #elif defined (FOCLASSIC_MAPPER)
        "FOClassic Mapper\0--default-mapper-name--"
        #else// FOCLASSIC_CLIENT and others
        "FOClassic\0--default-client-name--"
        #endif
    };

    static bool processed = false;
    if( !processed )
    {
        // Call once
        processed = true;

        // Take name from config file
        if( !ConfigFile )
            return window_name;

        // 'WindowName'
        string str = ConfigFile->GetStr( SECTION_MAIN, "WindowName" );
        if( str.empty() )
            return window_name;

        ReplaceString( str, "FOCLASSIC_STAGE", FOCLASSIC_STAGE_STRING );
        ReplaceString( str, "FOCLASSIC_VERSION", FOCLASSIC_VERSION_STRING );

        Str::Copy( window_name, str.c_str() );

        // Singleplayer appendix
        if( Singleplayer )
            Str::Append( window_name, " Singleplayer" );

    }

    return window_name;
}

#ifdef FOCLASSIC_SERVER
# pragma TODO("Integrate Server with FOWindow")
#endif

#if defined (FOCLASSIC_CLIENT) || defined (FOCLASSIC_MAPPER)
void FOWindow::EnableDpiAwareness()
{
    #ifdef FO_WINDOWS
    // FLTK 1.3 uses desktop pixel coordinates. Opt in before its first window.
    using EnableDpi = BOOL (WINAPI*)();
    auto enable = reinterpret_cast<EnableDpi>( GetProcAddress( GetModuleHandleW( L"user32.dll" ), "SetProcessDPIAware" ) );
    if( enable )
        enable();
    #endif
}

void FOWindow::ToggleBorderless()
{
    if( !fullscreen_active() )
    {
        windowX = x();
        windowY = y();
        windowWidth = w();
        windowHeight = h();
        // FLTK covers the current monitor without switching its display mode.
        fullscreen();
    }
    else
    {
        size_range( windowWidth, windowHeight, windowWidth, windowHeight );
        fullscreen_off( windowX, windowY, windowWidth, windowHeight );
    }
    GameOpt.FullScreen = fullscreen_active() != 0;
    WriteLog( "Display mode=%s client=%dx%d position=%d,%d\n",
              GameOpt.FullScreen ? "borderless" : "windowed", w(), h(), x(), y() );
}

bool FOWindow::ConsumeFocusLoss()
{
    const bool lost = focusLost;
    focusLost = false;
    return lost;
}

void FOWindow::ReadMouse()
{
    #ifdef FO_WINDOWS
    POINT point {};
    if( !GetCursorPos( &point ) || !ScreenToClient( fl_xid( this ), &point ) )
        return;
    const int mx = point.x, my = point.y;
    #else
    int mx, my;
    Fl::get_mouse( mx, my );
    mx -= x();
    my -= y();
    #endif
    GameOpt.MouseX = DisplayScale::Logical( mx, w(), MODE_WIDTH );
    GameOpt.MouseY = DisplayScale::Logical( my, h(), MODE_HEIGHT );
}

void FOWindow::MoveMouse( int mx, int my )
{
    #ifdef FO_WINDOWS
    POINT point = { DisplayScale::Pixel( mx, w(), MODE_WIDTH ), DisplayScale::Pixel( my, h(), MODE_HEIGHT ) };
    if( ClientToScreen( fl_xid( this ), &point ) )
        SetCursorPos( point.x, point.y );
    #endif
}

FOWindow::FOWindow() : Fl_Window( 0, 0, "" ), Focused( true )
{
    label( GetWindowName() );
    position( (Fl::w() - GameDisplay.width) / 2, (Fl::h() - GameDisplay.height) / 2 );
    size( GameDisplay.width, GameDisplay.height );
    size_range( GameDisplay.width, GameDisplay.height, GameDisplay.width, GameDisplay.height );

    // Icon
    # ifdef FO_WINDOWS
    icon( (char*)LoadIcon( fl_display, MAKEINTRESOURCE( 101 ) ) );
    # else
    // Todo: Linux
    # endif

    // OpenGL parameters
    Fl::gl_visual( FL_RGB | FL_RGB8 | FL_DOUBLE | FL_DEPTH | FL_STENCIL );

    // Keep a windowed restore rectangle even when starting borderless.
    windowX = x();
    windowY = y();
    windowWidth = w();
    windowHeight = h();
    if( GameOpt.FullScreen )
        fullscreen();

    // Show window
    show();
    make_current();

    // Hide cursor
    # ifdef FO_WINDOWS
    const HWND hwnd = fl_xid( this );
    RECT area {}, outer {};
    // Windows can clamp CreateWindowEx before FLTK installs its size constraints.
    if( !GameOpt.FullScreen && GetClientRect( hwnd, &area ) && GetWindowRect( hwnd, &outer ) &&
        (area.right != GameDisplay.width || area.bottom != GameDisplay.height) )
    {
        SetWindowPos( hwnd, nullptr, 0, 0,
                      outer.right - outer.left + GameDisplay.width - area.right,
                      outer.bottom - outer.top + GameDisplay.height - area.bottom,
                      SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
    }
    if( GetClientRect( hwnd, &area ) )
    {
        WriteLog( "Window client=%ldx%ld desktop=%dx%d\n", area.right, area.bottom, GetSystemMetrics( SM_CXSCREEN ), GetSystemMetrics( SM_CYSCREEN ) );
        if( area.right > 0 && area.bottom > 0 && (area.right != w() || area.bottom != h()) )
            Fl_Window::resize( x(), y(), area.right, area.bottom );
    }
    ShowCursor( FALSE );
    # else
    char   data[] = { 0, 0, 0, 0, 0, 0, 0, 0 };
    XColor black;
    black.red = black.green = black.blue = 0;
    Pixmap nodata = XCreateBitmapFromData( fl_display, fl_xid( this ), data, 8, 8 );
    Cursor cur = XCreatePixmapCursor( fl_display, nodata, nodata, &black, &black, 0, 0 );
    XDefineCursor( fl_display, fl_xid( this ), cur );
    XFreeCursor( fl_display, cur );
    # endif

    // Hide menu
    # ifdef FO_WINDOWS
    SetWindowLong( fl_xid( this ), GWL_STYLE, GetWindowLong( fl_xid( this ), GWL_STYLE ) & (~WS_SYSMENU) );
    # endif

    // Place on top
    # ifdef FO_WINDOWS
    if( GameOpt.AlwaysOnTop )
        SetWindowPos( fl_xid( this ), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE );
    # endif
}

int FOWindow::handle( int event )
{
    // Keyboard
    if( event == FL_KEYDOWN || event == FL_KEYUP )
    {
        // Handle the window shortcut before a focused script control can eat Enter.
        const int key = Fl::event_key();
        if( key == FL_Alt_L || key == FL_Alt_R )
            altHeld = event == FL_KEYDOWN;
        if( key == FL_Enter || key == FL_KP_Enter )
        {
            if( modeKeyHeld )
            {
                if( event == FL_KEYUP )
                    modeKeyHeld = false;
                return 1;
            }
            if( event == FL_KEYDOWN && (altHeld || Fl::event_state( FL_ALT )) )
            {
                modeKeyHeld = true;
                ToggleBorderless();
                return 1;
            }
        }
        KeyboardEvents.push_back( event );
        KeyboardEvents.push_back( Fl::event_key() );
        KeyboardEventsText.push_back( Fl::event_text() );
        return 1;
    }
    else if( event == FL_PASTE )
    {
        KeyboardEvents.push_back( FL_KEYDOWN );
        KeyboardEvents.push_back( 0 );
        KeyboardEventsText.push_back( Fl::event_text() );
        KeyboardEvents.push_back( FL_KEYUP );
        KeyboardEvents.push_back( 0 );
        KeyboardEventsText.push_back( Fl::event_text() );
        return 1;
    }
    // Mouse
    else if( event == FL_PUSH || event == FL_RELEASE || (event == FL_MOUSEWHEEL && Fl::event_dy() != 0) )
    {
        MouseEvents.push_back( event );
        MouseEvents.push_back( Fl::event_button() );
        MouseEvents.push_back( Fl::event_dy() );
        return 1;
    }

    // Focus
    if( event == FL_FOCUS )
    {
        Focused = true;
        return 1;
    }
    if( event == FL_UNFOCUS )
    {
        Focused = false;
        focusLost = true;
        altHeld = modeKeyHeld = false;
        KeyboardEvents.clear();
        KeyboardEventsText.clear();
        MouseEvents.clear();
        return 1;
    }

    return 0;
}

#endif // FOCLASSIC_CLIENT || FOCLASSIC_MAPPER
