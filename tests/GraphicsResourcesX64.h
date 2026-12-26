#pragma once
#include "CameraMotion.h"
#include "GraphicLoader.h"
#include "Keyboard.h"
#include "ResourceManager.h"
#include "ScopedGlObject.h"
#include "SpriteFileCache.h"
#include "FL/x.H"
#include <array>
#include <cstring>
#include <memory>
#include <zlib.h>

// Run() uses GLEW stand-ins before window creation. CheckSpriteReadback()
// exercises the normal SPR loader with the renderer running.
struct GraphicsResourcesX64
{
    static bool CheckBorderless()
    {
        HWND window = fl_xid( MainWindow );
        const HGLRC context = wglGetCurrentContext();
        const bool initial = GameOpt.FullScreen;
        if( initial )
            MainWindow->ToggleBorderless();
        RECT before {};
        GetWindowRect( window, &before );
        MONITORINFO monitor { sizeof(MONITORINFO) };
        if( !GetMonitorInfoW( MonitorFromWindow( window, MONITOR_DEFAULTTONEAREST ), &monitor ) )
            return false;

        // Transfer focus between windows on this GUI thread only.
        HWND other = CreateWindowExW( WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP,
                                      0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW( nullptr ), nullptr );
        if( !other )
            return false;
        bool passed = true;
        for( int i = 0; i < 2; ++i )
        {
            MainWindow->ToggleBorderless();
            RECT full {};
            GetWindowRect( window, &full );
            bool covered = GameOpt.FullScreen && EqualRect( &full, &monitor.rcMonitor ) &&
                           !(GetWindowLongW( window, GWL_STYLE ) & (WS_CAPTION | WS_THICKFRAME));
            SetFocus( window );
            MainWindow->ConsumeFocusLoss();
            MainWindow->MouseEvents.push_back( FL_PUSH );
            SetFocus( other );
            bool lost = GetFocus() == other && !MainWindow->Focused && MainWindow->MouseEvents.empty();
            MainWindow->MouseEvents.clear();
            SetFocus( window );
            bool resumed = GetFocus() == window && MainWindow->Focused && MainWindow->ConsumeFocusLoss() &&
                           !MainWindow->ConsumeFocusLoss() && wglGetCurrentContext() == context;
            MainWindow->ToggleBorderless();
            RECT after {};
            GetWindowRect( window, &after );
            bool restored = !GameOpt.FullScreen && EqualRect( &before, &after ) &&
                            (GetWindowLongW( window, GWL_STYLE ) & WS_CAPTION) == WS_CAPTION;
            WriteLog( "Borderless cycle=%d covered=%d lost=%d resumed=%d restored=%d\n",
                      i + 1, covered, lost, resumed, restored );
            passed = passed && covered && lost && resumed && restored;
        }
        DestroyWindow( other );
        if( initial )
            MainWindow->ToggleBorderless();
        SprMngr.RefreshViewPort();
        return passed && GameOpt.FullScreen == initial && context && context == wglGetCurrentContext();
    }

    #ifdef FOCLASSIC_MAPPER
    static bool CheckCamera( HexManager& map )
    {
        if( !map.IsMapLoaded() || map.GetMaxHexX() < 12 )
            return false;
        int x, y;
        map.GetScreenHexes( x, y );
        const int target = x + (x < map.GetMaxHexX() / 2 ? 4 : -4);
        const int initialX = GameOpt.ScrOx, initialY = GameOpt.ScrOy;
        for( int tx : { target, x } )
        {
            map.ScrollToHex( tx, y, 0.15, false );
            const double start = Timer::AccurateTick();
            while( map.AutoScroll.Active && Timer::AccurateTick() - start < 2000 )
            {
                Thread::Sleep( 1 );
                map.Scroll();
            }
            int actualX, actualY;
            map.GetScreenHexes( actualX, actualY );
            WriteLog( "Camera target=%d,%d center=%d,%d offsets=%d,%d\n",
                      tx, y, actualX, actualY, GameOpt.ScrOx, GameOpt.ScrOy );
            if( map.AutoScroll.Active || actualX != tx || actualY != y )
                return false;
        }
        return GameOpt.ScrOx == initialX && GameOpt.ScrOy == initialY;
    }
    #endif

