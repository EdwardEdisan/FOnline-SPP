#include "Core.h"

#include <limits>
#include <type_traits>

#include "ConstantsManager.h"
#include "CritterType.h"
#include "GameOptions.h"
#include "ItemManager.h"
#include "Keyboard.h"
#include "Mapper.h"
#include "ResourceManager.h"
#include "Text.h"

using namespace std;

void FOMapper::ObjDraw()
{
    if( !ObjVisible )
        return;
    if( SelectedObj.empty() )
        return;

    SelMapObj& so = SelectedObj[0];
    MapObject* o = SelectedObj[0].MapObj;
    if( IntMode == INT_MODE_INCONT && InContObject )
        o = InContObject;

    ProtoItem* proto = NULL;
    if( o->MapObjType != MAP_OBJECT_CRITTER )
        proto = ItemMngr.GetProtoItem( o->ProtoId );

    int w = ObjWWork[2] - ObjWWork[0];
    int h = ObjWWork[3] - ObjWWork[1];
    int x = ObjWWork[0] + ObjX;
    int y = ObjWWork[1] + ObjY;

    SprMngr.DrawSprite( ObjWMainPic, ObjX, ObjY );
    if( ObjToAll )
        SprMngr.DrawSprite( ObjPBToAllDn, ObjBToAll[0] + ObjX, ObjBToAll[1] + ObjY );

    if( proto )
    {
        AnyFrames* anim = ResMngr.GetItemAnim( o->MItem.PicMapHash ? o->MItem.PicMapHash : proto->PicMap, o->Dir );
        if( !anim )
            anim = ItemHex::DefaultAnim;
        SprMngr.DrawSpriteSize( anim->GetCurSprId(), x + w - ProtoWidth, y, (float)ProtoWidth, (float)ProtoWidth, false, true );

        if( proto->IsItem() )
        {
            AnyFrames* itemAnim = ResMngr.GetInvAnim( o->MItem.PicInvHash ? o->MItem.PicInvHash : proto->PicInv );
            if( itemAnim )
                SprMngr.DrawSpriteSize( itemAnim->GetCurSprId(), x + w - ProtoWidth, y + ProtoWidth, (float)ProtoWidth, (float)ProtoWidth, false, true );
        }
    }

    int  step = DRAW_NEXT_HEIGHT;
    uint col = COLOR_TEXT;


// ====================================================================================
    #define DRAW_COMPONENT( name, val, unsign, cnst )                                                                     \
        do {                                                                                                              \
            char str_[256];                                                                                               \
            col = COLOR_TEXT;                                                                                             \
            if( ObjCurLine == (y - ObjWWork[1] - ObjY) / DRAW_NEXT_HEIGHT )                                               \
                col = COLOR_TEXT_RED;                                                                                     \
            if( (cnst) == true )                                                                                          \
                col = COLOR_TEXT_WHITE;                                                                                   \
            Str::Copy( str_, name );                                                                                      \
            Str::Append( str_, "...................................................." );                                  \
            SprMngr.DrawStr( Rect( Rect( x, y, x + w / 3, y + h ), 0, 0 ), str_, FONT_FLAG_NOBREAK, col );                \
            (unsign == true) ? Str::Format( str_, "%u (0x%0X)", val, val ) : Str::Format( str_, "%d (0x%0X)", val, val ); \
            SprMngr.DrawStr( Rect( Rect( x + w / 3, y, x + w, y + h ), 0, 0 ), str_, FONT_FLAG_NOBREAK, col );            \
            y += step;                                                                                                    \
        } while( 0 )
    #define DRAW_COMPONENT_TEXT( name, text, cnst )                                                            \
        do {                                                                                                   \
            char str_[256];                                                                                    \
            col = COLOR_TEXT;                                                                                  \
            if( ObjCurLine == (y - ObjWWork[1] - ObjY) / DRAW_NEXT_HEIGHT )                                    \
                col = COLOR_TEXT_RED;                                                                          \
            if( (cnst) == true )                                                                               \
                col = COLOR_TEXT_WHITE;                                                                        \
            Str::Copy( str_, name );                                                                           \
            Str::Append( str_, "...................................................." );                       \
            SprMngr.DrawStr( Rect( Rect( x, y, x + w / 3, y + h ), 0, 0 ), str_, FONT_FLAG_NOBREAK, col );     \
            Str::Copy( str_, text ? text : "" );                                                               \
            SprMngr.DrawStr( Rect( Rect( x + w / 3, y, x + w, y + h ), 0, 0 ), str_, FONT_FLAG_NOBREAK, col ); \
            y += step;                                                                                         \
        } while( 0 )
// ====================================================================================

    if( so.MapNpc )
    {
        DRAW_COMPONENT_TEXT( "Name", CritType::GetName( so.MapNpc->GetCrType() ), true );         // 0
        DRAW_COMPONENT_TEXT( "Type", Str::FormatBuf( "Type %u", so.MapNpc->GetCrType() ), true ); // 1
    }
    else if( so.MapItem && proto )
    {
        DRAW_COMPONENT_TEXT( "PicMap", Str::GetName( proto->PicMap ), true );                   // 0
        DRAW_COMPONENT_TEXT( "PicInv", Str::GetName( proto->PicInv ), true );                   // 1
    }

    if( o->MapObjType == MAP_OBJECT_CRITTER )
        DRAW_COMPONENT_TEXT( "MapObjType", "Critter", true );                               // 2
    if( o->MapObjType == MAP_OBJECT_ITEM )
        DRAW_COMPONENT_TEXT( "MapObjType", "Item", true );                                  // 2
    if( o->MapObjType == MAP_OBJECT_SCENERY )
        DRAW_COMPONENT_TEXT( "MapObjType", "Scenery", true );                               // 2
    DRAW_COMPONENT( "ProtoId", o->ProtoId, true, true );                                    // 3
    DRAW_COMPONENT( "MapX", o->MapX, true, true );                                          // 4
    DRAW_COMPONENT( "MapY", o->MapY, true, true );                                          // 5
    DRAW_COMPONENT( "Dir", o->Dir, false, o->MapObjType == MAP_OBJECT_CRITTER );            // 6
    DRAW_COMPONENT_TEXT( "ScriptName", o->ScriptName, false );                              // 7
    DRAW_COMPONENT_TEXT( "FuncName", o->FuncName, false );                                  // 8
    DRAW_COMPONENT( "LightIntensity", o->LightIntensity, false, false );                    // 9
    DRAW_COMPONENT( "LightDistance", o->LightDistance, true, false );                       // 10
    DRAW_COMPONENT( "LightColor", o->LightColor, true, false );                             // 11
    DRAW_COMPONENT( "LightDirOff", o->LightDirOff, true, false );                           // 12
    DRAW_COMPONENT( "LightDay", o->LightDay, true, false );                                 // 13
    y += step;                                                                              // 14

    if( o->MapObjType == MAP_OBJECT_CRITTER )
    {
        DRAW_COMPONENT( "Cond", o->MCritter.Cond, true, false );                                // 15
        DRAW_COMPONENT( "Anim1", o->MCritter.Anim1, true, false );                              // 16
        DRAW_COMPONENT( "Anim2", o->MCritter.Anim2, true, false );                              // 17
        for( int i = 0; i < MAPOBJ_CRITTER_PARAMS; i++ )                                        // 18..57
        {
            if( o->MCritter.ParamIndex[i] >= 0 && o->MCritter.ParamIndex[i] < MAX_PARAMS )
            {
                const char* param_name = ConstantsManager::GetParamName( o->MCritter.ParamIndex[i] );
                DRAW_COMPONENT( param_name ? param_name : "???", o->MCritter.ParamValue[i], false, false );
            }
        }
    }
    else if( o->MapObjType == MAP_OBJECT_ITEM || o->MapObjType == MAP_OBJECT_SCENERY )
    {
        DRAW_COMPONENT( "OffsetX", o->MItem.OffsetX, false, false );                             // 15
        DRAW_COMPONENT( "OffsetY", o->MItem.OffsetY, false, false );                             // 16
        DRAW_COMPONENT( "AnimStayBegin", o->MItem.AnimStayBegin, true, false );                  // 17
        DRAW_COMPONENT( "AnimStayEnd", o->MItem.AnimStayEnd, true, false );                      // 18
        DRAW_COMPONENT( "AnimWaitTime", o->MItem.AnimWait, true, false );                        // 19
        DRAW_COMPONENT_TEXT( "PicMap", o->RunTime.PicMapName, false );                           // 20
        DRAW_COMPONENT_TEXT( "PicInv", o->RunTime.PicInvName, false );                           // 21
        DRAW_COMPONENT( "InfoOffset", o->MItem.InfoOffset, true, false );                        // 22
        y += step;                                                                               // 23

        if( o->MapObjType == MAP_OBJECT_ITEM )
        {
            DRAW_COMPONENT( "TrapValue", o->MItem.TrapValue, false, false );                             // 24
            DRAW_COMPONENT( "Value0", o->MItem.Val[0], false, false );                                   // 25
            DRAW_COMPONENT( "Value1", o->MItem.Val[1], false, false );                                   // 26
            DRAW_COMPONENT( "Value2", o->MItem.Val[2], false, false );                                   // 27
            DRAW_COMPONENT( "Value3", o->MItem.Val[3], false, false );                                   // 28
            DRAW_COMPONENT( "Value4", o->MItem.Val[4], false, false );                                   // 29

            if( proto->Stackable )
            {
                DRAW_COMPONENT( "Count", o->MItem.Count, true, false );                                      // 30
            }
            else
            {
                y += step;                                                                                   // 30
            }

            if( proto->Deteriorable )
            {
                DRAW_COMPONENT( "BrokenFlags", o->MItem.BrokenFlags, true, false );                          // 31
                DRAW_COMPONENT( "BrokenCount", o->MItem.BrokenCount, true, false );                          // 32
                DRAW_COMPONENT( "Deterioration", o->MItem.Deterioration, true, false );                      // 33
            }
            else
            {
                y += step;                                                                                   // 31
                y += step;                                                                                   // 32
                y += step;                                                                                   // 33
            }

            switch( proto->Type )
            {
                case ITEM_TYPE_WEAPON:
                    if( !proto->Weapon_MaxAmmoCount )
                        break;
                    DRAW_COMPONENT( "AmmoPid", o->MItem.AmmoPid, true, false );                              // 34
                    DRAW_COMPONENT( "AmmoCount", o->MItem.AmmoCount, true, false );                          // 35
                    break;
                case ITEM_TYPE_KEY:
                    DRAW_COMPONENT( "LockerDoorId", o->MItem.LockerDoorId, true, false );                    // 34
                    break;
                case ITEM_TYPE_CONTAINER:
                case ITEM_TYPE_DOOR:
                    DRAW_COMPONENT( "LockerDoorId", o->MItem.LockerDoorId, true, false );                    // 34
                    DRAW_COMPONENT( "LockerCondition", o->MItem.LockerCondition, true, false );              // 35
                    DRAW_COMPONENT( "LockerComplexity", o->MItem.LockerComplexity, true, false );            // 36
                    break;
                default:
                    break;
            }
        }
        else if( o->MapObjType == MAP_OBJECT_SCENERY )
        {
            DRAW_COMPONENT( "SpriteCut", o->MScenery.SpriteCut, false, false );                          // 24

            if( proto->Type == ITEM_TYPE_GRID )
            {
                DRAW_COMPONENT( "ToMapPid", o->MScenery.ToMapPid, true, false );                             // 25
                if( o->ProtoId == SP_GRID_ENTIRE )
                    DRAW_COMPONENT( "EntireNumber", o->MScenery.ToEntire, true, false );                     // 26
                else
                    DRAW_COMPONENT( "ToEntire", o->MScenery.ToEntire, true, false );                         // 26
                DRAW_COMPONENT( "ToDir", o->MScenery.ToDir, true, false );                                   // 27
            }
            else if( proto->Type == ITEM_TYPE_GENERIC )
            {
                DRAW_COMPONENT( "ParamsCount", o->MScenery.ParamsCount, true, false );                       // 25
                DRAW_COMPONENT( "Parameter0", o->MScenery.Param[0], false, false );                          // 26
                DRAW_COMPONENT( "Parameter1", o->MScenery.Param[1], false, false );                          // 27
                DRAW_COMPONENT( "Parameter2", o->MScenery.Param[2], false, false );                          // 28
                DRAW_COMPONENT( "Parameter3", o->MScenery.Param[3], false, false );                          // 29
                DRAW_COMPONENT( "Parameter4", o->MScenery.Param[4], false, false );                          // 30
                if( o->ProtoId == SP_SCEN_TRIGGER )
                {
                    DRAW_COMPONENT( "TriggerNum", o->MScenery.TriggerNum, true, false );                     // 31
                }
                else
                {
                    DRAW_COMPONENT( "CanUse", o->MScenery.CanUse, true, false );                                 // 31
                    DRAW_COMPONENT( "CanTalk", o->MScenery.CanTalk, true, false );                               // 32
                }
            }
        }
    }
}

