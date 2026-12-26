#include "Core.h"

#include "FL/Fl.H"
#include "FL/x.H"

#include "App.h"
#include "Client.h"
#include "ClientScriptError.h"
#include "CritterType.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "GraphicLoader.h"
#include "ItemManager.h"
#include "Keyboard.h"
#include "ResourceManager.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "SoundManager.h"
#include "Text.h"
#include "Timer.h"
#include "Utils.h"
#include "Window.h"

using namespace std;

void FOClient::SScriptFunc::Global_FlushScreen( uint from_color, uint to_color, uint ms )
{
    Self->ScreenFade( ms, from_color, to_color, true );
}

void FOClient::SScriptFunc::Global_QuakeScreen( uint noise, uint ms )
{
    Self->ScreenQuake( noise, ms );
}

bool FOClient::SScriptFunc::Global_PlaySound( ScriptString& sound_name )
{
    return SndMngr.PlaySound( sound_name.c_str() );
}

bool FOClient::SScriptFunc::Global_PlaySoundType( uint8 sound_type, uint8 sound_type_ext, uint8 sound_id, uint8 sound_id_ext )
{
    return SndMngr.PlaySoundType( sound_type, sound_type_ext, sound_id, sound_id_ext );
}

bool FOClient::SScriptFunc::Global_PlayMusic( ScriptString& music_name, uint pos, uint repeat )
{
    return SndMngr.PlayMusic( music_name.c_str(), pos, repeat );
}

void FOClient::SScriptFunc::Global_PlayVideo( ScriptString& video_name, bool can_stop )
{
    SndMngr.StopMusic();
    Self->AddVideo( video_name.c_str(), can_stop, true );
}

bool FOClient::SScriptFunc::Global_IsTurnBased()
{
    return Self->HexMngr.IsMapLoaded() && Self->IsTurnBased;
}

uint FOClient::SScriptFunc::Global_GetTurnBasedTime()
{
    if( Self->HexMngr.IsMapLoaded() && Self->IsTurnBased && Self->TurnBasedTime > Timer::GameTick() )
        return Self->TurnBasedTime - Timer::GameTick();
    return 0;
}

uint16 FOClient::SScriptFunc::Global_GetCurrentMapPid()
{
    if( !Self->HexMngr.IsMapLoaded() )
        return 0;
    return Self->HexMngr.GetCurPidMap();
}

bool FOClient::SScriptFunc::Global_AppendIfaceIni( ScriptString& ini_name )
{
    return Self->AppendIfaceIni( ini_name.c_str() );
}

ScriptString* FOClient::SScriptFunc::Global_GetIfaceIniStr( ScriptString& key )
{
    char* big_buf = Str::GetBigBuf();
    if( Self->IfaceIni.GetStr( key.c_str(), "", big_buf ) )
        return new ScriptString( big_buf );
    return new ScriptString( "" );
}

bool FOClient::SScriptFunc::Global_Load3dFile( ScriptString& fname, int path_type )
{
    char fname_[MAX_FOPATH];
    Str::Copy( fname_, FileManager::GetPath( path_type ) );
    Str::Append( fname_, fname.c_str() );
    Animation3dEntity* entity = Animation3dEntity::GetEntity( fname_ );
    return entity != NULL;
}

void FOClient::SScriptFunc::Global_WaitPing()
{
    Self->WaitPing();
}

bool FOClient::SScriptFunc::Global_LoadFont( int font_index, ScriptString& font_fname )
{
    if( font_fname.c_str()[0] == '*' )
        return SprMngr.LoadFontFO( font_index, font_fname.c_str() + 1 );
    return SprMngr.LoadFontBMF( font_index, font_fname.c_str() );
}

void FOClient::SScriptFunc::Global_SetDefaultFont( int font, uint color )
{
    SprMngr.SetDefaultFont( font, color );
}