    #ifdef FOCLASSIC_CLIENT
    static bool CheckHud( FOClient& client )
    {
        if( !SprMngr.BeginScene( 0xffff00ff ) )
            return false;

        // Use the world map console without a character or a network session.
        const int screen = client.ScreenModeMain;
        const Rect panel = client.WorldmapWPanel;
        const int history = client.ConsoleHistoryCur;
        const uint cursor = client.ConsoleCur;
        const bool active = client.ConsoleActive;
        const auto text = client.ConsoleStr;
        client.ScreenModeMain = CLIENT_MAIN_SCREEN_WORLDMAP;
        client.WorldmapWPanel = Rect( 32, 32, 288, 96 );
        client.ConsoleActive = false;
        client.ConsoleHistory.push_back( "HUD test" );
        client.ConsoleKeyDown( DIK_RETURN, "" );
        client.ConsoleKeyDown( DIK_UP, "" );
        bool input = client.ConsoleActive && client.ConsoleStr == "HUD test" && client.ConsoleCur == 8;
        client.ConsoleDraw();
        client.ConsoleKeyDown( DIK_DOWN, "" );
        input = input && client.ConsoleStr.empty() && !client.ConsoleCur;
        client.ConsoleKeyDown( DIK_RETURN, "" );
        input = input && !client.ConsoleActive;
        client.ConsoleHistory.pop_back();
        client.ConsoleHistoryCur = history;
        client.ConsoleActive = active;
        client.ConsoleStr = text;
        client.ConsoleCur = cursor;
        client.WorldmapWPanel = panel;
        client.ScreenModeMain = screen;

        Rect bar( 32, 128, 96, 144 );
        PointVec points;
        uint tick = 0;
        client.DrawIndicator( bar, points, 0xffffffff, 50, tick, false, true );
        SprMngr.Flush();
        std::array<uint, 256 * 64> pixels {};
        glReadPixels( 32, MODE_HEIGHT - 96, 256, 64, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data() );
        const auto painted = []( uint color ) { return color != 0xffff00ffu; };
        const bool console = std::count_if( pixels.begin(), pixels.end(), painted ) > 10;
        glReadPixels( 28, MODE_HEIGHT - 132, 8, 8, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data() );
        const bool indicator = points.size() == 1 && std::any_of( pixels.begin(), pixels.begin() + 64, painted );
        SprMngr.EndScene();
        WriteLog( "HUD input=%d console=%d indicator=%d.\n", input, console, indicator );
        return input && console && indicator;
    }

    static bool CheckInventory( FOClient& client )
    {
        ProtoItem proto;
        proto.PicInv = Str::GetHash( "art\\intrface\\scrnorth.frm" );
        ItemVec items( 3 );
        for( uint i = 0; i < items.size(); ++i )
        {
            items[i].Id = 101 + i;
            items[i].Proto = &proto;
        }

        const Rect list( 20, 20, 100, 100 );
        const int x = GameOpt.MouseX, y = GameOpt.MouseY;
        auto pick = [&]( int mx, int my, int scroll ) {
            GameOpt.MouseX = mx;
            GameOpt.MouseY = my;
            return client.GetCurContainerItemId( list, 40, scroll, items );
        };
        const bool selected = pick( 19, 20, 0 ) == 0 && pick( 20, 20, 0 ) == 101 &&
                              pick( 30, 59, 1 ) == 102 && pick( 30, 60, 1 ) == 103 &&
                              pick( 30, 60, 2 ) == 0;
        GameOpt.MouseX = x;
        GameOpt.MouseY = y;
        if( !selected || client.GetContainerItem( items, 102 ) != &items[1] || client.GetContainerItem( items, 999 ) )
            return false;

        const int value = client.SplitValue;
        const bool pressed = client.SplitValueKeyPressed;
        client.SplitValueKeyPressed = false;
        client.SplitKeyDown( DIK_2, "" );
        client.SplitKeyDown( DIK_NUMPAD3, "" );
        bool typed = client.SplitValue == 23;
        client.SplitKeyDown( DIK_BACK, "" );
        typed = typed && client.SplitValue == 2;
        client.SplitKeyDown( DIK_DELETE, "" );
        typed = typed && client.SplitValue == 0;
        client.SplitValue = value;
        client.SplitValueKeyPressed = pressed;
        if( !typed || !ResMngr.GetInvAnim( proto.PicInv ) || !SprMngr.BeginScene( 0xffff00ff ) )
            return false;

        // Scroll past the first item and hide the dragged second item. Only one row remains.
        client.ContainerDraw( list, 40, 1, items, 102 );
        SprMngr.Flush();
        auto painted = [&]( int top ) {
            std::array<uint, 80 * 40> pixels {};
            glReadPixels( list.L, MODE_HEIGHT - top - 40, 80, 40, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data() );
            return std::any_of( pixels.begin(), pixels.end(), []( uint pixel ) { return pixel != 0xffff00ffu; } );
        };
        const bool rendered = painted( list.T ) && !painted( list.T + 40 );
        SprMngr.EndScene();
        return rendered;
    }

