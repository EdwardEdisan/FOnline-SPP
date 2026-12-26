#include "Core.h"

#include "FL/Fl.H"

#include "GameOptions.h"
#include "GraphicLoader.h"
#include "Keyboard.h"
#include "Mapper.h"
#include "ResourceManager.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "Utils.h"
#include "Window.h"

using namespace std;

#define MOUSE_CLICK_LEFT          (0)
#define MOUSE_CLICK_RIGHT         (1)
#define MOUSE_CLICK_MIDDLE        (2)
#define MOUSE_CLICK_WHEEL_UP      (3)
#define MOUSE_CLICK_WHEEL_DOWN    (4)
#define MOUSE_CLICK_EXT0          (5)
#define MOUSE_CLICK_EXT1          (6)
#define MOUSE_CLICK_EXT2          (7)
#define MOUSE_CLICK_EXT3          (8)
#define MOUSE_CLICK_EXT4          (9)
void FOMapper::ParseMouse()
{
    if( !MainWindow->Focused )
    {
        MainWindow->MouseEvents.clear();
        return;
    }
    MainWindow->ReadMouse();

    // Mouse move
    static int old_cur_x = GameOpt.MouseX;
    static int old_cur_y = GameOpt.MouseY;

    if( old_cur_x != GameOpt.MouseX || old_cur_y != GameOpt.MouseY )
    {
        old_cur_x = GameOpt.MouseX;
        old_cur_y = GameOpt.MouseY;

        IntMouseMove();

        if( MapperFunctions.MouseMove && Script::PrepareContext( MapperFunctions.MouseMove, _FUNC_, "Mapper" ) )
        {
            Script::SetArgUInt( GameOpt.MouseX );
            Script::SetArgUInt( GameOpt.MouseY );
            Script::RunPrepared();
        }
    }

    // Mouse Scroll
    if( GameOpt.MouseScroll )
    {
        if( GameOpt.MouseX >= MODE_WIDTH - 1 )
            GameOpt.ScrollMouseRight = true;
        else
            GameOpt.ScrollMouseRight = false;

        if( GameOpt.MouseX <= 0 )
            GameOpt.ScrollMouseLeft = true;
        else
            GameOpt.ScrollMouseLeft = false;

        if( GameOpt.MouseY >= MODE_HEIGHT - 1 )
            GameOpt.ScrollMouseDown = true;
        else
            GameOpt.ScrollMouseDown = false;

        if( GameOpt.MouseY <= 0 )
            GameOpt.ScrollMouseUp = true;
        else
            GameOpt.ScrollMouseUp = false;
    }

    // Get buffered data
    if( MainWindow->MouseEvents.empty() )
        return;
    IntVec events = MainWindow->MouseEvents;
    MainWindow->MouseEvents.clear();

    // Process events
    for( uint i = 0; i < events.size(); i += 3 )
    {
        int event = events[i];
        int event_button = events[i + 1];
        int event_dy = -events[i + 2];

        // Scripts
        bool script_result = false;
        if( event == FL_MOUSEWHEEL && Script::PrepareContext( MapperFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( event_dy > 0 ? MOUSE_CLICK_WHEEL_UP : MOUSE_CLICK_WHEEL_DOWN );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_LEFT_MOUSE && Script::PrepareContext( MapperFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_LEFT );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_LEFT_MOUSE && Script::PrepareContext( MapperFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_LEFT );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_RIGHT_MOUSE && Script::PrepareContext( MapperFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_RIGHT );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_RIGHT_MOUSE && Script::PrepareContext( MapperFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_RIGHT );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_MIDDLE_MOUSE && Script::PrepareContext( MapperFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_MIDDLE );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_MIDDLE_MOUSE && Script::PrepareContext( MapperFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_MIDDLE );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_BUTTON( 1 ) && Script::PrepareContext( MapperFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT0 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_BUTTON( 1 ) && Script::PrepareContext( MapperFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT0 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_BUTTON( 2 ) && Script::PrepareContext( MapperFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT1 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_BUTTON( 2 ) && Script::PrepareContext( MapperFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT1 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_BUTTON( 3 ) && Script::PrepareContext( MapperFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT2 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_BUTTON( 3 ) && Script::PrepareContext( MapperFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT2 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_BUTTON( 4 ) && Script::PrepareContext( MapperFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT3 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_BUTTON( 4 ) && Script::PrepareContext( MapperFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT3 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_PUSH && event_button == FL_BUTTON( 5 ) && Script::PrepareContext( MapperFunctions.MouseDown, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT4 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }
        if( event == FL_RELEASE && event_button == FL_BUTTON( 5 ) && Script::PrepareContext( MapperFunctions.MouseUp, _FUNC_, "Game" ) )
        {
            Script::SetArgUInt( MOUSE_CLICK_EXT4 );
            if( Script::RunPrepared() )
                script_result = Script::GetReturnedBool();
        }

        if( script_result || GameOpt.DisableMouseEvents )
            continue;

        // Wheel
        if( event == FL_MOUSEWHEEL )
        {
            if( IntVisible && SubTabsActive && IsCurInRect( SubTabsRect, SubTabsX, SubTabsY ) )
            {
                int step = 4;
                if( Keyb::ShiftDwn )
                    step = 8;
                else if( Keyb::CtrlDwn )
                    step = 20;
                else if( Keyb::AltDwn )
                    step = 50;

                int data = event_dy;
                if( data > 0 )
                    TabsScroll[SubTabsActiveTab] += step;
                else
                    TabsScroll[SubTabsActiveTab] -= step;
                if( TabsScroll[SubTabsActiveTab] < 0 )
                    TabsScroll[SubTabsActiveTab] = 0;
            }
            else if( IntVisible && IsCurInRect( IntWWork, IntX, IntY ) && (IsObjectMode() || IsTileMode() || IsCritMode() ) )
            {
                int step = 1;
                if( Keyb::ShiftDwn )
                    step = ProtosOnScreen;
                else if( Keyb::CtrlDwn )
                    step = 100;
                else if( Keyb::AltDwn )
                    step = 1000;

                int data = event_dy;
                if( data > 0 )
                {
                    if( IsObjectMode() || IsTileMode() || IsCritMode() )
                    {
                        (*CurProtoScroll) -= step;
                        if( *CurProtoScroll < 0 )
                            *CurProtoScroll = 0;
                    }
                    else if( IntMode == INT_MODE_INCONT )
                    {
                        InContScroll -= step;
                        if( InContScroll < 0 )
                            InContScroll = 0;
                    }
                    else if( IntMode == INT_MODE_LIST )
                    {
                        ListScroll -= step;
                        if( ListScroll < 0 )
                            ListScroll = 0;
                    }
                }
                else
                {
                    if( IsObjectMode() && (*CurItemProtos).size() )
                    {
                        (*CurProtoScroll) += step;
                        if( *CurProtoScroll >= (int)(*CurItemProtos).size() )
                            *CurProtoScroll = (int)(*CurItemProtos).size() - 1;
                    }
                    else if( IsTileMode() && CurTileHashes->size() )
                    {
                        (*CurProtoScroll) += step;
                        if( *CurProtoScroll >= (int)CurTileHashes->size() )
                            *CurProtoScroll = (int)CurTileHashes->size() - 1;
                    }
                    else if( IsCritMode() && CurNpcProtos->size() )
                    {
                        (*CurProtoScroll) += step;
                        if( *CurProtoScroll >= (int)CurNpcProtos->size() )
                            *CurProtoScroll = (int)CurNpcProtos->size() - 1;
                    }
                    else if( IntMode == INT_MODE_INCONT )
                        InContScroll += step;
                    else if( IntMode == INT_MODE_LIST )
                        ListScroll += step;
                }
            }
            else
            {
                if( event_dy )
                    HexMngr.ChangeZoom( event_dy > 0 ? -1 : 1 );
            }
            continue;
        }

        // Middle down
        if( event == FL_PUSH && event_button == FL_MIDDLE_MOUSE )
        {
            CurMMouseDown();
            continue;
        }

        // Left Button Down
        if( event == FL_PUSH && event_button == FL_LEFT_MOUSE )
        {
            IntLMouseDown();
            continue;
        }

        // Left Button Up
        if( event == FL_RELEASE && event_button == FL_LEFT_MOUSE )
        {
            IntLMouseUp();
            continue;
        }

        // Right Button Up
        if( event == FL_RELEASE && event_button == FL_RIGHT_MOUSE )
        {
            CurRMouseUp();
            continue;
        }
    }
}

void FOMapper::CurDraw()
{
    switch( CurMode )
    {
        case CUR_MODE_DEFAULT:
        case CUR_MODE_MOVE_SELECTION:
        {
            AnyFrames* anim = (CurMode == CUR_MODE_DEFAULT ? CurPDef : CurPHand);
            if( anim )
            {
                SpriteInfo* si = SprMngr.GetSpriteInfo( anim->GetCurSprId() );
                if( si )
                {
                    int x = GameOpt.MouseX - (si->Width / 2) + si->OffsX;
                    int y = GameOpt.MouseY - si->Height + si->OffsY;
                    SprMngr.DrawSprite( anim, x, y, COLOR_IFACE );
                }
            }
            break;
        }
        case CUR_MODE_PLACE_OBJECT:
            if( IsObjectMode() && (*CurItemProtos).size() )
            {
                ProtoItem& proto_item = (*CurItemProtos)[GetTabIndex()];

                uint16     hx, hy;
                if( !HexMngr.GetHexPixel( GameOpt.MouseX, GameOpt.MouseY, hx, hy ) )
                    break;

                uint        spr_id = proto_item.GetCurSprId();
                SpriteInfo* si = SprMngr.GetSpriteInfo( spr_id );
                if( si )
                {
                    int x = HexMngr.GetField( hx, hy ).ScrX - (si->Width / 2) + si->OffsX + HEX_OX + GameOpt.ScrOx + proto_item.OffsetX;
                    int y = HexMngr.GetField( hx, hy ).ScrY - si->Height + si->OffsY + HEX_OY + GameOpt.ScrOy + proto_item.OffsetY;

                    SprMngr.DrawSpriteSize( spr_id, (int)(x / GameOpt.SpritesZoom), (int)(y / GameOpt.SpritesZoom),
                                            si->Width / GameOpt.SpritesZoom, si->Height / GameOpt.SpritesZoom, true, false );
                }
            }
            else if( IsTileMode() && CurTileHashes->size() )
            {
                AnyFrames* anim = ResMngr.GetItemAnim( (*CurTileHashes)[GetTabIndex()] );
                if( !anim )
                    anim = ItemHex::DefaultAnim;

                uint16 hx, hy;
                if( !HexMngr.GetHexPixel( GameOpt.MouseX, GameOpt.MouseY, hx, hy ) )
                    break;

                SpriteInfo* si = SprMngr.GetSpriteInfo( anim->GetCurSprId() );
                if( si )
                {
                    int x = HexMngr.GetField( hx, hy ).ScrX - (si->Width / 2) + si->OffsX;
                    int y = HexMngr.GetField( hx, hy ).ScrY - si->Height + si->OffsY;
                    if( !DrawRoof )
                    {
                        x += TILE_OX;
                        y += TILE_OY;
                    }
                    else
                    {
                        x += ROOF_OX;
                        y += ROOF_OY;
                    }

                    SprMngr.DrawSpriteSize( anim, (int)( (x + GameOpt.ScrOx) / GameOpt.SpritesZoom ), (int)( (y + GameOpt.ScrOy) / GameOpt.SpritesZoom ),
                                            si->Width / GameOpt.SpritesZoom, si->Height / GameOpt.SpritesZoom, true, false );
                }
            }
            else if( IsCritMode() && CurNpcProtos->size() )
            {
                uint spr_id = ResMngr.GetCritSprId( (*CurNpcProtos)[GetTabIndex()] -> BaseType, 1, 1, NpcDir );
                if( !spr_id )
                    spr_id = ItemHex::DefaultAnim->GetSprId(0);

                uint16 hx, hy;
                if( !HexMngr.GetHexPixel(GameOpt.MouseX, GameOpt.MouseY, hx, hy) )
                    break;

                SpriteInfo* si = SprMngr.GetSpriteInfo(spr_id);
                if( si )
                {
                    int x = HexMngr.GetField(hx, hy).ScrX - (si->Width / 2) + si->OffsX;
                    int y = HexMngr.GetField(hx, hy).ScrY - si->Height + si->OffsY;

                    SprMngr.DrawSpriteSize(spr_id, (int)( (x + GameOpt.ScrOx + HEX_OX) / GameOpt.SpritesZoom ), (int)( (y + GameOpt.ScrOy + HEX_OY) / GameOpt.SpritesZoom ),
                                           si->Width / GameOpt.SpritesZoom, si->Height / GameOpt.SpritesZoom, true, false);
                }
            }
            else
            {
                CurMode = CUR_MODE_DEFAULT;
            }
            break;
        default:
            CurMode = CUR_MODE_DEFAULT;
            break;
    }
}

void FOMapper::CurRMouseUp()
{
    if( IntHold == INT_NONE )
    {
        if( CurMode == CUR_MODE_MOVE_SELECTION )
        {
            /*if(SelectedTile.size())
               {
                    for(int i=0,j=SelectedTile.size();i<j;i++)
                    {
                            SelMapTile* t=&SelectedTile[i];

                            if(!t->IsRoof) CurProtoMap->Tiles.SetTile(t->TileX,t->TileY,t->Pid);
                            else CurProtoMap->SetRoof(t->TileX,t->TileY,t->Pid);
                    }

                    HexMngr.ParseSelTiles();
                    HexMngr.RefreshMap();
               }

               SelectClear();*/
            CurMode = CUR_MODE_DEFAULT;
        }
        else if( CurMode == CUR_MODE_PLACE_OBJECT )
        {
            CurMode = CUR_MODE_DEFAULT;
        }
        else if( CurMode == CUR_MODE_DEFAULT )
        {
            if( SelectedObj.size() || SelectedTile.size() )
                CurMode = CUR_MODE_MOVE_SELECTION;
            else if( IsObjectMode() || IsTileMode() || IsCritMode() )
                CurMode = CUR_MODE_PLACE_OBJECT;
        }
    }
}

void FOMapper::CurMMouseDown()
{
    if( SelectedObj.empty() )
    {
        NpcDir ++;
        if( NpcDir >= DIRS_COUNT )
            NpcDir = 0;

        DrawRoof = !DrawRoof;
    }
    else
    {
        for( uint i = 0, j = (uint)SelectedObj.size(); i < j; i ++ )
        {
            SelMapObj* o = & SelectedObj[i];

            if( o->IsNpc() )
            {
                int dir = o->MapNpc->GetDir() + 1;
                if( dir >= DIRS_COUNT )
                    dir = 0;
                o->MapNpc->SetDir( static_cast<uint8>( dir ) );
                o->MapObj->Dir = static_cast<short>( dir );
            }
        }
    }
}

bool FOMapper::IsCurInRect(Rect& rect, int ax, int ay)
{
    return GameOpt.MouseX >= rect[0] + ax && GameOpt.MouseY >= rect[1] + ay && GameOpt.MouseX <= rect[2] + ax && GameOpt.MouseY <= rect[3] + ay;
}

bool FOMapper::IsCurInRect(Rect& rect)
{
    return GameOpt.MouseX >= rect[0] && GameOpt.MouseY >= rect[1] && GameOpt.MouseX <= rect[2] && GameOpt.MouseY <= rect[3];
}

bool FOMapper::IsCurInRectNoTransp(uint spr_id, Rect& rect, int ax, int ay)
{
    return IsCurInRect(rect, ax, ay) && SprMngr.IsPixNoTransp(spr_id, GameOpt.MouseX - rect.L - ax, GameOpt.MouseY - rect.T - ay, false);
}

bool FOMapper::IsCurInInterface()
{
    if( IntVisible && SubTabsActive && IsCurInRectNoTransp(SubTabsPic->GetCurSprId(), SubTabsRect, SubTabsX, SubTabsY) )
        return true;
    if( IntVisible && IsCurInRectNoTransp(IntMainPic->GetCurSprId(), IntWMain, IntX, IntY) )
        return true;
    if( ObjVisible && !SelectedObj.empty() && IsCurInRectNoTransp(ObjWMainPic->GetCurSprId(), ObjWMain, ObjX, ObjY) )
        return true;
    // if( ConsoleActive && IsCurInRectNoTransp( ConsolePic, Main, 0, 0 ) ) // Todo: need check console?
    return false;
}

bool FOMapper::GetCurHex(uint16& hx, uint16& hy, bool ignore_interface)
{
    hx = hy = 0;
    if( !ignore_interface && IsCurInInterface() )
        return false;
    return HexMngr.GetHexPixel(GameOpt.MouseX, GameOpt.MouseY, hx, hy);
}
