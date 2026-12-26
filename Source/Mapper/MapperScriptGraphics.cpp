#include "Core.h"

#include "FL/Fl.H"

#include "CritterType.h"
#include "GameOptions.h"
#include "GraphicLoader.h"
#include "ItemManager.h"
#include "Keyboard.h"
#include "Mapper.h"
#include "MapperScriptError.h"
#include "ResourceManager.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "Text.h"
#include "Utils.h"
#include "Window.h"

using namespace std;

bool FOMapper::SScriptFunc::Global_LoadFont( int font_index, ScriptString& font_fname )
{
    if( font_fname.c_str()[0] == '*' )
        return SprMngr.LoadFontFO( font_index, font_fname.c_str() + 1 );
    return SprMngr.LoadFontBMF( font_index, font_fname.c_str() );
}

void FOMapper::SScriptFunc::Global_SetDefaultFont( int font, uint color )
{
    SprMngr.SetDefaultFont( font, color );
}

void FOMapper::SScriptFunc::Global_MouseClick( int x, int y, int button, int cursor )
{
    IntVec prev_events = MainWindow->MouseEvents;
    MainWindow->MouseEvents.clear();
    int    prev_x = GameOpt.MouseX;
    int    prev_y = GameOpt.MouseY;
    int    prev_cursor = Self->CurMode;
    GameOpt.MouseX = x;
    GameOpt.MouseY = y;
    Self->CurMode = cursor;
    MainWindow->MouseEvents.push_back( FL_PUSH );
    MainWindow->MouseEvents.push_back( button );
    MainWindow->MouseEvents.push_back( 0 );
    MainWindow->MouseEvents.push_back( FL_RELEASE );
    MainWindow->MouseEvents.push_back( button );
    MainWindow->MouseEvents.push_back( 0 );
    Self->ParseMouse();
    MainWindow->MouseEvents = prev_events;
    GameOpt.MouseX = prev_x;
    GameOpt.MouseY = prev_y;
    Self->CurMode = prev_cursor;
}

void FOMapper::SScriptFunc::Global_KeyboardPress( uint8 key1, uint8 key2, ScriptString* key1_text, ScriptString* key2_text )
{
    IntVec prev_events = MainWindow->KeyboardEvents;
    StrVec prev_events_text = MainWindow->KeyboardEventsText;
    MainWindow->KeyboardEvents.clear();
    MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
    MainWindow->KeyboardEvents.push_back( Keyb::UnmapKey( key1 ) );
    MainWindow->KeyboardEventsText.push_back( key1_text ? key1_text->c_std_str() : "" );
    MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
    MainWindow->KeyboardEvents.push_back( Keyb::UnmapKey( key2 ) );
    MainWindow->KeyboardEventsText.push_back( key2_text ? key2_text->c_std_str() : "" );
    MainWindow->KeyboardEvents.push_back( FL_KEYUP );
    MainWindow->KeyboardEvents.push_back( Keyb::UnmapKey( key2 ) );
    MainWindow->KeyboardEventsText.push_back( key1_text ? key1_text->c_std_str() : "" );
    MainWindow->KeyboardEvents.push_back( FL_KEYUP );
    MainWindow->KeyboardEvents.push_back( Keyb::UnmapKey( key1 ) );
    MainWindow->KeyboardEventsText.push_back( key2_text ? key2_text->c_std_str() : "" );
    Self->ParseKeyboard();
    MainWindow->KeyboardEvents = prev_events;
    MainWindow->KeyboardEventsText = prev_events_text;
    MainWindow->KeyboardEvents = prev_events;
    MainWindow->KeyboardEventsText = prev_events_text;
}

void FOMapper::SScriptFunc::Global_SetRainAnimation( ScriptString* fall_anim_name, ScriptString* drop_anim_name )
{
    Self->HexMngr.SetRainAnimation( fall_anim_name ? fall_anim_name->c_str() : NULL, drop_anim_name ? drop_anim_name->c_str() : NULL );
}