    static bool CheckWorldmapFrame( FOClient& client )
    {
        // Exercise the real map tiles and panel without opening a network session.
        static uint frame = 0;
        const float zooms[] = { 1.0f, 0.7f, 1.1f, 1.2f, 1.6f, 1.9f };
        client.WorldmapZoom = zooms[frame % (sizeof(zooms) / sizeof(zooms[0]))];
        client.WorldmapActive = true;
        client.WorldmapFog.Fill( 0xff );
        client.WorldmapOffsetX = client.WorldmapOffsetY = 0;
        if( frame )
        {
            if( client.WorldmapPic.empty() || !client.WorldmapPic[0] )
                return false;
            auto* tile = SprMngr.GetSpriteInfo( client.WorldmapPic[0]->GetCurSprId() );
            if( !tile )
                return false;
            client.WorldmapOffsetX = MODE_WIDTH / 2 - int( 3 * tile->Width / client.WorldmapZoom );
            client.WorldmapOffsetY = MODE_HEIGHT / 2 - int( 3 * tile->Height / client.WorldmapZoom );
        }
        if( !SprMngr.BeginScene( 0xffff00ff ) )
            return false;
        client.GmapDraw();
        SprMngr.Flush();
        if( !client.WorldmapWMainPic )
            return false;
        auto* panel = SprMngr.GetSpriteInfo( client.WorldmapWMainPic->GetCurSprId() );
        if( !panel )
            return false;
        if( !frame )
            WriteLog( "Worldmap viewport %dx%d panel %dx%d at %d,%d.\n", MODE_WIDTH, MODE_HEIGHT,
                      panel->Width, panel->Height, client.WorldmapX, client.WorldmapY );
        if( client.WorldmapX != (MODE_WIDTH - int(panel->Width)) / 2 ||
            client.WorldmapY + panel->Height != MODE_HEIGHT ||
            client.WorldmapWMap.R != MODE_WIDTH || client.WorldmapWMap.B != MODE_HEIGHT ||
            client.WorldmapWPanel.B < client.WorldmapWPanel.T ||
            client.WorldmapBTown.R > MODE_WIDTH || client.WorldmapWChat.B > MODE_HEIGHT )
        {
            WriteLog( "Worldmap layout check failed.\n" );
            return false;
        }
        if( frame )
        {
            std::array<uint, 128 * 128> pixels {};
            glReadPixels( MODE_WIDTH / 2 - 64, MODE_HEIGHT / 2 - 64, 128, 128, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data() );
            if( std::find( pixels.begin(), pixels.end(), 0xffff00ffu ) != pixels.end() )
            {
                WriteLog( "Worldmap tile gap at zoom %g.\n", client.WorldmapZoom );
                return false;
            }
        }
        ++frame;
        SprMngr.EndScene();
        return true;
    }
    #endif

    static bool CheckScale()
    {
        const auto checkAxis = []( int pixels, int logical )
        {
            if( pixels < logical || logical < 1 )
                return false;
            for( int i = 0; i < logical; ++i )
                if( DisplayScale::Logical( DisplayScale::Pixel( i, pixels, logical ), pixels, logical ) != i )
                    return false;
            // The same logical button must cover exactly the corresponding pixel centers.
            for( int i = 0; i < pixels; ++i )
            {
                const double position = (i + 0.5) * logical / pixels;
                const int mouse = DisplayScale::Logical( i, pixels, logical );
                if( (position >= 25 && position < 125) != (mouse >= 25 && mouse < 125) )
                    return false;
            }
            return true;
        };
        const int w = MainWindow->w(), h = MainWindow->h();
        if( !checkAxis( w, MODE_WIDTH ) || !checkAxis( h, MODE_HEIGHT ) )
            return false;

        SprMngr.ClearCurrentRenderTarget( 0xFF000000 );
        const bool drawn = SprMngr.DrawStr( Rect( 0, 0, MODE_WIDTH, MODE_HEIGHT ), "Scale 123",
                                            FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, 0xFFFFFFFF );
        SprMngr.Flush();
        SprMngr.PopRenderTarget();
        SprMngr.DrawRenderTarget( SprMngr.rtMain, false );
        GLint viewport[4] {};
        glGetIntegerv( GL_VIEWPORT, viewport );
        std::array<unsigned char, 256 * 64 * 4> pixels {};
        glReadPixels( w / 2 - 128, h / 2 - 32, 256, 64, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data() );
        SprMngr.PushRenderTarget( SprMngr.rtMain );
        int lit = 0;
        for( size_t i = 0; i < pixels.size(); i += 4 )
            if( pixels[i] > 64 ) ++lit;
        WriteLog( "Scale viewport=%dx%d logical=%dx%d glyphPixels=%d\n", viewport[2], viewport[3], MODE_WIDTH, MODE_HEIGHT, lit );
        return drawn && viewport[2] == w && viewport[3] == h && lit > 10 && lit < 256 * 64 && glGetError() == GL_NO_ERROR;
    }