void FOMapper::ObjKeyDown( uint8 dik, const char* dik_text )
{
    if( !ObjVisible )
        return;
    if( ConsoleEdit )
        return;
    if( SelectedObj.empty() )
        return;

    HexMngr.RebuildLight();

    if( IntMode == INT_MODE_INCONT && InContObject )
    {
        ObjKeyDownA( InContObject, dik, dik_text );
        return;
    }

    MapObject* o = SelectedObj[0].MapObj;
    ProtoItem* proto = ItemMngr.GetProtoItem( o->ProtoId );
    for( uint i = 0, j = ObjToAll ? (uint)SelectedObj.size() : 1; i < j; i++ )  // At least one time
    {
        MapObject* o2 = SelectedObj[i].MapObj;
        ProtoItem* proto2 = ItemMngr.GetProtoItem( o2->ProtoId );

        if( o->MapObjType == o2->MapObjType && (o->MapObjType == MAP_OBJECT_CRITTER || (proto && proto2 && proto->Type == proto2->Type) ) )
        {
            ObjKeyDownA( o2, dik, dik_text );

            if( SelectedObj[i].IsItem() )
                HexMngr.AffectItem( o2, SelectedObj[i].MapItem );
            else if( SelectedObj[i].IsNpc() )
                HexMngr.AffectCritter( o2, SelectedObj[i].MapNpc );
        }
    }
}

