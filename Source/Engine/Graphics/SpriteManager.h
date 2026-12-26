#ifndef __SPRITE_MANAGER__
#define __SPRITE_MANAGER__

#include "3dStuff.h"
#include "GraphicStructures.h"
#include "Sprites.h"
#include "Types.h"

// Animation loading
#define ANIM_DIR( d )                ( (d) & 0xFF )
#define ANIM_USE_DUMMY               (0x100)
#define ANIM_FRM_ANIM_PIX            (0x200)

#define SPRITE_CUT_CUSTOM            (3)               // Todo

// Egg types
#define EGG_ALWAYS                   (1)
#define EGG_X                        (2)
#define EGG_Y                        (3)
#define EGG_X_AND_Y                  (4)
#define EGG_X_OR_Y                   (5)

// Colors
#define COLOR_IFACE                  SpriteManager::PackColor( ( (COLOR_IFACE_FIX >> 16) & 0xFF ) + GameOpt.Light, ( (COLOR_IFACE_FIX >> 8) & 0xFF ) + GameOpt.Light, (COLOR_IFACE_FIX & 0xFF) + GameOpt.Light )
#define COLOR_GAME_RGB( r, g, b )    SpriteManager::PackColor( (r) + GameOpt.Light, (g) + GameOpt.Light, (b) + GameOpt.Light )
#define COLOR_IFACE_A( a )           ( (COLOR_IFACE ^ 0xFF000000) | ( (a) << 24 ) )
#define COLOR_IFACE_RED              (COLOR_IFACE | (0xFF << 16) )
#define COLOR_IFACE_GREEN            (COLOR_IFACE | (0xFF << 8) )

struct Surface
{
    int      Type;
    Texture* TextureOwner;
    uint     Width, Height;           // Texture size
    uint     BusyH;                   // Height point position
    uint     FreeX, FreeY;            // Busy positions on current surface

    Surface() : Type( 0 ), TextureOwner( NULL ), Width( 0 ), Height( 0 ), BusyH( 0 ), FreeX( 0 ), FreeY( 0 ) {}
    ~Surface() { SAFEDEL( TextureOwner ); }
};
typedef std::vector<Surface*> SurfaceVec;

struct Vertex
{
    float x, y;
    uint  diffuse;
    float tu, tv;
    float tu2, tv2;
    float padding;
    Vertex() : x( 0 ), y( 0 ), diffuse( 0 ), tu( 0 ), tv( 0 ), tu2( 0 ), tv2( 0 ) {}
};
typedef std::vector<Vertex> VertexVec;

struct MYVERTEX_PRIMITIVE
{
    float x, y, z, rhw;
    uint  Diffuse;

    MYVERTEX_PRIMITIVE() : x( 0 ), y( 0 ), z( 0 ), rhw( 1 ), Diffuse( 0 ) {}
};

struct SpriteInfo
{
    Surface*     Surf;
    RectF        SprRect;
    short        Width;
    short        Height;
    short        OffsX;
    short        OffsY;
    Effect*      DrawEffect;
    Animation3d* Anim3d;
    SpriteInfo() : Surf( NULL ), Width( 0 ), Height( 0 ), OffsX( 0 ), OffsY( 0 ), DrawEffect( NULL ), Anim3d( NULL ) {}
};
typedef std::vector<SpriteInfo*> SprInfoVec;

struct DipData
{
    Texture* SourceTexture;
    Effect*  SourceEffect;
    uint     SpritesCount;
    RectF    SpriteBorder;
    DipData( Texture* tex, Effect* effect ) : SourceTexture( tex ), SourceEffect( effect ), SpritesCount( 1 ) {}
};
typedef std::vector<DipData> DipDataVec;

struct AnyFrames
{
    uint*  Ind;    // Sprite Ids
    short* NextX;  // Offsets
    short* NextY;  // Offsets
    uint   CntFrm; // Frames count
    uint   Ticks;  // Time of playing animation
    uint   Anim1;
    uint   Anim2;

    AnyFrames();
    ~AnyFrames();

    uint  GetSprId( uint num_frm );
    short GetNextX( uint num_frm );
    short GetNextY( uint num_frm );
    uint  GetCnt();
    uint  GetCurSprId();
    uint  GetCurSprIndex();
};
typedef std::vector<AnyFrames*>                     AnimVec;

struct PrepPoint
{
    static short Pixel( int64 value )
    {
        return static_cast<short>( CLAMP( value, SHRT_MIN, SHRT_MAX ) );
    }

    short  PointX;
    short  PointY;
    short* PointOffsX;
    short* PointOffsY;
    uint   PointColor;

    PrepPoint() : PointX( 0 ), PointY( 0 ), PointColor( 0 ), PointOffsX( NULL ), PointOffsY( NULL ) {}
    PrepPoint( int x, int y, uint color, short* ox = NULL, short* oy = NULL ) : PointX( Pixel( x ) ), PointY( Pixel( y ) ), PointColor( color ), PointOffsX( ox ), PointOffsY( oy ) {}
};
typedef std::vector<PrepPoint> PointVec;
typedef std::vector<PointVec>  PointVecVec;