bool FOClient::SScriptFunc::Global_SetEffect( int effect_type, int effect_subtype, ScriptString* effect_name, ScriptString* effect_defines )
{
    // Effect types
    #define EFFECT_2D_GENERIC                (0x00000001)   // Subtype can be item id, zero for all items
    #define EFFECT_2D_CRITTER                (0x00000002)   // Subtype can be critter id, zero for all critters
    #define EFFECT_2D_TILE                   (0x00000004)
    #define EFFECT_2D_ROOF                   (0x00000008)
    #define EFFECT_2D_RAIN                   (0x00000010)
    #define EFFECT_3D_SIMPLE                 (0x00000100)   // Only for OpenGL
    #define EFFECT_3D_SIMPLE_SHADOW          (0x00000200)   // Only for OpenGL
    #define EFFECT_3D_SKINNED                (0x00000400)
    #define EFFECT_3D_SKINNED_SHADOW         (0x00000800)   // Only for OpenGL
    #define EFFECT_INTERFACE_BASE            (0x00001000)
    #define EFFECT_INTERFACE_CONTOUR         (0x00002000)   // Only for OpenGL
    #define EFFECT_FONT                      (0x00010000)   // Subtype is FONT_*, -1 default for all fonts
    #define EFFECT_PRIMITIVE_GENERIC         (0x00100000)
    #define EFFECT_PRIMITIVE_LIGHT           (0x00200000)
    #define EFFECT_FLUSH_RENDER_TARGET       (0x01000000)   // Only for OpenGL
    #define EFFECT_FLUSH_RENDER_TARGET_MS    (0x02000000)   // Multisample, Only for OpenGL
    #define EFFECT_FLUSH_PRIMITIVE           (0x04000000)   // Only for OpenGL
    #define EFFECT_FLUSH_MAP                 (0x08000000)   // Only for OpenGL

    Effect* effect = NULL;
    if( effect_name && effect_name->length() )
    {
        bool use_in_2d = !(effect_type & (EFFECT_3D_SIMPLE | EFFECT_3D_SKINNED) );
        effect = GraphicLoader::LoadEffect( effect_name->c_str(), use_in_2d, effect_defines ? effect_defines->c_str() : NULL );
        if( !effect )
            SCRIPT_ERROR_R0( "Effect not found or have some errors, see log file." );
    }

    if( effect_type & EFFECT_2D_GENERIC && effect_subtype != 0 )
    {
        ItemHex* item = Self->GetItem( (uint)effect_subtype );
        if( item )
            item->DrawEffect = (effect ? effect : Effect::Generic);
    }
    if( effect_type & EFFECT_2D_CRITTER && effect_subtype != 0 )
    {
        CritterCl* cr = Self->GetCritter( (uint)effect_subtype );
        if( cr )
            cr->DrawEffect = (effect ? effect : Effect::Critter);
    }

    if( effect_type & EFFECT_2D_GENERIC && effect_subtype == 0 )
        *Effect::Generic = (effect ? *effect : *Effect::GenericDefault);
    if( effect_type & EFFECT_2D_CRITTER && effect_subtype == 0 )
        *Effect::Critter = (effect ? *effect : *Effect::CritterDefault);
    if( effect_type & EFFECT_2D_TILE )
        *Effect::Tile = (effect ? *effect : *Effect::TileDefault);
    if( effect_type & EFFECT_2D_ROOF )
        *Effect::Roof = (effect ? *effect : *Effect::RoofDefault);
    if( effect_type & EFFECT_2D_RAIN )
        *Effect::Rain = (effect ? *effect : *Effect::RainDefault);

    if( effect_type & EFFECT_3D_SIMPLE )
        *Effect::Simple3d = (effect ? *effect : *Effect::Simple3dDefault);
    if( effect_type & EFFECT_3D_SIMPLE_SHADOW )
        *Effect::Simple3dShadow = (effect ? *effect : *Effect::Simple3dShadowDefault);
    if( effect_type & EFFECT_3D_SKINNED )
        *Effect::Skinned3d = (effect ? *effect : *Effect::Skinned3dDefault);
    if( effect_type & EFFECT_3D_SKINNED_SHADOW )
        *Effect::Skinned3dShadow = (effect ? *effect : *Effect::Skinned3dShadowDefault);

    if( effect_type & EFFECT_INTERFACE_BASE )
        *Effect::Iface = (effect ? *effect : *Effect::IfaceDefault);
    if( effect_type & EFFECT_INTERFACE_CONTOUR )
        *Effect::Contour = (effect ? *effect : *Effect::ContourDefault);

    if( effect_type & EFFECT_FONT && effect_subtype == -1 )
        *Effect::Font = (effect ? *effect : *Effect::ContourDefault);
    if( effect_type & EFFECT_FONT && effect_subtype >= 0 )
        SprMngr.SetFontEffect( effect_subtype, effect );

    if( effect_type & EFFECT_PRIMITIVE_GENERIC )
        *Effect::Primitive = (effect ? *effect : *Effect::PrimitiveDefault);
    if( effect_type & EFFECT_PRIMITIVE_LIGHT )
        *Effect::Light = (effect ? *effect : *Effect::LightDefault);

    if( effect_type & EFFECT_FLUSH_RENDER_TARGET )
        *Effect::FlushRenderTarget = (effect ? *effect : *Effect::FlushRenderTargetDefault);
    if( effect_type & EFFECT_FLUSH_RENDER_TARGET_MS )
        *Effect::FlushRenderTargetMS = (effect ? *effect : *Effect::FlushRenderTargetMSDefault);
    if( effect_type & EFFECT_FLUSH_PRIMITIVE )
        *Effect::FlushPrimitive = (effect ? *effect : *Effect::FlushPrimitiveDefault);
    if( effect_type & EFFECT_FLUSH_MAP )
        *Effect::FlushMap = (effect ? *effect : *Effect::FlushMapDefault);

    return true;
}