void FOMapper::SScriptFunc::Global_SetZoom( float zoom )
{
    if( zoom == GameOpt.SpritesZoom )
        return;

    if( zoom == 1.0f )
    {
        Self->HexMngr.ChangeZoom( 0 );
    }
    else if( zoom > GameOpt.SpritesZoom )
    {
        while( zoom > GameOpt.SpritesZoom )
        {
            float old_zoom = GameOpt.SpritesZoom;
            Self->HexMngr.ChangeZoom( 1 );
            if( GameOpt.SpritesZoom == old_zoom )
                break;
        }
    }
    else if( zoom < GameOpt.SpritesZoom )
    {
        while( zoom < GameOpt.SpritesZoom )
        {
            float old_zoom = GameOpt.SpritesZoom;
            Self->HexMngr.ChangeZoom( -1 );
            if( GameOpt.SpritesZoom == old_zoom )
                break;
        }
    }
}

uint FOMapper::SScriptFunc::Global_LoadSprite( ScriptString& spr_name, int path_index )
{
    if( path_index >= PATH_LIST_COUNT )
        SCRIPT_ERROR_R0( "Invalid path index arg." );
    return Self->AnimLoad( spr_name.c_str(), path_index, RES_SCRIPT );
}

uint FOMapper::SScriptFunc::Global_LoadSpriteHash( uint name_hash, uint8 dir )
{
    return Self->AnimLoad( name_hash, dir, RES_SCRIPT );
}

int FOMapper::SScriptFunc::Global_GetSpriteWidth( uint spr_id, int spr_index )
{
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return 0;
    SpriteInfo* si = SprMngr.GetSpriteInfo( spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ) );
    if( !si )
        return 0;
    return si->Width;
}

int FOMapper::SScriptFunc::Global_GetSpriteHeight( uint spr_id, int spr_index )
{
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return 0;
    SpriteInfo* si = SprMngr.GetSpriteInfo( spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ) );
    if( !si )
        return 0;
    return si->Height;
}

uint FOMapper::SScriptFunc::Global_GetSpriteCount( uint spr_id )
{
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    return anim ? anim->CntFrm : 0;
}

void FOMapper::SScriptFunc::Global_GetTextInfo( ScriptString& text, int w, int h, int font, int flags, int& tw, int& th, int& lines )
{
    SprMngr.GetTextInfo( w, h, text.c_str(), font, flags, tw, th, lines );
}

void FOMapper::SScriptFunc::Global_DrawSprite( uint spr_id, int spr_index, int x, int y, uint color )
{
    if( !SpritesCanDraw || !spr_id )
        return;
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return;
    SprMngr.DrawSprite( spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ), x, y, color );
}

void FOMapper::SScriptFunc::Global_DrawSpriteOffs( uint spr_id, int spr_index, int x, int y, uint color, bool offs )
{
    if( !SpritesCanDraw || !spr_id )
        return;
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return;
    uint spr_id_ = (spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ) );
    if( offs )
    {
        SpriteInfo* si = SprMngr.GetSpriteInfo( spr_id_ );
        if( !si )
            return;
        x += -si->Width / 2 + si->OffsX;
        y += -si->Height + si->OffsY;
    }
    SprMngr.DrawSprite( spr_id_, x, y, color );
}

void FOMapper::SScriptFunc::Global_DrawSpritePattern( uint spr_id, int spr_index, int x, int y, int w, int h, int spr_width, int spr_height, uint color )
{
    if( !SpritesCanDraw || !spr_id )
        return;
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return;
    SprMngr.DrawSpritePattern( spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ), x, y, w, h, spr_width, spr_height, color );
}

void FOMapper::SScriptFunc::Global_DrawSpriteSize( uint spr_id, int spr_index, int x, int y, int w, int h, bool scratch, bool center [[maybe_unused]], uint color )
{
    if( !SpritesCanDraw || !spr_id )
        return;
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return;
    SprMngr.DrawSpriteSize( spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ), x, y, (float)w, (float)h, scratch, true, color );
}

void FOMapper::SScriptFunc::Global_DrawSpriteSizeOffs( uint spr_id, int spr_index, int x, int y, int w, int h, bool scratch, bool center [[maybe_unused]], uint color, bool offs )
{
    if( !SpritesCanDraw || !spr_id )
        return;
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return;
    uint spr_id_ = (spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ) );
    if( offs )
    {
        SpriteInfo* si = SprMngr.GetSpriteInfo( spr_id_ );
        if( !si )
            return;
        x += si->OffsX;
        y += si->OffsY;
    }
    SprMngr.DrawSpriteSize( spr_id_, x, y, (float)w, (float)h, scratch, true, color );
}