struct SpriteMngrParams
{
    void ( * PreRestoreFunc )();
    void ( * PostRestoreFunc )();
};

struct RenderTarget
{
    uint        Id;
    GLuint      FBO;
    Texture*    TargetTexture;
    GLuint      DepthStencilBuffer;
    Effect*     DrawEffect;

    # ifdef FO_WINDOWS
    HPBUFFERARB PBuffer;
    HDC         PBufferDC;
    HGLRC       PBufferGLC;
    # endif
};
typedef std::vector<RenderTarget*> RenderTargetVec;

class SpriteFileCache;

class SpriteManager
{
    friend struct GraphicsResourcesX64;
private:
    static SpriteFileCache spriteFiles;
    bool             isInit;
    SpriteMngrParams mngrParams;
    float            projectionMatrix[16];
    int              modeWidth, modeHeight;
    bool             sceneBeginned;
    RenderTarget     rtMain{};
    RenderTarget     rtContours{};
    RenderTarget     rtContoursMid{};
    RenderTarget     rtPrimitive{};
    RenderTarget     rt3D{}, rt3DMS{};
    RenderTarget     rt3DSprite{}, rt3DMSSprite{};
    RenderTargetVec  rtStack;
    int              samples = -1;
    void             FreeBuffers();
    # ifdef FO_WINDOWS
    HDC              deviceContext;
    HGLRC            glContext;
    # endif

public:
    static AnyFrames* DummyAnimation;

    SpriteManager();
    bool    Init( SpriteMngrParams& params );
    bool    InitBuffers();
    bool    InitRenderStates();
    bool    IsInit() { return isInit; }
    void    Finish();
    bool    BeginScene( uint clear_color );
    void    EndScene();
    #if defined(FO_WINDOWS)
    void    StartGraphicsSmoke();
    bool    GraphicsSmokePassed() const;
    #endif
    bool    Restore();
    void ( * PreRestore )();
    void ( * PostRestore )();
    bool CreateRenderTarget( RenderTarget& rt, bool depth_stencil, bool multisampling = false, uint width = 0, uint height = 0, bool tex_linear = false );
    void DeleteRenderTarget( RenderTarget& rt );
    void PushRenderTarget( RenderTarget& rt );
    void PopRenderTarget();
    void DrawRenderTarget( RenderTarget& rt, bool alpha_blend, const Rect* region_from = NULL, const Rect* region_to = NULL );
    void ClearCurrentRenderTarget( uint color );
    void ClearCurrentRenderTargetDS( bool depth, bool stencil );
    void RefreshViewPort();

    // Surfaces
public:
    int  SurfType;
    bool SurfFilterNearest;

    void FreeSurfaces( int surf_type );
    void SaveSufaces();
    void SaveTexture( Texture* tex, const char* fname, bool flip ); // tex == NULL is back buffer

private:
    int        baseTextureSize;
    SurfaceVec surfList;

    Surface* CreateNewSurface( int w, int h );
    Surface* FindSurfacePlace( SpriteInfo* si, int& x, int& y );
    uint     FillSurfaceFromMemory( SpriteInfo* si, uint8* data, uint size );

    // Load sprites
public:
    AnyFrames*   LoadAnimation( const char* fname, int path_type, int flags = 0 );
    AnyFrames*   ReloadAnimation( AnyFrames* anim, const char* fname, int path_type );
    Animation3d* LoadPure3dAnimation( const char* fname, int path_type );
    void         FreePure3dAnimation( Animation3d* anim3d );

private:
    SprInfoVec sprData;

    AnyFrames* CreateAnimation( uint frames, uint ticks );
    AnyFrames* LoadAnimationFrm( const char* fname, int path_type, int dir, bool anim_pix );
    AnyFrames* LoadAnimationRix( const char* fname, int path_type );
    AnyFrames* LoadAnimationFofrm( const char* fname, int path_type, int dir );
    AnyFrames* LoadAnimation3d( const char* fname, int path_type, int dir );
    AnyFrames* LoadAnimationArt( const char* fname, int path_type, int dir );
    AnyFrames* LoadAnimationSpr( const char* fname, int path_type, int dir );
    AnyFrames* LoadAnimationZar( const char* fname, int path_type );
    AnyFrames* LoadAnimationTil( const char* fname, int path_type );
    AnyFrames* LoadAnimationMos( const char* fname, int path_type );
    AnyFrames* LoadAnimationBam( const char* fname, int path_type );
    AnyFrames* LoadAnimationOther( const char* fname, int path_type );
    bool       Render3d( int x, int y, float scale, Animation3d* anim3d, RectF* stencil, uint color );
    bool       Render3dSize( RectF rect, bool stretch_up, bool center, Animation3d* anim3d, RectF* stencil, uint color );
    uint       Render3dSprite( Animation3d* anim3d, int dir, int time_proc );