    static bool CheckSpriteReadback()
    {
        // One direction, one frame and one opaque pixel in the first layer.
        FileManager file;
        file.SetStr( "<sprite>" );
        file.SetPosOutBuf( 25 );
        file.SetLEUInt( 1 ); // sequences
        file.SetLEUInt( 1 ); // frame numbers
        file.SetLEUShort( 0 );
        file.SetLEUInt( 0 );
        file.SetLEUInt( 4 );
        file.SetStr( "idle" );
        file.SetLEUShort( 0 );
        const uint animation = file.GetOutBufLen();
        file.SetStr( "<spranim>" );
        file.SetPosOutBuf( animation + 12 );
        const uint images = animation + 12 + 4 * sizeof(uint) + 4 * sizeof(uint);
        file.SetLEUInt( images );
        file.SetLEUInt( 0 ); // collection name length
        file.SetLEUInt( 1 );
        file.SetLEUInt( 1 );
        file.SetPosOutBuf( images ); // empty bounding box
        file.SetStr( "<spranim_img>" );
        file.SetPosOutBuf( images + 14 );
        file.SetLEUShort( 0x31 );
        file.SetLEUInt( 1 ); // first palette
        file.SetLEUInt( 0x123456 );
        for( int i = 0; i < 3; ++i )
            file.SetLEUInt( 0 );
        file.SetUChar( 1 ); // layer present
        file.SetLEUInt( 0 );
        file.SetLEUInt( 0 );
        file.SetStr( "<zar>" );
        file.SetUChar( 0 );
        file.SetLEUShort( 0x34 );
        file.SetLEUInt( 1 ); // width
        file.SetLEUInt( 1 ); // height
        file.SetUChar( 0 );
        file.SetLEUInt( 2 );
        file.SetUChar( 5 ); // one literal palette index
        file.SetUChar( 0 );
        const uint payload = images + 16;
        const uint rawSize = file.GetOutBufLen() - payload;
        uLongf packedSize = compressBound( rawSize );
        std::vector<uint8> packed( packedSize );
        if( compress( packed.data(), &packedSize, file.GetOutBuf() + payload, rawSize ) != Z_OK )
            return false;
        FileManager compressed;
        compressed.SetData( file.GetOutBuf(), payload - 2 );
        compressed.SetLEUShort( 0x32 );
        compressed.SetLEUInt( rawSize );
        compressed.SetData( packed.data(), packedSize );

        for( FileManager* source : { &file, &compressed } )
        {
            source->SwitchToRead();
            SprMngr.spriteFiles.Store( "cache-test.spr", PATH_DATA, std::move( *source ) );
            for( const char* name : { "cache-test.spr", "CACHE-TEST$idle.spr" } )
            {
                std::unique_ptr<AnyFrames> anim( SprMngr.LoadAnimationSpr( name, PATH_DATA, 0 ) );
                if( !anim || anim->CntFrm != 1 || SprMngr.GetPixColor( anim->Ind[0], 0, 0, false ) != 0xff123456 )
                    return false;
            }
        }
        // The same file must be backed by surfaces with independent lifetimes.
        Str::AddNameHash( "cache-test.spr" );
        const uint hash = Str::GetHash( "cache-test.spr" );
        const int previous = SprMngr.SurfType;
        auto* item = ResMngr.GetItemAnim( hash );
        auto* iface = ResMngr.GetIfaceAnim( hash );
        if( !item || !iface || item == iface || item != ResMngr.GetItemAnim( hash ) ||
            iface != ResMngr.GetIfaceAnim( hash ) || previous != SprMngr.SurfType )
            return false;
        const auto* itemSprite = SprMngr.GetSpriteInfo( item->Ind[0] );
        const auto* ifaceSprite = SprMngr.GetSpriteInfo( iface->Ind[0] );
        if( !itemSprite || !ifaceSprite || !itemSprite->Surf || !ifaceSprite->Surf ||
            itemSprite->Surf->Type != RES_ITEMS || ifaceSprite->Surf->Type != RES_IFACE )
            return false;

        // Compare a mixed texture/effect queue against independently flushed draws.
        auto* sprite = SprMngr.GetSpriteInfo( iface->Ind[0] );
        auto* savedEffect = sprite->DrawEffect;
        std::array<uint, 48> reference {}, batched {};
        for( int pass = 0; pass < 2; ++pass )
        {
            SprMngr.ClearCurrentRenderTarget( 0xff000000 );
            SprMngr.DrawSpriteSize( item->Ind[0], 0, 0, 16, 16, true, false, 0xff808080 );
            if( !pass ) SprMngr.Flush();
            SprMngr.DrawSpriteSize( iface->Ind[0], 16, 0, 16, 16, true, false, 0xff408080 );
            if( !pass ) SprMngr.Flush();
            sprite->DrawEffect = Effect::Tile;
            SprMngr.DrawSpriteSize( iface->Ind[0], 32, 0, 16, 16, true, false, 0xff804080 );
            sprite->DrawEffect = savedEffect;
            SprMngr.Flush();
            glReadPixels( 0, MODE_HEIGHT - 8, 48, 1, GL_RGBA, GL_UNSIGNED_BYTE,
                          pass ? batched.data() : reference.data() );
        }
        return reference == batched && reference[8] != reference[24] && reference[24] != reference[40] &&
               glGetError() == GL_NO_ERROR;
    }