void FOClient::SScriptFunc::Global_RefreshMap( bool only_tiles, bool only_roof, bool only_light )
{
    if( Self->HexMngr.IsMapLoaded() )
    {
        if( only_tiles )
            Self->HexMngr.RebuildTiles();
        else if( only_roof )
            Self->HexMngr.RebuildRoof();
        else if( only_light )
            Self->HexMngr.RebuildLight();
        else
            Self->HexMngr.RefreshMap();
    }
}

void FOClient::SScriptFunc::Global_MouseClick( int x, int y, int button, int cursor )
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

void FOClient::SScriptFunc::Global_KeyboardPress( uint8 key1, uint8 key2, ScriptString* key1_text, ScriptString* key2_text )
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
}

void FOClient::SScriptFunc::Global_SetRainAnimation( ScriptString* fall_anim_name, ScriptString* drop_anim_name )
{
    Self->HexMngr.SetRainAnimation( fall_anim_name ? fall_anim_name->c_str() : NULL, drop_anim_name ? drop_anim_name->c_str() : NULL );
}

void FOClient::SScriptFunc::Global_SetZoom( float zoom )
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

uint FOClient::SScriptFunc::Global_LoadSprite( ScriptString& spr_name, int path_index )
{
    if( path_index >= PATH_LIST_COUNT )
        SCRIPT_ERROR_R0( "Invalid path index arg." );
    return Self->AnimLoad( spr_name.c_str(), path_index, RES_SCRIPT );
}

uint FOClient::SScriptFunc::Global_LoadSpriteHash( uint name_hash, uint8 dir )
{
    return Self->AnimLoad( name_hash, dir, RES_SCRIPT );
}

int FOClient::SScriptFunc::Global_GetSpriteWidth( uint spr_id, int spr_index )
{
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return 0;
    SpriteInfo* si = SprMngr.GetSpriteInfo( spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ) );
    if( !si )
        return 0;
    return si->Width;
}