void FOMapper::SScriptFunc::Global_DrawText( ScriptString& text, int x, int y, int w, int h, uint color, int font, int flags )
{
    if( !SpritesCanDraw )
        return;
    if( !w && x < GameOpt.ScreenWidth )
        w = GameOpt.ScreenWidth - x;
    if( !h && y < GameOpt.ScreenHeight )
        h = GameOpt.ScreenHeight - y;
    SprMngr.DrawStr( Rect( x, y, x + w, y + h ), text.c_str(), flags, color, font );
}

void FOMapper::SScriptFunc::Global_DrawPrimitive( int primitive_type, ScriptArray& data )
{
    if( !SpritesCanDraw )
        return;

    if( primitive_type < DRAW_PRIMITIVE_POINTLIST || primitive_type > DRAW_PRIMITIVE_TRIANGLEFAN )
        return;

    static PointVec points;
    int             size = data.GetSize() / 3;
    points.resize( size );

    for( int i = 0; i < size; i++ )
    {
        PrepPoint& pp = points[i];
        pp.PointX = PrepPoint::Pixel( *(int*)data.At( i * 3 ) );
        pp.PointY = PrepPoint::Pixel( *(int*)data.At( i * 3 + 1 ) );
        pp.PointColor = *(int*)data.At( i * 3 + 2 );
        pp.PointOffsX = NULL;
        pp.PointOffsY = NULL;
    }

    SprMngr.DrawPoints( points, primitive_type );
}

void FOMapper::SScriptFunc::Global_DrawMapSprite( uint16 hx, uint16 hy, uint16 proto_id, uint spr_id, int spr_index, int ox, int oy )
{
    if( !Self->HexMngr.SpritesCanDrawMap )
        return;
    if( !Self->HexMngr.GetHexToDraw( hx, hy ) )
        return;

    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return;

    ProtoItem* proto_item = ItemMngr.GetProtoItem( proto_id );
    bool       is_flat = (proto_item ? FLAG( proto_item->Flags, ITEM_FLAG_FLAT ) : false);
    bool       is_item = (proto_item ? proto_item->IsItem() : false);

    bool       no_light = (is_flat && !is_item);

    Field&     f = Self->HexMngr.GetField( hx, hy );
    Sprites&   tree = Self->HexMngr.GetDrawTree();
    Sprite&    spr = tree.InsertSprite( is_flat ? (is_item ? DRAW_ORDER_FLAT_ITEM : DRAW_ORDER_FLAT_SCENERY) : (is_item ? DRAW_ORDER_ITEM : DRAW_ORDER_SCENERY),
                                        hx, hy + (proto_item ? proto_item->DrawOrderOffsetHexY : 0), 0,
                                        f.ScrX + HEX_OX + ox, f.ScrY + HEX_OY + oy, spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ),
                                        NULL, NULL, NULL, NULL, NULL, NULL );
    if( !no_light )
        spr.SetLight( Self->HexMngr.GetLightHex( 0, 0 ), Self->HexMngr.GetMaxHexX(), Self->HexMngr.GetMaxHexY() );

    if( proto_item )
    {
        if( !is_flat && !proto_item->DisableEgg )
        {
            int egg_type = 0;
            switch( proto_item->Corner )
            {
                case CORNER_SOUTH:
                    egg_type = EGG_X_OR_Y;
                    break;
                case CORNER_NORTH:
                    egg_type = EGG_X_AND_Y;
                    break;
                case CORNER_EAST_WEST:
                case CORNER_WEST:
                    egg_type = EGG_Y;
                    break;
                default:
                    egg_type = EGG_X;
                    break;                              // CORNER_NORTH_SOUTH, CORNER_EAST
            }
            spr.SetEgg( egg_type );
        }

        if( FLAG( proto_item->Flags, ITEM_FLAG_COLORIZE ) )
        {
            spr.SetAlpha( ( (uint8*)&proto_item->LightColor ) + 3 );
            spr.SetColor( proto_item->LightColor & 0xFFFFFF );
        }

        if( FLAG( proto_item->Flags, ITEM_FLAG_BAD_ITEM ) )
            spr.SetContour( CONTOUR_RED );
    }
}