void FOMapper::ObjKeyDownA( MapObject* o, uint8 dik, const char* dik_text )
{
    char*      val_c = NULL;
    uint8*     val_b = NULL;
    short*     val_s = NULL;
    uint16*    val_w = NULL;
    uint*      val_dw = NULL;
    int*       val_i = NULL;
    bool*      val_bool = NULL;

    ProtoItem* proto = (o->MapObjType != MAP_OBJECT_CRITTER ? ItemMngr.GetProtoItem( o->ProtoId ) : NULL);
    if( o->MapObjType != MAP_OBJECT_CRITTER && !proto )
        return;

    if( o->MapObjType == MAP_OBJECT_CRITTER && ObjCurLine >= 18 && ObjCurLine <= 18 + MAPOBJ_CRITTER_PARAMS - 1 )
    {
        int pos = ObjCurLine - 18;
        for( int i = 0; i < MAPOBJ_CRITTER_PARAMS; i++ )
        {
            if( o->MCritter.ParamIndex[i] >= 0 && o->MCritter.ParamIndex[i] < MAX_PARAMS )
            {
                if( !pos )
                {
                    val_i = &o->MCritter.ParamValue[i];
                    break;
                }
                pos--;
            }
        }
    }

    switch( ObjCurLine )
    {
        case 6:
            if( o->MapObjType != MAP_OBJECT_CRITTER )
                val_s = &o->Dir;
            break;
        case 7:
            Keyb::GetChar( dik, dik_text, o->ScriptName, sizeof(o->ScriptName), NULL, MAPOBJ_SCRIPT_NAME, KIF_NO_SPEC_SYMBOLS );
            return;
        case 8:
            Keyb::GetChar( dik, dik_text, o->FuncName, sizeof(o->FuncName), NULL, MAPOBJ_SCRIPT_NAME, KIF_NO_SPEC_SYMBOLS );
            return;
        case 9:
            val_c = &o->LightIntensity;
            break;
        case 10:
            val_b = &o->LightDistance;
            break;
        case 11:
            val_dw = &o->LightColor;
            break;
        case 12:
            val_b = &o->LightDirOff;
            break;
        case 13:
            val_b = &o->LightDay;
            break;
        case 14:
            break;

        case 15:
            if( o->MapObjType == MAP_OBJECT_CRITTER )
                val_b = &o->MCritter.Cond;
            else
                val_s = &o->MItem.OffsetX;
            break;
        case 16:
            if( o->MapObjType == MAP_OBJECT_CRITTER )
                val_dw = &o->MCritter.Anim1;
            else
                val_s = &o->MItem.OffsetY;
            break;
        case 17:
            if( o->MapObjType == MAP_OBJECT_CRITTER )
                val_dw = &o->MCritter.Anim2;
            else
                val_b = &o->MItem.AnimStayBegin;
            break;
        case 18:
            if( o->MapObjType == MAP_OBJECT_CRITTER )
                break;
            else
                val_b = &o->MItem.AnimStayEnd;
            break;
        case 19:
            if( o->MapObjType == MAP_OBJECT_CRITTER )
                break;
            else
                val_w = &o->MItem.AnimWait;
            break;
        case 20:
            if( o->MapObjType == MAP_OBJECT_CRITTER )
                break;
            else
            {
                Keyb::GetChar( dik, dik_text, o->RunTime.PicMapName, sizeof(o->RunTime.PicMapName), NULL, sizeof(o->RunTime.PicMapName), KIF_NO_SPEC_SYMBOLS );
                return;
            }
            break;
        case 21:
            if( o->MapObjType == MAP_OBJECT_CRITTER )
                break;
            else
            {
                Keyb::GetChar( dik, dik_text, o->RunTime.PicInvName, sizeof(o->RunTime.PicInvName), NULL, sizeof(o->RunTime.PicInvName), KIF_NO_SPEC_SYMBOLS );
                return;
            }
            break;
        case 22:
            if( o->MapObjType == MAP_OBJECT_CRITTER )
                break;
            else
                val_b = &o->MItem.InfoOffset;
            break;
        case 23:
            break;

        case 24:
            if( o->MapObjType == MAP_OBJECT_ITEM )
                val_s = &o->MItem.TrapValue;
            else if( o->MapObjType == MAP_OBJECT_SCENERY )
                val_b = &o->MScenery.SpriteCut;
            break;
        case 25:
            if( o->MapObjType == MAP_OBJECT_ITEM )
                val_i = &o->MItem.Val[0];
            else if( o->MapObjType == MAP_OBJECT_SCENERY )
            {
                if( proto->Type == ITEM_TYPE_GRID )
                    val_w = &o->MScenery.ToMapPid;
                else if( proto->Type == ITEM_TYPE_GENERIC )
                    val_b = &o->MScenery.ParamsCount;
            }
            break;
        case 26:
            if( o->MapObjType == MAP_OBJECT_ITEM )
                val_i = &o->MItem.Val[1];
            else if( o->MapObjType == MAP_OBJECT_SCENERY )
            {
                if( proto->Type == ITEM_TYPE_GRID )
                    val_dw = &o->MScenery.ToEntire;
                else if( proto->Type == ITEM_TYPE_GENERIC )
                    val_i = &o->MScenery.Param[0];
            }
            break;
        case 27:
            if( o->MapObjType == MAP_OBJECT_ITEM )
                val_i = &o->MItem.Val[2];
            else if( o->MapObjType == MAP_OBJECT_SCENERY )
            {
                if( proto->Type == ITEM_TYPE_GRID )
                    val_b = &o->MScenery.ToDir;
                else if( proto->Type == ITEM_TYPE_GENERIC )
                    val_i = &o->MScenery.Param[1];
            }
            break;
        case 28:
            if( o->MapObjType == MAP_OBJECT_ITEM )
                val_i = &o->MItem.Val[3];
            else if( o->MapObjType == MAP_OBJECT_SCENERY )
            {
                if( proto->Type == ITEM_TYPE_GENERIC )
                    val_i = &o->MScenery.Param[2];
            }
            break;
        case 29:
            if( o->MapObjType == MAP_OBJECT_ITEM )
                val_i = &o->MItem.Val[4];
            else if( o->MapObjType == MAP_OBJECT_SCENERY )
            {
                if( proto->Type == ITEM_TYPE_GENERIC )
                    val_i = &o->MScenery.Param[3];
            }
            break;
        case 30:
            if( o->MapObjType == MAP_OBJECT_ITEM && proto->Stackable )
                val_dw = &o->MItem.Count;
            else if( o->MapObjType == MAP_OBJECT_SCENERY && proto->Type == ITEM_TYPE_GENERIC )
                val_i = &o->MScenery.Param[4];
            break;
        case 31:
            if( o->MapObjType == MAP_OBJECT_ITEM && proto->Deteriorable )
                val_b = &o->MItem.BrokenFlags;
            else if( o->MapObjType == MAP_OBJECT_SCENERY && proto->Type == ITEM_TYPE_GENERIC )
            {
                if( o->ProtoId == SP_SCEN_TRIGGER )
                    val_dw = &o->MScenery.TriggerNum;
                else
                    val_bool = &o->MScenery.CanUse;
            }
            break;
        case 32:
            if( o->MapObjType == MAP_OBJECT_ITEM && proto->Deteriorable )
                val_b = &o->MItem.BrokenCount;
            else if( o->MapObjType == MAP_OBJECT_SCENERY && proto->Type == ITEM_TYPE_GENERIC && o->ProtoId != SP_SCEN_TRIGGER )
                val_bool = &o->MScenery.CanTalk;
            break;
        case 33:
            if( o->MapObjType == MAP_OBJECT_ITEM && proto->Deteriorable )
                val_w = &o->MItem.Deterioration;
            break;
        case 34:
            if( o->MapObjType == MAP_OBJECT_ITEM && proto->Type == ITEM_TYPE_WEAPON && proto->Weapon_MaxAmmoCount )
                val_w = &o->MItem.AmmoPid;
            else if( o->MapObjType == MAP_OBJECT_ITEM && (proto->Type == ITEM_TYPE_KEY || proto->Type == ITEM_TYPE_CONTAINER || proto->Type == ITEM_TYPE_DOOR) )
                val_dw = &o->MItem.LockerDoorId;
            break;
        case 35:
            if( o->MapObjType == MAP_OBJECT_ITEM && proto->Type == ITEM_TYPE_WEAPON && proto->Weapon_MaxAmmoCount )
                val_dw = &o->MItem.AmmoCount;
            else if( o->MapObjType == MAP_OBJECT_ITEM && (proto->Type == ITEM_TYPE_CONTAINER || proto->Type == ITEM_TYPE_DOOR) )
                val_w = &o->MItem.LockerCondition;
            break;
        case 36:
            if( o->MapObjType == MAP_OBJECT_ITEM && (proto->Type == ITEM_TYPE_CONTAINER || proto->Type == ITEM_TYPE_DOOR) )
                val_w = &o->MItem.LockerComplexity;
            break;
        default:
            break;
    }

    // Keep the old value when a digit or a sign change exceeds the field width.
    auto setNumber = []( auto* dest, int64 value )
    {
        using T = std::remove_reference_t<decltype(*dest)>;
        if( value >= (std::numeric_limits<T>::min)() && value <= (std::numeric_limits<T>::max)() )
            *dest = static_cast<T>( value );
    };
    int add = 0;

    switch( dik )
    {
        case DIK_0:
        case DIK_NUMPAD0:
            add = 0;
            break;
        case DIK_1:
        case DIK_NUMPAD1:
            add = 1;
            break;
        case DIK_2:
        case DIK_NUMPAD2:
            add = 2;
            break;
        case DIK_3:
        case DIK_NUMPAD3:
            add = 3;
            break;
        case DIK_4:
        case DIK_NUMPAD4:
            add = 4;
            break;
        case DIK_5:
        case DIK_NUMPAD5:
            add = 5;
            break;
        case DIK_6:
        case DIK_NUMPAD6:
            add = 6;
            break;
        case DIK_7:
        case DIK_NUMPAD7:
            add = 7;
            break;
        case DIK_8:
        case DIK_NUMPAD8:
            add = 8;
            break;
        case DIK_9:
        case DIK_NUMPAD9:
            add = 9;
            break;
//	case DIK_DELETE:
        case DIK_BACK:
            if( val_c )
                *val_c = *val_c / 10;
            if( val_b )
                *val_b = *val_b / 10;
            if( val_s )
                *val_s = *val_s / 10;
            if( val_w )
                *val_w = *val_w / 10;
            if( val_dw )
                *val_dw = *val_dw / 10;
            if( val_i )
                *val_i = *val_i / 10;
            if( val_bool )
                *val_bool = false;
            return;
        case DIK_MINUS:
        case DIK_SUBTRACT:
            if( val_c )
                setNumber( val_c, -static_cast<int64>( *val_c ) );
            if( val_s )
                setNumber( val_s, -static_cast<int64>( *val_s ) );
            if( val_i )
                setNumber( val_i, -static_cast<int64>( *val_i ) );
            if( val_bool )
                *val_bool = !*val_bool;
            return;
        default:
            return;
    }

    if( val_b == &o->MCritter.Cond )
    {
        *val_b = static_cast<uint8>( add );
        return;
    }

    if( val_c )
        setNumber( val_c, static_cast<int64>( *val_c ) * 10 + add );
    if( val_b )
        setNumber( val_b, static_cast<int64>( *val_b ) * 10 + add );
    if( val_s )
        setNumber( val_s, static_cast<int64>( *val_s ) * 10 + add );
    if( val_w )
        setNumber( val_w, static_cast<int64>( *val_w ) * 10 + add );
    if( val_dw )
        setNumber( val_dw, static_cast<int64>( *val_dw ) * 10 + add );
    if( val_i )
        setNumber( val_i, static_cast<int64>( *val_i ) * 10 + add );
    if( val_bool )
        *val_bool = (add ? true : false);
}