int FOClient::SScriptFunc::Global_GetSpriteHeight( uint spr_id, int spr_index )
{
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return 0;
    SpriteInfo* si = SprMngr.GetSpriteInfo( spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ) );
    if( !si )
        return 0;
    return si->Height;
}

uint FOClient::SScriptFunc::Global_GetSpriteCount( uint spr_id )
{
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    return anim ? anim->CntFrm : 0;
}

void FOClient::SScriptFunc::Global_GetTextInfo( ScriptString& text, int w, int h, int font, int flags, int& tw, int& th, int& lines )
{
    SprMngr.GetTextInfo( w, h, text.c_str(), font, flags, tw, th, lines );
}

void FOClient::SScriptFunc::Global_DrawSprite( uint spr_id, int spr_index, int x, int y, uint color )
{
    if( !SpritesCanDraw || !spr_id )
        return;
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return;
    SprMngr.DrawSprite( spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ), x, y, color );
}

void FOClient::SScriptFunc::Global_DrawSpriteOffs( uint spr_id, int spr_index, int x, int y, uint color, bool offs )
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

void FOClient::SScriptFunc::Global_DrawSpritePattern( uint spr_id, int spr_index, int x, int y, int w, int h, int spr_width, int spr_height, uint color )
{
    if( !SpritesCanDraw || !spr_id )
        return;
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return;
    SprMngr.DrawSpritePattern( spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ), x, y, w, h, spr_width, spr_height, color );
}

void FOClient::SScriptFunc::Global_DrawSpriteSize( uint spr_id, int spr_index, int x, int y, int w, int h, bool scratch, bool center, uint color )
{
    if( !SpritesCanDraw || !spr_id )
        return;
    AnyFrames* anim = Self->AnimGetFrames( spr_id );
    if( !anim || spr_index >= (int)anim->GetCnt() )
        return;
    SprMngr.DrawSpriteSize( spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ), x, y, (float)w, (float)h, scratch, center, color );
}

void FOClient::SScriptFunc::Global_DrawSpriteSizeOffs( uint spr_id, int spr_index, int x, int y, int w, int h, bool scratch, bool center, uint color, bool offs )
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
    SprMngr.DrawSpriteSize( spr_id_, x, y, (float)w, (float)h, scratch, center, color );
}

void FOClient::SScriptFunc::Global_DrawText( ScriptString& text, int x, int y, int w, int h, uint color, int font, int flags )
{
    if( !SpritesCanDraw )
        return;
    if( !w && x < GameOpt.ScreenWidth )
        w = GameOpt.ScreenWidth - x;
    if( !h && y < GameOpt.ScreenHeight )
        h = GameOpt.ScreenHeight - y;
    Rect r = Rect( x, y, x + w, y + h );
    SprMngr.DrawStr( r, text.c_str(), flags, color, font );
}

void FOClient::SScriptFunc::Global_DrawPrimitive( int primitive_type, ScriptArray& data )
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

void FOClient::SScriptFunc::Global_DrawMapSprite( uint16 hx, uint16 hy, uint16 proto_id, uint spr_id, int spr_index, int ox, int oy )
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
                                        f.ScrX + HEX_OX + ox, f.ScrY + HEX_OY + oy, spr_index < 0 ? anim->GetCurSprId() : anim->GetSprId( spr_index ), NULL, NULL, NULL, NULL, NULL, NULL );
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

void FOClient::SScriptFunc::Global_DrawCritter2d( uint crtype, uint anim1, uint anim2, uint8 dir, int l, int t, int r, int b, bool scratch, bool center, uint color )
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
void FOClient::SScriptFunc::Global_DrawCritter3d( uint instance, uint crtype, uint anim1, uint anim2, ScriptArray* layers, ScriptArray* position, uint color )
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