    static bool CheckAnimations()
    {
        using Key = ResourceManager::AnimationKey;
        using Critter = ResourceManager::CritterKey;
        auto& cache = ResMngr.loadedAnims;
        // These first two lookups used to share the same name + direction.
        cache.emplace( Key{ 100, 1, RES_ITEMS }, std::make_unique<AnyFrames>() );
        cache.emplace( Key{ 101, 0, RES_ITEMS }, std::make_unique<AnyFrames>() );
        cache.emplace( Key{ 100, 1, RES_SCRIPT }, std::make_unique<AnyFrames>() );
        cache.emplace( Key{ 100, 0, RES_IFACE }, std::make_unique<AnyFrames>() );
        cache.emplace( Key{ 100, 0, RES_IFACE_EXT }, std::make_unique<AnyFrames>() );
        auto* item = ResMngr.GetItemAnim( 100, 1 );
        auto* script = ResMngr.GetAnim( 100, 1, RES_SCRIPT );
        if( !item || !script || item == script || item == ResMngr.GetItemAnim( 101 ) ||
            ResMngr.GetIfaceAnim( 100 ) == ResMngr.GetInvAnim( 100 ) )
            return false;
        ResMngr.FreeResources( RES_ITEMS );
        ResMngr.FreeResources( RES_ITEMS );
        if( cache.size() != 3 || script != ResMngr.GetAnim( 100, 1, RES_SCRIPT ) )
            return false;

        ResourceManager::Frames source( SprMngr.CreateAnimation( 2, 150 ) );
        ResourceManager::Frames extra( SprMngr.CreateAnimation( 1, 75 ) );
        source->Ind[0] = 7;
        source->Ind[1] = 9;
        source->NextX[0] = 4;
        source->NextY[0] = -3;
        source->NextX[1] = 5;
        source->NextY[1] = 1;
        extra->Ind[0] = 11;
        extra->NextX[0] = 3;
        auto first = ResourceManager::BuildFrames( *source, nullptr, 1 );
        auto last = ResourceManager::BuildFrames( *source, nullptr, 2 );
        auto copy = ResourceManager::BuildFrames( *source, nullptr, 0 );
        auto merged = ResourceManager::BuildFrames( *source, extra.get(), 0 );
        if( first->CntFrm != 1 || first->Ind[0] != 7 || first->NextY[0] != -3 ||
            last->CntFrm != 1 || last->Ind[0] != 9 || last->NextX[0] != 9 || last->NextY[0] != -2 ||
            copy->CntFrm != 2 || copy->Ind == source->Ind || copy->NextX[1] != 5 ||
            merged->CntFrm != 3 || merged->Ticks != 225 || merged->Ind[2] != 11 ||
            merged->NextX[2] != -6 || merged->NextY[2] != 2 || extra->NextX[0] != 3 )
            return false;
        ResMngr.critterFrames.emplace( Critter{ 1, 2, 3, 0, true }, std::move( source ) );
        ResMngr.critterFrames.emplace( Critter{ 1, 2, 3, 0, false }, std::move( merged ) );
        ResMngr.FreeResources( RES_IFACE );
        if( cache.size() != 2 || ResMngr.critterFrames.size() != 2 || !ResMngr.GetInvAnim( 100 ) )
            return false;
        ResMngr.FreeResources( RES_CRITTERS );
        ResMngr.FreeResources( RES_IFACE_EXT );
        ResMngr.FreeResources( RES_SCRIPT );
        return cache.empty() && ResMngr.critterFrames.empty();
    }