void FOMapper::SScriptFunc::Global_DrawCritter2d( uint crtype, uint anim1, uint anim2, uint8 dir, int l, int t, int r, int b, bool scratch, bool center, uint color )
{
    if( CritType::IsEnabled( crtype ) )
    {
        AnyFrames* anim = ResMngr.GetCrit2dAnim( crtype, anim1, anim2, dir );
        if( anim )
            SprMngr.DrawSpriteSize( anim->Ind[0], l, t, (float)(r - l), (float)(b - t), scratch, center, color ? color : COLOR_IFACE );
    }
}

Animation3dVec DrawCritter3dAnim;
UIntVec        DrawCritter3dCrType;
BoolVec        DrawCritter3dFailToLoad;
int            DrawCritter3dLayers[LAYERS3D_COUNT];
void FOMapper::SScriptFunc::Global_DrawCritter3d( uint instance, uint crtype, uint anim1, uint anim2, ScriptArray* layers, ScriptArray* position, uint color )
{
    // x y
    // rx ry rz
    // sx sy sz
    // speed
    // stencil l t r b
    if( CritType::IsEnabled( crtype ) )
    {
        if( instance >= DrawCritter3dAnim.size() )
        {
            DrawCritter3dAnim.resize( instance + 1 );
            DrawCritter3dCrType.resize( instance + 1 );
            DrawCritter3dFailToLoad.resize( instance + 1 );
        }

        if( DrawCritter3dFailToLoad[instance] && DrawCritter3dCrType[instance] == crtype )
            return;

        Animation3d*& anim = DrawCritter3dAnim[instance];
        if( !anim || DrawCritter3dCrType[instance] != crtype )
        {
            if( anim )
                SprMngr.FreePure3dAnimation( anim );
            char fname[MAX_FOPATH];
            Str::Format( fname, "%s.fo3d", CritType::GetName( crtype ) );
            anim = SprMngr.LoadPure3dAnimation( fname, PATH_ART_CRITTERS );
            DrawCritter3dCrType[instance] = crtype;
            DrawCritter3dFailToLoad[instance] = false;

            if( !anim )
            {
                DrawCritter3dFailToLoad[instance] = true;
                return;
            }
            anim->EnableShadow( false );
            anim->SetTimer( false );
        }

        uint  count = (position ? position->GetSize() : 0);
        float x = (count > 0 ? *(float*)position->At( 0 ) : 0.0f);
        float y = (count > 1 ? *(float*)position->At( 1 ) : 0.0f);
        float rx = (count > 2 ? *(float*)position->At( 2 ) : 0.0f);
        float ry = (count > 3 ? *(float*)position->At( 3 ) : 0.0f);
        float rz = (count > 4 ? *(float*)position->At( 4 ) : 0.0f);
        float sx = (count > 5 ? *(float*)position->At( 5 ) : 1.0f);
        float sy = (count > 6 ? *(float*)position->At( 6 ) : 1.0f);
        float sz = (count > 7 ? *(float*)position->At( 7 ) : 1.0f);
        float speed = (count > 8 ? *(float*)position->At( 8 ) : 1.0f);
        // 9 reserved
        float stl = (count > 10 ? *(float*)position->At( 10 ) : 0.0f);
        float stt = (count > 11 ? *(float*)position->At( 11 ) : 0.0f);
        float str = (count > 12 ? *(float*)position->At( 12 ) : 0.0f);
        float stb = (count > 13 ? *(float*)position->At( 13 ) : 0.0f);

        memzero( DrawCritter3dLayers, sizeof(DrawCritter3dLayers) );
        for( uint i = 0, j = (layers ? layers->GetSize() : 0); i < j && i < LAYERS3D_COUNT; i++ )
            DrawCritter3dLayers[i] = *(int*)layers->At( i );

        anim->SetRotation( rx * PI_VALUE / 180.0f, ry * PI_VALUE / 180.0f, rz * PI_VALUE / 180.0f );
        anim->SetScale( sx, sy, sz );
        anim->SetSpeed( speed );
        anim->SetAnimation( anim1, anim2, DrawCritter3dLayers, 0 );
        RectF r = RectF( stl, stt, str, stb );
        SprMngr.Draw3d( (int)x, (int)y, 1.0f, anim, stl < str && stt < stb ? &r : NULL, color ? color : COLOR_IFACE );
    }
}
