#include "Core.h"

#include "ConfigFile.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "Ini.h"
#include "ItemManager.h"
#include "Log.h"
#include "Mapper.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Text.h"
#include "Utils.h"

using namespace std;

bool FOMapper::IfaceLoadRect( Rect& comp, const char* name )
{
    char res[256];
    if( !IfaceIni.GetStr( name, "", res ) )
    {
        WriteLog( "Signature<%s> not found.\n", name );
        return false;
    }

    if( sscanf( res, "%d%d%d%d", &comp[0], &comp[1], &comp[2], &comp[3] ) != 4 )
    {
        comp.Clear();
        WriteLog( "Unable to parse signature<%s>.\n", name );
        return false;
    }

    return true;
}

int FOMapper::InitIface()
{
    WriteLog( "Init interface.\n" );

    IniParser& ini = IfaceIni;

    string     intrface = ConfigFile->GetStr( SECTION_MAPPER, "MapperInterface", CFG_DEF_INT_FILE );
    if( !ini.LoadFile( intrface.c_str(), PATH_MAPPER_DATA ) )
    {
        WriteLog( "File<%s> not found.\n", FileManager::GetFullPath( intrface.c_str(), PATH_MAPPER_DATA ) );
        return __LINE__;
    }

    // Interface
    IntX = ini.GetInt( "IntX", -1 );
    IntY = ini.GetInt( "IntY", -1 );

    IfaceLoadRect( IntWMain, "IntMain" );
    if( IntX == -1 )
        IntX = (MODE_WIDTH - IntWMain.W() ) / 2;
    if( IntY == -1 )
        IntY = MODE_HEIGHT - IntWMain.H();

    IfaceLoadRect( IntWWork, "IntWork" );
    IfaceLoadRect( IntWHint, "IntHint" );

    IfaceLoadRect( IntBCust[0], "IntCustom0" );
    IfaceLoadRect( IntBCust[1], "IntCustom1" );
    IfaceLoadRect( IntBCust[2], "IntCustom2" );
    IfaceLoadRect( IntBCust[3], "IntCustom3" );
    IfaceLoadRect( IntBCust[4], "IntCustom4" );
    IfaceLoadRect( IntBCust[5], "IntCustom5" );
    IfaceLoadRect( IntBCust[6], "IntCustom6" );
    IfaceLoadRect( IntBCust[7], "IntCustom7" );
    IfaceLoadRect( IntBCust[8], "IntCustom8" );
    IfaceLoadRect( IntBCust[9], "IntCustom9" );
    IfaceLoadRect( IntBItem, "IntItem" );
    IfaceLoadRect( IntBTile, "IntTile" );
    IfaceLoadRect( IntBCrit, "IntCrit" );
    IfaceLoadRect( IntBFast, "IntFast" );
    IfaceLoadRect( IntBIgnore, "IntIgnore" );
    IfaceLoadRect( IntBInCont, "IntInCont" );
    IfaceLoadRect( IntBMess, "IntMess" );
    IfaceLoadRect( IntBList, "IntList" );
    IfaceLoadRect( IntBScrBack, "IntScrBack" );
    IfaceLoadRect( IntBScrBackFst, "IntScrBackFst" );
    IfaceLoadRect( IntBScrFront, "IntScrFront" );
    IfaceLoadRect( IntBScrFrontFst, "IntScrFrontFst" );

    IfaceLoadRect( IntBShowItem, "IntShowItem" );
    IfaceLoadRect( IntBShowScen, "IntShowScen" );
    IfaceLoadRect( IntBShowWall, "IntShowWall" );
    IfaceLoadRect( IntBShowCrit, "IntShowCrit" );
    IfaceLoadRect( IntBShowTile, "IntShowTile" );
    IfaceLoadRect( IntBShowRoof, "IntShowRoof" );
    IfaceLoadRect( IntBShowFast, "IntShowFast" );

    IfaceLoadRect( IntBSelectItem, "IntSelectItem" );
    IfaceLoadRect( IntBSelectScen, "IntSelectScen" );
    IfaceLoadRect( IntBSelectWall, "IntSelectWall" );
    IfaceLoadRect( IntBSelectCrit, "IntSelectCrit" );
    IfaceLoadRect( IntBSelectTile, "IntSelectTile" );
    IfaceLoadRect( IntBSelectRoof, "IntSelectRoof" );

    IfaceLoadRect( SubTabsRect, "SubTabs" );

    IntVisible = true;
    IntFix = true;
    IntMode = INT_MODE_MESS;
    IntVectX = 0;
    IntVectY = 0;
    SelectType = SELECT_TYPE_NEW;

    SubTabsActive = false;
    SubTabsActiveTab = 0;
    SubTabsPic = NULL;
    SubTabsX = 0;
    SubTabsY = 0;

    CurProtoMap = NULL;
    CurItemProtos = NULL;
    CurTileHashes = NULL;
    CurTileNames = NULL;
    CurNpcProtos = NULL;
    CurProtoScroll = NULL;

    ProtoWidth = ini.GetInt( "ProtoWidth", 50 );
    ProtosOnScreen = (IntWWork[2] - IntWWork[0]) / ProtoWidth;
    memzero( TabIndex, sizeof(TabIndex) );
    NpcDir = 3;
    ListScroll = 0;

    CurMode = CUR_MODE_DEFAULT;

    SelectHX1 = 0;
    SelectHY1 = 0;
    SelectHX2 = 0;
    SelectHY2 = 0;
    SelectX = 0;
    SelectY = 0;

    InContScroll = 0;
    InContObject = NULL;

    DrawRoof = false;
    TileLayer = 0;

    IsSelectItem = true;
    IsSelectScen = true;
    IsSelectWall = true;
    IsSelectCrit = true;
    IsSelectTile = false;
    IsSelectRoof = false;

    GameOpt.ShowRoof = false;

    // Object
    IfaceLoadRect( ObjWMain, "ObjMain" );
    IfaceLoadRect( ObjWWork, "ObjWork" );
    IfaceLoadRect( ObjBToAll, "ObjToAll" );

    ObjX = 0;
    ObjY = 0;
    ItemVectX = 0;
    ItemVectY = 0;
    ObjCurLine = 0;
    ObjVisible = true;
    ObjFix = false;
    ObjToAll = false;

    // Console
    ConsolePicX = ini.GetInt( "ConsolePicX", 0 );
    ConsolePicY = ini.GetInt( "ConsolePicY", 0 );
    ConsoleTextX = ini.GetInt( "ConsoleTextX", 0 );
    ConsoleTextY = ini.GetInt( "ConsoleTextY", 0 );

    ConsoleEdit = 0;
    ConsoleLastKey = 0;
    ConsoleLastKeyText = "";
    ConsoleKeyTick = 0;
    ConsoleAccelerate = 0;
    ConsoleStr = "";
    ConsoleCur = 0;
    ConsoleHistory.clear();
    ConsoleHistoryCur = 0;

    ItemHex::DefaultAnim = SprMngr.LoadAnimation( "art\\items\\reserved.frm", PATH_DATA, ANIM_USE_DUMMY | ANIM_FRM_ANIM_PIX );
    CritterCl::DefaultAnim = SprMngr.LoadAnimation( "art\\critters\\reservaa.frm", PATH_DATA, ANIM_USE_DUMMY | ANIM_FRM_ANIM_PIX );

    // Messbox
    MessBoxScroll = 0;

    // Cursor
    CurPDef = SprMngr.LoadAnimation( "actarrow.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPHand = SprMngr.LoadAnimation( "hand.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );

    // Iface
    char f_name[1024];
    ini.GetStr( "IntMainPic", "error", f_name );
    IntMainPic = SprMngr.LoadAnimation( f_name, PATH_MAPPER_DATA, ANIM_USE_DUMMY );
    ini.GetStr( "IntTabPic", "error", f_name );
    IntPTab = SprMngr.LoadAnimation( f_name, PATH_MAPPER_DATA, ANIM_USE_DUMMY );
    ini.GetStr( "IntSelectPic", "error", f_name );
    IntPSelect = SprMngr.LoadAnimation( f_name, PATH_MAPPER_DATA, ANIM_USE_DUMMY );
    ini.GetStr( "IntShowPic", "error", f_name );
    IntPShow = SprMngr.LoadAnimation( f_name, PATH_MAPPER_DATA, ANIM_USE_DUMMY );

    // Object
    ini.GetStr( "ObjMainPic", "error", f_name );
    ObjWMainPic = SprMngr.LoadAnimation( f_name, PATH_MAPPER_DATA, ANIM_USE_DUMMY );
    ini.GetStr( "ObjToAllPicDn", "error", f_name );
    ObjPBToAllDn = SprMngr.LoadAnimation( f_name, PATH_MAPPER_DATA, ANIM_USE_DUMMY );

    // Sub tabs
    ini.GetStr( "SubTabsPic", "error", f_name );
    SubTabsPic = SprMngr.LoadAnimation( f_name, PATH_MAPPER_DATA, ANIM_USE_DUMMY );

    // Console
    ini.GetStr( "ConsolePic", "error", f_name );
    ConsolePic = SprMngr.LoadAnimation( f_name, PATH_MAPPER_DATA, ANIM_USE_DUMMY );

    WriteLog( "Init interface complete.\n" );
    return 0;
}