    static bool CheckSpriteCache()
    {
        auto& cache = SprMngr.spriteFiles;
        std::vector<uint8> spriteBytes( 1'000'001, 42 );
        auto store = [&]( const std::string& name, int path, uint length )
        {
            FileManager file;
            if( !file.LoadStream( spriteBytes.data(), length ) )
                return false;
            const auto* original = file.GetBuf();
            auto& saved = cache.Store( name.c_str(), path, std::move( file ) );
            return !file.IsLoaded() && saved.GetBuf() == original;
        };
        if( !store( "small.spr", 1, 1'000'000 ) )
            return false;
        auto* small = cache.Open( "SMALL.SPR", 1 );
        if( !small || small->GetUChar() != 42 || cache.Find( "small.spr", 2 ) ||
            cache.Open( "small.spr", 1 ) != small || small->GetCurPos() != 0 )
            return false;
        for( int i = 0; i < 10; ++i )
            if( !store( std::to_string( i ), 2, 1'000'001 ) )
                return false;
        // A hit does not promote the oldest large file.
        if( !cache.Open( "0", 2 ) || !store( "10", 2, 1'000'001 ) ||
            cache.Find( "0", 2 ) || !cache.Find( "1", 2 ) || cache.large.size() != 10 ||
            cache.Find( "small.spr", 1 ) != small )
            return false;
        if( !store( "other.spr", 1, 32 ) || cache.Find( "small.spr", 1 ) ||
            cache.Open( "", -1 ) || !cache.Find( "other.spr", 1 ) || !cache.Find( "10", 2 ) )
            return false;
        SprMngr.Finish();
        SprMngr.Finish();
        return cache.large.empty() && !cache.small;
    }

    static inline unsigned deleted[16]{};

    static void __stdcall Record( GLuint id )
    {
        ++deleted[id < 16 ? id : 0];
    }
    static void __stdcall RecordMany( GLsizei count, const GLuint* ids )
    {
        for( GLsizei i = 0; i < count; ++i )
            Record( ids[i] );
    }
    static void __stdcall Unbind( GLuint id )
    {
        if( id )
            Record( 0 );
    }

    static inline GLuint nextId, failAt;
    static inline GLint bytes;
    static void __stdcall Generate( GLsizei, GLuint* id )
    {
        *id = nextId == failAt ? 0 : nextId;
        ++nextId;
    }
    static void __stdcall Bind( GLenum, GLuint ) {}
    static void __stdcall Upload( GLenum, GLsizeiptr size, const void*, GLenum )
    {
        bytes = failAt == 0 ? 0 : static_cast<GLint>( size );
    }
    static void __stdcall Size( GLenum, GLenum, GLint* result ) { *result = bytes; }

    static bool CheckInitialization()
    {
        __GLEW_ARB_vertex_array_object = GL_TRUE;
        glGenBuffers = Generate;
        glGenVertexArrays = Generate;
        glBindBuffer = Bind;
        glBufferData = Upload;
        glGetBufferParameteriv = Size;
        SprMngr.flushSprCnt = 2;
        SprMngr.vbMain = 2;
        SprMngr.ibMain = 3;
        SprMngr.vaMain = 1;
        // Fail vertex allocation, index creation and VAO creation in turn.
        for( GLuint failure : { 0u, 11u, 12u } )
        {
            nextId = 10;
            failAt = failure;
            if( SprMngr.InitBuffers() || SprMngr.vbMain != 2 || SprMngr.ibMain != 3 ||
                SprMngr.vaMain != 1 || deleted[1] || deleted[2] || deleted[3] )
                return false;
        }
        glDeleteShader = Record;
        {
            ScopedShader vertex, fragment;
            vertex.id = 13;
            fragment.id = 14;
            ScopedProgram program;
            program.id = 15;
            program.reset();
        }
        return deleted[10] == 3 && deleted[11] == 1 && !deleted[12] &&
               deleted[13] == 1 && deleted[14] == 1 && deleted[15] == 1;
    }

    static inline GLuint boundFbo;
    static void __stdcall BindTarget( GLenum, GLuint id ) { boundFbo = id; }