    // Draw
public:
    static uint PackColor( int r, int g, int b );
    void        SetSpritesColor( uint c ) { baseColor = c; }
    uint        GetSpritesColor()         { return baseColor; }
    SprInfoVec& GetSpritesInfo()          { return sprData; }
    SpriteInfo* GetSpriteInfo( uint id )  { return sprData[id]; }
    void        GetDrawRect( Sprite* prep, Rect& rect );
    uint        GetPixColor( uint spr_id, int offs_x, int offs_y, bool with_zoom = true );
    bool        IsPixNoTransp( uint spr_id, int offs_x, int offs_y, bool with_zoom = true );
    bool        IsEggTransp( int pix_x, int pix_y );

    void PrepareSquare( PointVec& points, Rect r, uint color );
    void PrepareSquare( PointVec& points, Point lt, Point rt, Point lb, Point rb, uint color );
    bool Flush();

    bool DrawSprite( uint id, int x, int y, uint color = 0 );
    bool DrawSpritePattern( uint id, int x, int y, int w, int h, int spr_width = 0, int spr_height = 0, uint color = 0 );
    bool DrawSpriteSize( uint id, int x, int y, float w, float h, bool stretch_up, bool center, uint color = 0 );
    bool DrawSprites( Sprites& dtree, bool collect_contours, bool use_egg, int draw_oder_from, int draw_oder_to );
    bool DrawPoints( PointVec& points, int prim, float* zoom = NULL, RectF* stencil = NULL, PointF* offset = NULL, Effect* effect = NULL );
    bool Draw3d( int x, int y, float scale, Animation3d* anim3d, RectF* stencil, uint color );
    bool Draw3dSize( RectF rect, bool stretch_up, bool center, Animation3d* anim3d, RectF* stencil, uint color );

    inline bool DrawSprite( AnyFrames* frames, int x, int y, uint color = 0 )
    {
        if( frames && frames != DummyAnimation ) return DrawSprite( frames->GetCurSprId(), x, y, color );
        return false;
    }
    inline bool DrawSpriteSize( AnyFrames* frames, int x, int y, float w, float h, bool stretch_up, bool center, uint color = 0 )
    {
        if( frames && frames != DummyAnimation ) return DrawSpriteSize( frames->GetCurSprId(), x, y, w, h, stretch_up, center, color );
        return false;
    }

private:
    GLuint        vaMain;
    VertexBuffer_ vbMain;
    IndexBuffer_  ibMain;
    VertexVec     vBuffer;
    DipDataVec    dipQueue;
    uint          baseColor;
    int           flushSprCnt;           // Max sprites to flush
    int           curSprCnt;             // Current sprites to flush

    void EnableVertexArray( GLuint ib, uint count );
    void DisableVertexArray();
    void EnableStencil( RectF& stencil );
    void DisableStencil( bool clear_stencil );

    // Contours
public:
    bool DrawContours();
    void ClearSpriteContours() { createdSpriteContours.clear(); }

private:
    bool    contoursAdded;
    UIntMap createdSpriteContours;
    Sprites spriteContours;

    bool CollectContour( int x, int y, SpriteInfo* si, Sprite* spr );


    // Transparent egg
private:
    bool        eggValid;
    uint16      eggHx, eggHy;
    int         eggX, eggY;
    short*      eggOX, * eggOY;
    SpriteInfo* sprEgg;
    int         eggSprWidth, eggSprHeight;
    float       eggSurfWidth, eggSurfHeight;

public:
    bool CompareHexEgg( int hx, int hy, int egg_type );
    void SetEgg( uint16 hx, uint16 hy, Sprite* spr );
    void EggNotValid() { eggValid = false; }

    // Fonts
private:
    void ClearFonts();
    bool BuildFont( int index, void* pfont, const char* image_name, bool make_gray );

public:
    void SetDefaultFont( int index, uint color );
    void SetFontEffect( int index, Effect* effect );
    bool LoadFontFO( int index, const char* font_name );
    bool LoadFontBMF( int index, const char* font_name );
    bool DrawStr( const Rect& r, const char* str, uint flags, uint color = 0, int num_font = -1 );
    int  GetLinesCount( int width, int height, const char* str, int num_font = -1 );
    int  GetLinesHeight( int width, int height, const char* str, int num_font = -1 );
    int  GetLineHeight( int num_font = -1 );
    void GetTextInfo( int width, int height, const char* str, int num_font, int flags, int& tw, int& th, int& lines );
    int  SplitLines( const Rect& r, const char* cstr, int num_font, StrVec& str_vec );
    bool HaveLetter( int num_font, const char* letter );
};

extern SpriteManager SprMngr;

#endif // __SPRITE_MANAGER__