void FOMapper::IntDraw()
{
    if( !IntVisible )
        return;

    SprMngr.DrawSprite( IntMainPic, IntX, IntY );

    switch( IntMode )
    {
        case INT_MODE_CUSTOM0:
            SprMngr.DrawSprite( IntPTab, IntBCust[0][0] + IntX, IntBCust[0][1] + IntY );
            break;
        case INT_MODE_CUSTOM1:
            SprMngr.DrawSprite( IntPTab, IntBCust[1][0] + IntX, IntBCust[1][1] + IntY );
            break;
        case INT_MODE_CUSTOM2:
            SprMngr.DrawSprite( IntPTab, IntBCust[2][0] + IntX, IntBCust[2][1] + IntY );
            break;
        case INT_MODE_CUSTOM3:
            SprMngr.DrawSprite( IntPTab, IntBCust[3][0] + IntX, IntBCust[3][1] + IntY );
            break;
        case INT_MODE_CUSTOM4:
            SprMngr.DrawSprite( IntPTab, IntBCust[4][0] + IntX, IntBCust[4][1] + IntY );
            break;
        case INT_MODE_CUSTOM5:
            SprMngr.DrawSprite( IntPTab, IntBCust[5][0] + IntX, IntBCust[5][1] + IntY );
            break;
        case INT_MODE_CUSTOM6:
            SprMngr.DrawSprite( IntPTab, IntBCust[6][0] + IntX, IntBCust[6][1] + IntY );
            break;
        case INT_MODE_CUSTOM7:
            SprMngr.DrawSprite( IntPTab, IntBCust[7][0] + IntX, IntBCust[7][1] + IntY );
            break;
        case INT_MODE_CUSTOM8:
            SprMngr.DrawSprite( IntPTab, IntBCust[8][0] + IntX, IntBCust[8][1] + IntY );
            break;
        case INT_MODE_CUSTOM9:
            SprMngr.DrawSprite( IntPTab, IntBCust[9][0] + IntX, IntBCust[9][1] + IntY );
            break;
        case INT_MODE_ITEM:
            SprMngr.DrawSprite( IntPTab, IntBItem[0] + IntX, IntBItem[1] + IntY );
            break;
        case INT_MODE_TILE:
            SprMngr.DrawSprite( IntPTab, IntBTile[0] + IntX, IntBTile[1] + IntY );
            break;
        case INT_MODE_CRIT:
            SprMngr.DrawSprite( IntPTab, IntBCrit[0] + IntX, IntBCrit[1] + IntY );
            break;
        case INT_MODE_FAST:
            SprMngr.DrawSprite( IntPTab, IntBFast[0] + IntX, IntBFast[1] + IntY );
            break;
        case INT_MODE_IGNORE:
            SprMngr.DrawSprite( IntPTab, IntBIgnore[0] + IntX, IntBIgnore[1] + IntY );
            break;
        case INT_MODE_INCONT:
            SprMngr.DrawSprite( IntPTab, IntBInCont[0] + IntX, IntBInCont[1] + IntY );
            break;
        case INT_MODE_MESS:
            SprMngr.DrawSprite( IntPTab, IntBMess[0] + IntX, IntBMess[1] + IntY );
            break;
        case INT_MODE_LIST:
            SprMngr.DrawSprite( IntPTab, IntBList[0] + IntX, IntBList[1] + IntY );
            break;
        default:
            break;
    }

    for( int i = INT_MODE_CUSTOM0; i <= INT_MODE_CUSTOM9; i++ )
        SprMngr.DrawStr( Rect( IntBCust[i], IntX, IntY ), TabsName[INT_MODE_CUSTOM0 + i].c_str(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_WHITE );
    SprMngr.DrawStr( Rect( IntBItem, IntX, IntY ), TabsName[INT_MODE_ITEM].c_str(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_WHITE );
    SprMngr.DrawStr( Rect( IntBTile, IntX, IntY ), TabsName[INT_MODE_TILE].c_str(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_WHITE );
    SprMngr.DrawStr( Rect( IntBCrit, IntX, IntY ), TabsName[INT_MODE_CRIT].c_str(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_WHITE );
    SprMngr.DrawStr( Rect( IntBFast, IntX, IntY ), TabsName[INT_MODE_FAST].c_str(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_WHITE );
    SprMngr.DrawStr( Rect( IntBIgnore, IntX, IntY ), TabsName[INT_MODE_IGNORE].c_str(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_WHITE );
    SprMngr.DrawStr( Rect( IntBInCont, IntX, IntY ), TabsName[INT_MODE_INCONT].c_str(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_WHITE );
    SprMngr.DrawStr( Rect( IntBMess, IntX, IntY ), TabsName[INT_MODE_MESS].c_str(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_WHITE );
    SprMngr.DrawStr( Rect( IntBList, IntX, IntY ), TabsName[INT_MODE_LIST].c_str(), FONT_FLAG_NOBREAK | FONT_FLAG_CENTERX | FONT_FLAG_CENTERY, COLOR_TEXT_WHITE );

    if( GameOpt.ShowItem )
        SprMngr.DrawSprite( IntPShow, IntBShowItem[0] + IntX, IntBShowItem[1] + IntY );
    if( GameOpt.ShowScen )
        SprMngr.DrawSprite( IntPShow, IntBShowScen[0] + IntX, IntBShowScen[1] + IntY );
    if( GameOpt.ShowWall )
        SprMngr.DrawSprite( IntPShow, IntBShowWall[0] + IntX, IntBShowWall[1] + IntY );
    if( GameOpt.ShowCrit )
        SprMngr.DrawSprite( IntPShow, IntBShowCrit[0] + IntX, IntBShowCrit[1] + IntY );
    if( GameOpt.ShowTile )
        SprMngr.DrawSprite( IntPShow, IntBShowTile[0] + IntX, IntBShowTile[1] + IntY );
    if( GameOpt.ShowRoof )
        SprMngr.DrawSprite( IntPShow, IntBShowRoof[0] + IntX, IntBShowRoof[1] + IntY );
    if( GameOpt.ShowFast )
        SprMngr.DrawSprite( IntPShow, IntBShowFast[0] + IntX, IntBShowFast[1] + IntY );

    if( IsSelectItem )
        SprMngr.DrawSprite( IntPSelect, IntBSelectItem[0] + IntX, IntBSelectItem[1] + IntY );
    if( IsSelectScen )
        SprMngr.DrawSprite( IntPSelect, IntBSelectScen[0] + IntX, IntBSelectScen[1] + IntY );
    if( IsSelectWall )
        SprMngr.DrawSprite( IntPSelect, IntBSelectWall[0] + IntX, IntBSelectWall[1] + IntY );
    if( IsSelectCrit )
        SprMngr.DrawSprite( IntPSelect, IntBSelectCrit[0] + IntX, IntBSelectCrit[1] + IntY );
    if( IsSelectTile )
        SprMngr.DrawSprite( IntPSelect, IntBSelectTile[0] + IntX, IntBSelectTile[1] + IntY );
    if( IsSelectRoof )
        SprMngr.DrawSprite( IntPSelect, IntBSelectRoof[0] + IntX, IntBSelectRoof[1] + IntY );

    int x = IntWWork[0] + IntX;
    int y = IntWWork[1] + IntY;
    int h = IntWWork[3] - IntWWork[1];
    int w = ProtoWidth;

    if( IsObjectMode() )
    {
        int i = *CurProtoScroll;
        int j = i + ProtosOnScreen;
        if( j > (int)(*CurItemProtos).size() )
            j = (int)(*CurItemProtos).size();

        for( ; i < j; i++, x += w )
        {
            ProtoItem* proto_item = &(*CurItemProtos)[i];
            uint       col = (i == (int)GetTabIndex() ? COLOR_IFACE_RED : COLOR_IFACE);
            SprMngr.DrawSpriteSize( proto_item->GetCurSprId(), x, y, (float)w, (float)(h / 2), false, true, col );

            if( proto_item->IsItem() )
            {
                AnyFrames* anim = ResMngr.GetInvAnim( proto_item->PicInv );
                if( anim )
                    SprMngr.DrawSpriteSize( anim->GetCurSprId(), x, y + h / 2, (float)w, (float)(h / 2), false, true, col );
            }

            SprMngr.DrawStr( Rect( x, y + h - 15, x + w, y + h ), Str::FormatBuf( "%u", proto_item->ProtoId ), FONT_FLAG_NOBREAK, COLOR_TEXT_WHITE );
        }

        if( GetTabIndex() < (uint)(*CurItemProtos).size() )
        {
            ProtoItem* proto_item = &(*CurItemProtos)[GetTabIndex()];
            string     info = MsgItem->GetStr( proto_item->ProtoId * 100 );
            info += " - ";
            info += MsgItem->GetStr( proto_item->ProtoId * 100 + 1 );
            SprMngr.DrawStr( Rect( IntWHint, IntX, IntY ), info.c_str(), 0 );
        }
    }
    else if( IsTileMode() )
    {
        int i = *CurProtoScroll;
        int j = i + ProtosOnScreen;
        if( j > (int)CurTileHashes->size() )
            j = (int)CurTileHashes->size();

        for( ; i < j; i++, x += w )
        {
            AnyFrames* anim = ResMngr.GetItemAnim( (*CurTileHashes)[i] );
            if( !anim )
                anim = ItemHex::DefaultAnim;

            uint col = (i == (int)GetTabIndex() ? COLOR_IFACE_RED : COLOR_IFACE);
            SprMngr.DrawSpriteSize( anim->GetCurSprId(), x, y, (float)w, (float)(h / 2), false, true, col );

            string& name = (*CurTileNames)[i];
            size_t  pos = name.find_last_of( '\\' );
            if( pos != string::npos )
                SprMngr.DrawStr( Rect( x, y + h - 15, x + w, y + h ), name.substr( pos + 1 ).c_str(), FONT_FLAG_NOBREAK, COLOR_TEXT_WHITE );
            else
                SprMngr.DrawStr( Rect( x, y + h - 15, x + w, y + h ), name.c_str(), FONT_FLAG_NOBREAK, COLOR_TEXT_WHITE );
        }

        if( GetTabIndex() < CurTileNames->size() )
            SprMngr.DrawStr( Rect( IntWHint, IntX, IntY ), (*CurTileNames)[GetTabIndex()].c_str(), 0 );
    }
    else if( IsCritMode() )
    {
        uint i = *CurProtoScroll;
        uint j = i + ProtosOnScreen;
        if( j > CurNpcProtos->size() )
            j = (uint)CurNpcProtos->size();

        for( ; i < j; i++, x += w )
        {
            CritData* pnpc = (*CurNpcProtos)[i];

            uint      spr_id = ResMngr.GetCritSprId( pnpc->BaseType, 1, 1, NpcDir, &pnpc->Params[ST_ANIM3D_LAYER_BEGIN] );
            if( !spr_id )
                continue;

            uint col = COLOR_IFACE;
            if( i == GetTabIndex() )
                col = COLOR_IFACE_RED;

            SprMngr.DrawSpriteSize( spr_id, x, y, (float)w, (float)(h / 2), false, true, col );
            SprMngr.DrawStr( Rect( x, y + h - 15, x + w, y + h ), Str::FormatBuf( "%u", pnpc->ProtoId ), FONT_FLAG_NOBREAK, COLOR_TEXT_WHITE );
        }

        if( GetTabIndex() < CurNpcProtos->size() )
        {
            CritData* pnpc = (*CurNpcProtos)[GetTabIndex()];
            SprMngr.DrawStr( Rect( IntWHint, IntX, IntY ), MsgDlg->GetStr( STR_NPC_PROTO_NAME_( pnpc->ProtoId ) ), 0 );
        }
    }
    else if( IntMode == INT_MODE_INCONT && !SelectedObj.empty() )
    {
        SelMapObj* o = &SelectedObj[0];

        uint       i = InContScroll;
        uint       j = i + ProtosOnScreen;
        if( j > o->Childs.size() )
            j = (uint)o->Childs.size();

        for( ; i < j; i++, x += w )
        {
            MapObject* mobj = o->Childs[i];
            ProtoItem* proto_item = ItemMngr.GetProtoItem( mobj->ProtoId );
            if( !proto_item )
                continue;

            AnyFrames* anim = ResMngr.GetInvAnim( proto_item->PicInv );
            if( !anim )
                continue;

            uint col = COLOR_IFACE;
            if( mobj == InContObject )
                col = COLOR_IFACE_RED;

            SprMngr.DrawSpriteSize( anim->GetCurSprId(), x, y, (float)w, (float)h, false, true, col );

            uint cnt = (proto_item->Stackable ? mobj->MItem.Count : 1);
            if( proto_item->Stackable && !cnt )
                cnt = proto_item->StartCount;
            if( !cnt )
                cnt = 1;
            SprMngr.DrawStr( Rect( x, y + h - 15, x + w, y + h ), Str::FormatBuf( "x%u", cnt ), FONT_FLAG_NOBREAK, COLOR_TEXT_WHITE );
            if( mobj->MItem.ItemSlot != SLOT_INV )
            {
                if( mobj->MItem.ItemSlot == SLOT_HAND1 )
                    SprMngr.DrawStr( Rect( x, y, x + w, y + h ), "Main", FONT_FLAG_NOBREAK, COLOR_TEXT_WHITE );
                else if( mobj->MItem.ItemSlot == SLOT_HAND2 )
                    SprMngr.DrawStr( Rect( x, y, x + w, y + h ), "Ext", FONT_FLAG_NOBREAK, COLOR_TEXT_WHITE );
                else if( mobj->MItem.ItemSlot == SLOT_ARMOR )
                    SprMngr.DrawStr( Rect( x, y, x + w, y + h ), "Armor", FONT_FLAG_NOBREAK, COLOR_TEXT_WHITE );
                else
                {
                    auto it = Self->SlotsExt.find( mobj->MItem.ItemSlot );
                    if( it != Self->SlotsExt.end() )
                        SprMngr.DrawStr( Rect( x, y, x + w, y + h ), (*it).second.SlotName, FONT_FLAG_NOBREAK, COLOR_TEXT_WHITE );
                    else
                        SprMngr.DrawStr( Rect( x, y, x + w, y + h ), "Error", FONT_FLAG_NOBREAK, COLOR_TEXT_WHITE );
                }
            }
        }
    }
    else if( IntMode == INT_MODE_LIST )
    {
        int i = ListScroll;
        int j = (int)LoadedProtoMaps.size();

        for( ; i < j; i++, x += w )
        {
            ProtoMap* pm = LoadedProtoMaps[i];
            SprMngr.DrawStr( Rect( x, y, x + w, y + h ), Str::FormatBuf( "<%s>", pm->GetName() ), 0, pm == CurProtoMap ? COLOR_IFACE_RED : COLOR_TEXT );
        }
    }

    // Message box
    if( IntMode == INT_MODE_MESS )
        MessBoxDraw();

    // Sub tabs
    if( SubTabsActive )
    {
        SprMngr.DrawSprite( SubTabsPic, SubTabsX, SubTabsY );

        int        line_height = SprMngr.GetLineHeight() + 1;
        int        posy = SubTabsRect.H() - line_height - 2;
        int        i = 0;
        SubTabMap& stabs = Tabs[SubTabsActiveTab];
        for( auto it = stabs.begin(), end = stabs.end(); it != end; ++it )
        {
            i++;
            if( i - 1 < TabsScroll[SubTabsActiveTab] )
                continue;

            string  name = (*it).first;
            SubTab& stab = (*it).second;

            uint    color = (TabsActive[SubTabsActiveTab] == &stab ? COLOR_TEXT_WHITE : COLOR_TEXT);
            Rect    r = Rect( SubTabsRect.L + SubTabsX + 5, SubTabsRect.T + SubTabsY + posy,
                              SubTabsRect.L + SubTabsX + 5 + MODE_WIDTH, SubTabsRect.T + SubTabsY + posy + line_height - 1 );
            if( IsCurInRect( r ) )
                color = COLOR_TEXT_DWHITE;

            uint count = (uint)stab.TileNames.size();
            if( !count )
                count = (uint)stab.NpcProtos.size();
            if( !count )
                count = (uint)stab.ItemProtos.size();
            name += Str::FormatBuf( " (%u)", count );
            SprMngr.DrawStr( r, name.c_str(), 0, color );

            posy -= line_height;
            if( posy < 0 )
                break;
        }
    }

    // Map info
    if( HexMngr.IsMapLoaded() )
    {
        bool   hex_thru = false;
        uint16 hx, hy;
        if( HexMngr.GetHexPixel( GameOpt.MouseX, GameOpt.MouseY, hx, hy ) )
            hex_thru = true;
        SprMngr.DrawStr( Rect( MODE_WIDTH - 100, 0, MODE_WIDTH, MODE_HEIGHT ),
                         Str::FormatBuf(
                             "Map '%s'\n"
                             "Hex %d %d\n"
                             "Time %u : %u\n"
                             "Fps %u\n"
                             "Tile layer %d\n"
                             "%s",
                             HexMngr.CurProtoMap->GetName(),
                             hex_thru ? hx : -1, hex_thru ? hy : -1,
                             DayTime / 60 % 24, DayTime % 60,
                             GameOpt.FPS,
                             TileLayer,
                             GameOpt.ScrollCheck ? "Scroll check" : "" ),
                         FONT_FLAG_NOBREAK_LINE );
    }
}