    static bool CheckMeshAndTargets()
    {
        std::memset( deleted, 0, sizeof(deleted) );
        MeshSubset mesh{};
        mesh.Vertices.resize( 3 );
        mesh.Indicies = { 0, 1, 2 };
        for( GLuint failure : { 0u, 11u, 12u } )
        {
            nextId = 10;
            failAt = failure;
            if( GraphicLoader::UploadMesh( mesh ) || mesh.VAO || mesh.VBO || mesh.IBO )
                return false;
        }
        if( deleted[10] != 3 || deleted[11] != 1 || deleted[12] || deleted[0] )
            return false;

        // Keep one completed mesh while the next upload fails. Destroy the
        // partially populated hierarchy through the model loader's deleter.
        __GLEW_ARB_vertex_array_object = GL_FALSE;
        nextId = 10;
        failAt = 13;
        {
            std::unique_ptr<Frame, decltype(&GraphicLoader::Free)> root( new Frame(), GraphicLoader::Free );
            root->Children.resize( 2 );
            root->Children[0] = new Frame();
            auto& meshes = root->Children[0]->Mesh;
            meshes.assign( 2, mesh );
            if( !GraphicLoader::UploadMesh( meshes[0] ) || GraphicLoader::UploadMesh( meshes[1] ) ||
                deleted[10] != 3 || deleted[11] != 1 || deleted[12] != 1 )
                return false;
        }
        if( deleted[10] != 4 || deleted[11] != 2 || deleted[12] != 1 || deleted[0] )
            return false;
        __GLEW_ARB_vertex_array_object = GL_TRUE;
        std::memset( deleted, 0, sizeof(deleted) );
        glGenFramebuffers = glGenFramebuffersEXT = Generate;
        glGenRenderbuffers = glGenRenderbuffersEXT = Generate;
        glBindFramebuffer = glBindFramebufferEXT = BindTarget;
        glDeleteFramebuffersEXT = glDeleteRenderbuffersEXT = RecordMany;
        RenderTarget prior{};
        prior.FBO = 4;
        for( unsigned pass = 1; pass <= 2; ++pass )
        {
            __GLEW_ARB_framebuffer_object = pass == 1;
            __GLEW_EXT_framebuffer_object = pass == 2;
            nextId = 12;
            failAt = 13;
            boundFbo = 0;
            RenderTarget target{};
            SprMngr.rtStack.push_back( &prior );
            const bool created = SprMngr.CreateRenderTarget( target, true, false, 16, 16 );
            SprMngr.rtStack.pop_back();
            if( created || target.FBO || target.TargetTexture || target.DepthStencilBuffer ||
                boundFbo != prior.FBO || deleted[12] != pass || deleted[13] || deleted[0] )
                return false;
            target.FBO = 14;
            target.DepthStencilBuffer = 15;
            SprMngr.DeleteRenderTarget( target );
            SprMngr.DeleteRenderTarget( target );
            if( deleted[14] != pass || deleted[15] != pass )
                return false;
        }
        __GLEW_ARB_framebuffer_object = GL_TRUE;
        __GLEW_EXT_framebuffer_object = GL_FALSE;
        return true;
    }

    static bool CheckKeyboard()
    {
        Keyb::InitKeyb();
        if( Keyb::MapKey( 'a' ) != DIK_A || Keyb::UnmapKey( DIK_A ) != 'a' ||
            Keyb::MapKey( -1 ) || Keyb::MapKey( 0x10000 ) )
            return false;

        Keyb::ShiftDwn = Keyb::CtrlDwn = Keyb::AltDwn = Keyb::KeyPressed[DIK_A] = true;
        Keyb::Lost();
        if( Keyb::ShiftDwn || Keyb::CtrlDwn || Keyb::AltDwn || Keyb::KeyPressed[DIK_A] )
            return false;

        // Move across a two-byte UTF-8 character and remove it in one step.
        std::string text = "a\xD1\x97z";
        uint pos = 4;
        Keyb::GetChar( Keyb::MapKey( FL_Left ), "", text, &pos, 16, 0 );
        if( pos != 3 )
            return false;
        Keyb::GetChar( Keyb::MapKey( FL_BackSpace ), "", text, &pos, 16, 0 );
        return text == "az" && pos == 1;
    }

    static bool Run()
    {
        if( !CheckKeyboard() )
            return false;

        for( int fps : { 30, 60, 120, 144, 240, 1000 } )
        {
            CameraMotion motion;
            motion.Advance( 0, 10 );
            int x = 0, y = 0, remaining = 120;
            double carry = 0;
            for( int frame = 1; frame <= fps; ++frame )
            {
                const double elapsed = motion.Advance( frame * 1000.0 / fps, 10 );
                const int steps = static_cast<int>( std::ceil( elapsed ) );
                for( int i = 0; i < steps; ++i )
                {
                    const double step = elapsed / steps;
                    x += CameraMotion::Pixels( 24 * step, motion.carryX );
                    y += CameraMotion::Pixels( -18 * step, motion.carryY );
                    remaining -= CameraMotion::Pixels( CameraMotion::Follow( remaining, 0.1, step, 32 ), carry );
                }
            }
            if( std::abs( x - 1440 ) > 1 || std::abs( y + 1080 ) > 1 || remaining < 0 || remaining > 1 ||
                motion.Advance( 3000, 10 ) > 1.0 )
                return false;
        }
        const auto matches = []( int w, int h, int dpi, int scale, int expectedW, int expectedH )
        {
            const auto result = DisplayScale::Calculate( w, h, dpi, scale );
            return result.logicalWidth == expectedW && result.logicalHeight == expectedH;
        };
        if( !matches( 1024, 768, 192, 0, 1024, 768 ) ||
            !matches( 1920, 1080, 120, 0, 1536, 864 ) ||
            !matches( 2560, 1440, 96, 0, 1920, 1080 ) ||
            !matches( 3840, 2160, 144, 0, 1920, 1080 ) ||
            !matches( 3840, 2160, 192, 100, 3840, 2160 ) ||
            !matches( 3840, 2160, 96, 150, 2560, 1440 ) )
            return false;

        GameOpt.OpenGLDebug = false;
        __GLEW_ARB_framebuffer_object = GL_TRUE;
        glDeleteBuffers = RecordMany;
        glDeleteVertexArrays = RecordMany;
        glDeleteFramebuffers = RecordMany;
        glDeleteRenderbuffers = RecordMany;
        glUseProgram = Unbind;
        glDeleteProgram = Record;
        if( !CheckSpriteCache() || !CheckAnimations() || !CheckInitialization() || !CheckMeshAndTargets() )
            return false;

        for( unsigned pass = 1; pass <= 2; ++pass )
        {
            SprMngr.vaMain = 1;
            SprMngr.vbMain = 2;
            SprMngr.ibMain = 3;
            RenderTarget target{};
            target.FBO = 4;
            target.DepthStencilBuffer = 5;
            target.TargetTexture = new Texture();
            auto* cached = new Texture();
            cached->Name = new char[8]{};
            cached->Data = new uint8[16]{};
            GraphicLoader::loadedTextures.push_back( cached );
            auto* root = new Frame();
            auto* child = new Frame();
            root->Children.push_back( child );
            auto& mesh = child->Mesh.emplace_back();
            mesh.VAO = 6;
            mesh.VBO = 7;
            mesh.IBO = 8;
            GraphicLoader::loadedModels.push_back( root );
            auto* effect = new Effect{};
            effect->Program = 9;
            GraphicLoader::loadedEffects.push_back( effect );
            Effect::GenericDefault = effect;
            Effect::Generic = new Effect( *effect );
            ResMngr.loadedAnims.emplace( ResourceManager::AnimationKey{ 1, 0, RES_ITEMS }, std::make_unique<AnyFrames>() );
            ResMngr.critterFrames.emplace( ResourceManager::CritterKey{ 2, 1, 1, 0, true }, std::make_unique<AnyFrames>() );
            ResMngr.splash = std::make_unique<AnyFrames>();
            SprMngr.sprData.resize( 2 );
            auto* sprite = new SpriteInfo();
            SprMngr.sprData[1] = sprite;
            sprite->Surf = new Surface();
            sprite->Anim3d = new Animation3d();
            sprite->Anim3d->SetSprId( 1 );
            ResMngr.critter3d.emplace_back( sprite->Anim3d );
            ResMngr.FreeResources( RES_ITEMS );
            if( !ResMngr.loadedAnims.empty() || ResMngr.critterFrames.size() != 1 )
                return false;
            for( int repeat = 0; repeat < 2; ++repeat )
            {
                ResMngr.Finish();
                SprMngr.FreeBuffers();
                SprMngr.DeleteRenderTarget( target );
                GraphicLoader::FreeTexture( nullptr );
                GraphicLoader::FreeModels();
                GraphicLoader::FreeEffects();
            }
            if( target.TargetTexture || !GraphicLoader::loadedTextures.empty() ||
                SprMngr.sprData[1] || !ResMngr.critter3d.empty() )
                return false;
            if( deleted[0] || Effect::Generic || Effect::GenericDefault || !ResMngr.critterFrames.empty() || ResMngr.splash )
                return false;
            for( unsigned i = 1; i < 10; ++i )
                if( deleted[i] != pass )
                    return false;
        }
        return true;
    }
};
