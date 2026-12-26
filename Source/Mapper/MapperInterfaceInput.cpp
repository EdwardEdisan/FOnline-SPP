#include "Core.h"

#include "CritterType.h"
#include "GameOptions.h"
#include "ItemManager.h"
#include "Keyboard.h"
#include "Mapper.h"
#include "Utils.h"

using namespace std;

void FOMapper::IntLMouseDown()
{
    IntHold = INT_NONE;

    // Sub tabs
    if( IntVisible && SubTabsActive )
    {
        if( IsCurInRect( SubTabsRect, SubTabsX, SubTabsY ) )
        {
            int        line_height = SprMngr.GetLineHeight() + 1;
            int        posy = SubTabsRect.H() - line_height - 2;
            int        i = 0;
            SubTabMap& stabs = Tabs[SubTabsActiveTab];
            for( auto it = stabs.begin(), end = stabs.end(); it != end; ++it )
            {
                i++;
                if( i - 1 < TabsScroll[SubTabsActiveTab] )
                    continue;


                SubTab&       stab = (*it).second;

                Rect          r = Rect( SubTabsRect.L + SubTabsX + 5, SubTabsRect.T + SubTabsY + posy,
                                        SubTabsRect.L + SubTabsX + 5 + SubTabsRect.W(), SubTabsRect.T + SubTabsY + posy + line_height - 1 );
                if( IsCurInRect( r ) )
                {
                    TabsActive[SubTabsActiveTab] = &stab;
                    RefreshCurProtos();
                    break;
                }

                posy -= line_height;
                if( posy < 0 )
                    break;
            }

            return;
        }

        if( !IsCurInRect( IntWMain, IntX, IntY ) )
        {
            SubTabsActive = false;
            return;
        }
    }

    // Map
    if( (!IntVisible || !IsCurInRect( IntWMain, IntX, IntY ) ) && (!ObjVisible || SelectedObj.empty() || !IsCurInRect( ObjWMain, ObjX, ObjY ) ) )
    {
        InContObject = NULL;

        if( !HexMngr.GetHexPixel( GameOpt.MouseX, GameOpt.MouseY, SelectHX1, SelectHY1 ) )
            return;
        SelectHX2 = SelectHX1;
        SelectHY2 = SelectHY1;
        SelectX = GameOpt.MouseX;
        SelectY = GameOpt.MouseY;

        if( CurMode == CUR_MODE_DEFAULT )
        {
            if( Keyb::ShiftDwn )
            {
                for( uint i = 0, j = (uint)SelectedObj.size(); i < j; i++ )
                {
                    SelMapObj& so = SelectedObj[i];
                    if( so.MapNpc )
                    {
                        uint crtype = so.MapNpc->GetCrType();
                        bool is_run = (so.MapNpc->MoveSteps.size() && so.MapNpc->MoveSteps[so.MapNpc->MoveSteps.size() - 1].first == SelectHX1 &&
                                       so.MapNpc->MoveSteps[so.MapNpc->MoveSteps.size() - 1].second == SelectHY1 /* && CritType::IsCanRun(crtype)*/);

                        so.MapNpc->MoveSteps.clear();
                        if( !is_run && !CritType::IsCanWalk( crtype ) )
                            break;

                        uint16   hx = so.MapNpc->GetHexX();
                        uint16   hy = so.MapNpc->GetHexY();
                        UInt8Vec steps;
                        if( HexMngr.FindPath( NULL, hx, hy, SelectHX1, SelectHY1, steps, -1 ) )
                        {
                            for( uint k = 0; k < steps.size(); k++ )
                            {
                                MoveHexByDir( hx, hy, steps[k], HexMngr.GetMaxHexX(), HexMngr.GetMaxHexY() );
                                so.MapNpc->MoveSteps.push_back( UInt16Pair( hx, hy ) );
                            }
                            so.MapNpc->IsRunning = is_run;
                        }

                        break;
                    }
                }
            }
            else if( !Keyb::CtrlDwn )
                SelectClear();

            // HexMngr.ClearHexTrack();
            // HexMngr.RefreshMap();
            IntHold = INT_SELECT;
        }
        else if( CurMode == CUR_MODE_MOVE_SELECTION )
        {
            IntHold = INT_SELECT;
        }
        else if( CurMode == CUR_MODE_PLACE_OBJECT )
        {
            if( IsObjectMode() && (*CurItemProtos).size() )
                ParseProto( (*CurItemProtos)[GetTabIndex()].ProtoId, SelectHX1, SelectHY1, NULL );
            else if( IsTileMode() && CurTileHashes->size() )
                ParseTile( (*CurTileHashes)[GetTabIndex()], SelectHX1, SelectHY1, 0, 0, TileLayer, DrawRoof );
            else if( IsCritMode() && CurNpcProtos->size() )
                ParseNpc( (*CurNpcProtos)[GetTabIndex()] -> ProtoId, SelectHX1, SelectHY1 );
        }

        return;
    }

    // Object editor
    if( ObjVisible && !SelectedObj.empty() && IsCurInRect(ObjWMain, ObjX, ObjY) )
    {
        if( IsCurInRect(ObjWWork, ObjX, ObjY) )
        {
            ObjCurLine = (GameOpt.MouseY - ObjY - ObjWWork[1]) / DRAW_NEXT_HEIGHT;
            //		return;
        }

        if( IsCurInRect(ObjBToAll, ObjX, ObjY) )
        {
            ObjToAll = !ObjToAll;
            IntHold = INT_BUTTON;
            return;
        }
        else if( !ObjFix )
        {
            IntHold = INT_OBJECT;
            ItemVectX = GameOpt.MouseX - ObjX;
            ItemVectY = GameOpt.MouseY - ObjY;
        }

        return;
    }

    // Interface
    if( !IntVisible || !IsCurInRect(IntWMain, IntX, IntY) )
        return;

    if( IsCurInRect(IntWWork, IntX, IntY) )
    {
        int ind = (GameOpt.MouseX - IntX - IntWWork[0]) / ProtoWidth;

        if( IsObjectMode() && (* CurItemProtos).size() )
        {
            ind += * CurProtoScroll;
            if( ind >= (int)(* CurItemProtos).size() )
                ind = (int)(* CurItemProtos).size() - 1;
            SetTabIndex(ind);

            // Switch ignore pid to draw
            if( Keyb::CtrlDwn )
            {
                uint16  pid = (* CurItemProtos)[ind].ProtoId;

                SubTab& stab = Tabs[INT_MODE_IGNORE][DEFAULT_SUB_TAB];
                auto    it = std::find(stab.ItemProtos.begin(), stab.ItemProtos.end(), pid);
                if( it != stab.ItemProtos.end() )
                    stab.ItemProtos.erase(it);
                else
                    stab.ItemProtos.push_back( (* CurItemProtos)[ind] );

                HexMngr.SwitchIgnorePid(pid);
                HexMngr.RefreshMap();
            }
            // Add to container
            else if( Keyb::AltDwn && SelectedObj.size() && SelectedObj[0].IsContainer() )
            {
                bool       add = true;
                ProtoItem* proto_item = & (* CurItemProtos)[ind];

                if( proto_item->Stackable )
                {
                    for( uint i = 0, j = (uint)SelectedObj[0].Childs.size(); i < j; i ++ )
                    {
                        if( proto_item->ProtoId == SelectedObj[0].Childs[i]->ProtoId )
                        {
                            add = false;
                            break;
                        }
                    }
                }

                if( add )
                {
                    MapObject* mobj = SelectedObj[0].MapObj;
                    ParseProto( proto_item->ProtoId, mobj->MapX, mobj->MapY, mobj );
                    SelectAdd( mobj );
                }
            }
        }
        else if( IsTileMode() && CurTileHashes->size() )
        {
            ind += *CurProtoScroll;
            if( ind >= (int)CurTileHashes->size() )
                ind = (int)CurTileHashes->size() - 1;
            SetTabIndex( ind );
        }
        else if( IsCritMode() && CurNpcProtos->size() )
        {
            ind += *CurProtoScroll;
            if( ind >= (int)CurNpcProtos->size() )
                ind = (int)CurNpcProtos->size() - 1;
            SetTabIndex( ind );
        }
        else if( IntMode == INT_MODE_INCONT )
        {
            InContObject = NULL;
            ind += InContScroll;

            if( !SelectedObj.empty() && !SelectedObj[0].Childs.empty() )
            {
                if( ind < (int)SelectedObj[0].Childs.size() )
                    InContObject = SelectedObj[0].Childs[ind];

                // Delete child
                if( Keyb::AltDwn && InContObject )
                {
                    auto it = std::find( CurProtoMap->MObjects.begin(), CurProtoMap->MObjects.end(), InContObject );
                    if( it != CurProtoMap->MObjects.end() )
                    {
                        SAFEREL( InContObject );
                        CurProtoMap->MObjects.erase( it );
                    }
                    InContObject = NULL;

                    // Reselect
                    MapObject* mobj = SelectedObj[0].MapObj;
                    SelectClear();
                    SelectAdd( mobj );
                }
                // Change child slot
                else if( Keyb::ShiftDwn && InContObject && SelectedObj[0].MapNpc )
                {
                    ProtoItem* proto_item = ItemMngr.GetProtoItem( InContObject->ProtoId );
                    const uint crtype = SelectedObj[0].MapNpc->GetCrType();
                    const uint anim1 = (proto_item->IsWeapon() ? proto_item->Weapon_Anim1 : 0);

                    if( proto_item->IsArmor() && CritType::IsCanArmor( crtype ) )
                    {
                        if( InContObject->MItem.ItemSlot != SLOT_INV )
                        {
                            InContObject->MItem.ItemSlot = SLOT_INV;
                        }
                        else
                        {
                            uint8 to_slot = proto_item->Slot;
                            to_slot = to_slot ? to_slot : SLOT_ARMOR;
                            for( uint i = 0; i < SelectedObj[0].Childs.size(); i++ )
                            {
                                MapObject* child = SelectedObj[0].Childs[i];
                                if( child->MItem.ItemSlot == to_slot )
                                    child->MItem.ItemSlot = SLOT_INV;
                            }
                            InContObject->MItem.ItemSlot = to_slot;
                        }
                    }
                    else if( !proto_item->IsArmor() && (!anim1 || CritType::IsAnim1( crtype, anim1 ) ) )
                    {
                        if( InContObject->MItem.ItemSlot == SLOT_HAND1 )
                        {
                            for( uint i = 0; i < SelectedObj[0].Childs.size(); i++ )
                            {
                                MapObject* child = SelectedObj[0].Childs[i];
                                if( child->MItem.ItemSlot == SLOT_HAND2 )
                                    child->MItem.ItemSlot = SLOT_INV;
                            }
                            InContObject->MItem.ItemSlot = SLOT_HAND2;
                        }
                        else if( InContObject->MItem.ItemSlot == SLOT_HAND2 )
                        {
                            InContObject->MItem.ItemSlot = SLOT_INV;
                        }
                        else
                        {
                            for( uint i = 0; i < SelectedObj[0].Childs.size(); i++ )
                            {
                                MapObject* child = SelectedObj[0].Childs[i];
                                if( child->MItem.ItemSlot == SLOT_HAND1 )
                                    child->MItem.ItemSlot = SLOT_INV;
                            }
                            InContObject->MItem.ItemSlot = SLOT_HAND1;
                        }
                    }
                }

                if( SelectedObj[0].MapNpc )
                {
                    ProtoItem* pitem_ext = NULL;
                    ProtoItem* pitem_armor = NULL;
                    for( uint i = 0; i < SelectedObj[0].Childs.size(); i++ )
                    {
                        MapObject* child = SelectedObj[0].Childs[i];
                        if( child->MItem.ItemSlot == SLOT_HAND2 )
                            pitem_ext = ItemMngr.GetProtoItem( child->ProtoId );
                        else if( child->MItem.ItemSlot == SLOT_ARMOR )
                            pitem_armor = ItemMngr.GetProtoItem( child->ProtoId );
                    }
                    SelectedObj[0].MapNpc->DefItemSlotArmor->Init( pitem_armor ? pitem_armor : ItemMngr.GetProtoItem( ITEM_DEF_ARMOR ) );

                    ProtoItem* pitem_main = NULL;
                    for( uint i = 0; i < SelectedObj[0].Childs.size(); i++ )
                    {
                        MapObject* child = SelectedObj[0].Childs[i];
                        if( child->MItem.ItemSlot == SLOT_HAND1 )
                        {
                            pitem_main = ItemMngr.GetProtoItem( child->ProtoId );
                            const uint anim1 = (pitem_main->IsWeapon() ? pitem_main->Weapon_Anim1 : 0);
                            if( anim1 && !CritType::IsAnim1( SelectedObj[0].MapNpc->GetCrType(), anim1 ) )
                            {
                                pitem_main = NULL;
                                child->MItem.ItemSlot = SLOT_INV;
                            }
                        }
                    }
                    SelectedObj[0].MapNpc->DefItemSlotHand->Init( pitem_main ? pitem_main : ItemMngr.GetProtoItem( ITEM_DEF_SLOT ) );
                    SelectedObj[0].MapNpc->AnimateStay();
                }
                HexMngr.RebuildLight();
            }
        }
        else if( IntMode == INT_MODE_LIST )
        {
            ind += ListScroll;

            if( ind < (int)LoadedProtoMaps.size() && CurProtoMap != LoadedProtoMaps[ind] )
            {
                HexMngr.GetScreenHexes( CurProtoMap->Header.WorkHexX, CurProtoMap->Header.WorkHexY );
                SelectClear();

                if( HexMngr.SetProtoMap( *LoadedProtoMaps[ind] ) )
                {
                    CurProtoMap = LoadedProtoMaps[ind];
                    HexMngr.FindSetCenter( CurProtoMap->Header.WorkHexX, CurProtoMap->Header.WorkHexY );
                }
            }
        }
    }
    else if( IsCurInRect( IntBCust[0], IntX, IntY ) )
        IntSetMode( INT_MODE_CUSTOM0 );
    else if( IsCurInRect( IntBCust[1], IntX, IntY ) )
        IntSetMode( INT_MODE_CUSTOM1 );
    else if( IsCurInRect( IntBCust[2], IntX, IntY ) )
        IntSetMode( INT_MODE_CUSTOM2 );
    else if( IsCurInRect( IntBCust[3], IntX, IntY ) )
        IntSetMode( INT_MODE_CUSTOM3 );
    else if( IsCurInRect( IntBCust[4], IntX, IntY ) )
        IntSetMode( INT_MODE_CUSTOM4 );
    else if( IsCurInRect( IntBCust[5], IntX, IntY ) )
        IntSetMode( INT_MODE_CUSTOM5 );
    else if( IsCurInRect( IntBCust[6], IntX, IntY ) )
        IntSetMode( INT_MODE_CUSTOM6 );
    else if( IsCurInRect( IntBCust[7], IntX, IntY ) )
        IntSetMode( INT_MODE_CUSTOM7 );
    else if( IsCurInRect( IntBCust[8], IntX, IntY ) )
        IntSetMode( INT_MODE_CUSTOM8 );
    else if( IsCurInRect( IntBCust[9], IntX, IntY ) )
        IntSetMode( INT_MODE_CUSTOM9 );
    else if( IsCurInRect( IntBItem, IntX, IntY ) )
        IntSetMode( INT_MODE_ITEM );
    else if( IsCurInRect( IntBTile, IntX, IntY ) )
        IntSetMode( INT_MODE_TILE );
    else if( IsCurInRect( IntBCrit, IntX, IntY ) )
        IntSetMode( INT_MODE_CRIT );
    else if( IsCurInRect( IntBFast, IntX, IntY ) )
        IntSetMode( INT_MODE_FAST );
    else if( IsCurInRect( IntBIgnore, IntX, IntY ) )
        IntSetMode( INT_MODE_IGNORE );
    else if( IsCurInRect( IntBInCont, IntX, IntY ) )
        IntSetMode( INT_MODE_INCONT );
    else if( IsCurInRect( IntBMess, IntX, IntY ) )
        IntSetMode( INT_MODE_MESS );
    else if( IsCurInRect( IntBList, IntX, IntY ) )
        IntSetMode( INT_MODE_LIST );
    else if( IsCurInRect( IntBScrBack, IntX, IntY ) )
    {
        if( IsObjectMode() || IsTileMode() || IsCritMode() )
        {
            (*CurProtoScroll)--;
            if( *CurProtoScroll < 0 )
                *CurProtoScroll = 0;
        }
        else if( IntMode == INT_MODE_INCONT )
        {
            InContScroll--;
            if( InContScroll < 0 )
                InContScroll = 0;
        }
        else if( IntMode == INT_MODE_LIST )
        {
            ListScroll--;
            if( ListScroll < 0 )
                ListScroll = 0;
        }
    }
    else if( IsCurInRect( IntBScrBackFst, IntX, IntY ) )
    {
        if( IsObjectMode() || IsTileMode() || IsCritMode() )
        {
            (*CurProtoScroll) -= ProtosOnScreen;
            if( *CurProtoScroll < 0 )
                *CurProtoScroll = 0;
        }
        else if( IntMode == INT_MODE_INCONT )
        {
            InContScroll -= ProtosOnScreen;
            if( InContScroll < 0 )
                InContScroll = 0;
        }
        else if( IntMode == INT_MODE_LIST )
        {
            ListScroll -= ProtosOnScreen;
            if( ListScroll < 0 )
                ListScroll = 0;
        }
    }
    else if( IsCurInRect( IntBScrFront, IntX, IntY ) )
    {
        if( IsObjectMode() && (*CurItemProtos).size() )
        {
            (*CurProtoScroll)++;
            if( *CurProtoScroll >= (int)(*CurItemProtos).size() )
                *CurProtoScroll = (int)(*CurItemProtos).size() - 1;
        }
        else if( IsTileMode() && CurTileHashes->size() )
        {
            (*CurProtoScroll)++;
            if( *CurProtoScroll >= (int)CurTileHashes->size() )
                *CurProtoScroll = (int)CurTileHashes->size() - 1;
        }
        else if( IsCritMode() && CurNpcProtos->size() )
        {
            (*CurProtoScroll)++;
            if( *CurProtoScroll >= (int)CurNpcProtos->size() )
                *CurProtoScroll = (int)CurNpcProtos->size() - 1;
        }
        else if( IntMode == INT_MODE_INCONT )
            InContScroll++;
        else if( IntMode == INT_MODE_LIST )
            ListScroll++;
    }
    else if( IsCurInRect( IntBScrFrontFst, IntX, IntY ) )
    {
        if( IsObjectMode() && (*CurItemProtos).size() )
        {
            (*CurProtoScroll) += ProtosOnScreen;
            if( *CurProtoScroll >= (int)(*CurItemProtos).size() )
                *CurProtoScroll = (int)(*CurItemProtos).size() - 1;
        }
        else if( IsTileMode() && CurTileHashes->size() )
        {
            (*CurProtoScroll) += ProtosOnScreen;
            if( *CurProtoScroll >= (int)CurTileHashes->size() )
                *CurProtoScroll = (int)CurTileHashes->size() - 1;
        }
        else if( IsCritMode() && CurNpcProtos->size() )
        {
            (*CurProtoScroll) += ProtosOnScreen;
            if( *CurProtoScroll >= (int)CurNpcProtos->size() )
                *CurProtoScroll = (int)CurNpcProtos->size() - 1;
        }
        else if( IntMode == INT_MODE_INCONT )
            InContScroll += ProtosOnScreen;
        else if( IntMode == INT_MODE_LIST )
            ListScroll += ProtosOnScreen;
    }
    else if( IsCurInRect( IntBShowItem, IntX, IntY ) )
    {
        GameOpt.ShowItem = !GameOpt.ShowItem;
        HexMngr.RefreshMap();
    }
    else if( IsCurInRect( IntBShowScen, IntX, IntY ) )
    {
        GameOpt.ShowScen = !GameOpt.ShowScen;
        HexMngr.RefreshMap();
    }
    else if( IsCurInRect( IntBShowWall, IntX, IntY ) )
    {
        GameOpt.ShowWall = !GameOpt.ShowWall;
        HexMngr.RefreshMap();
    }
    else if( IsCurInRect( IntBShowCrit, IntX, IntY ) )
    {
        GameOpt.ShowCrit = !GameOpt.ShowCrit;
        HexMngr.RefreshMap();
    }
    else if( IsCurInRect( IntBShowTile, IntX, IntY ) )
    {
        GameOpt.ShowTile = !GameOpt.ShowTile;
        HexMngr.RefreshMap();
    }
    else if( IsCurInRect( IntBShowRoof, IntX, IntY ) )
    {
        GameOpt.ShowRoof = !GameOpt.ShowRoof;
        HexMngr.RefreshMap();
    }
    else if( IsCurInRect( IntBShowFast, IntX, IntY ) )
    {
        GameOpt.ShowFast = !GameOpt.ShowFast;
        HexMngr.RefreshMap();
    }
    else if( IsCurInRect( IntBSelectItem, IntX, IntY ) )
        IsSelectItem = !IsSelectItem;
    else if( IsCurInRect( IntBSelectScen, IntX, IntY ) )
        IsSelectScen = !IsSelectScen;
    else if( IsCurInRect( IntBSelectWall, IntX, IntY ) )
        IsSelectWall = !IsSelectWall;
    else if( IsCurInRect( IntBSelectCrit, IntX, IntY ) )
        IsSelectCrit = !IsSelectCrit;
    else if( IsCurInRect( IntBSelectTile, IntX, IntY ) )
        IsSelectTile = !IsSelectTile;
    else if( IsCurInRect( IntBSelectRoof, IntX, IntY ) )
        IsSelectRoof = !IsSelectRoof;
    else if( !IntFix )
    {
        IntHold = INT_MAIN;
        IntVectX = GameOpt.MouseX - IntX;
        IntVectY = GameOpt.MouseY - IntY;
        return;
    }
    else
        return;

    IntHold = INT_BUTTON;
}

void FOMapper::IntLMouseUp()
{
    if( IntHold == INT_SELECT && HexMngr.GetHexPixel( GameOpt.MouseX, GameOpt.MouseY, SelectHX2, SelectHY2 ) )
    {
        if( CurMode == CUR_MODE_DEFAULT )
        {
            if( SelectHX1 != SelectHX2 || SelectHY1 != SelectHY2 )
            {
                HexMngr.ClearHexTrack();
                UShortPairVec h;

                if( SelectType == SELECT_TYPE_OLD )
                {
                    int fx = min( SelectHX1, SelectHX2 );
                    int tx = max( SelectHX1, SelectHX2 );
                    int fy = min( SelectHY1, SelectHY2 );
                    int ty = max( SelectHY1, SelectHY2 );

                    for( int i = fx; i <= tx; i++ )
                    {
                        for( int j = fy; j <= ty; j++ )
                        {
                            h.emplace_back( static_cast<uint16>( i ), static_cast<uint16>( j ) );
                        }
                    }
                }
                else                 // SELECT_TYPE_NEW
                {
                    HexMngr.GetHexesRect( Rect( SelectHX1, SelectHY1, SelectHX2, SelectHY2 ), h );
                }

                ItemHexVec items;
                CritVec    critters;
                for( uint i = 0, j = (uint)h.size(); i < j; i++ )
                {
                    uint16 hx = h[i].first;
                    uint16 hy = h[i].second;

                    // Items, critters
                    HexMngr.GetItems( hx, hy, items );
                    HexMngr.GetCritters( hx, hy, critters, FIND_LIFE | FIND_KO | FIND_DEAD );

                    // Tile, roof
                    if( IsSelectTile && GameOpt.ShowTile )
                        SelectAddTile( hx, hy, false );
                    if( IsSelectRoof && GameOpt.ShowRoof )
                        SelectAddTile( hx, hy, true );
                }

                for( uint k = 0; k < items.size(); k++ )
                {
                    uint16 pid = items[k]->GetProtoId();
                    if( HexMngr.IsIgnorePid( pid ) )
                        continue;
                    if( !GameOpt.ShowFast && HexMngr.IsFastPid( pid ) )
                        continue;

                    if( items[k]->IsItem() && IsSelectItem && GameOpt.ShowItem )
                        SelectAddItem( items[k] );
                    else if( items[k]->IsScenOrGrid() && IsSelectScen && GameOpt.ShowScen )
                        SelectAddItem( items[k] );
                    else if( items[k]->IsWall() && IsSelectWall && GameOpt.ShowWall )
                        SelectAddItem( items[k] );
                    else if( GameOpt.ShowFast && HexMngr.IsFastPid( pid ) )
                        SelectAddItem( items[k] );
                }

                for( uint l = 0; l < critters.size(); l++ )
                {
                    if( IsSelectCrit && GameOpt.ShowCrit )
                        SelectAddCrit( critters[l] );
                }
            }
            else
            {
                ItemHex*   item;
                CritterCl* cr;
                HexMngr.GetSmthPixel( GameOpt.MouseX, GameOpt.MouseY, item, cr );

                if( item )
                {
                    if( !HexMngr.IsIgnorePid( item->GetProtoId() ) )
                        SelectAddItem( item );
                }
                else if( cr )
                {
                    SelectAddCrit( cr );
                }
            }

            //	if(SelectedObj.size() || SelectedTile.size()) CurMode=CUR_MODE_MOVE_SELECTION;

            // Crits or item container
            if( SelectedObj.size() && SelectedObj[0].IsContainer() )
                IntSetMode( INT_MODE_INCONT );
        }

        HexMngr.RefreshMap();
    }

    IntHold = INT_NONE;
}

void FOMapper::IntMouseMove()
{
    if( IntHold == INT_SELECT )
    {
        HexMngr.ClearHexTrack();
        if( !HexMngr.GetHexPixel( GameOpt.MouseX, GameOpt.MouseY, SelectHX2, SelectHY2 ) )
        {
            if( SelectHX2 || SelectHY2 )
            {
                HexMngr.RefreshMap();
                SelectHX2 = SelectHY2 = 0;
            }
            return;
        }

        if( CurMode == CUR_MODE_DEFAULT )
        {
            if( SelectHX1 != SelectHX2 || SelectHY1 != SelectHY2 )
            {
                if( SelectType == SELECT_TYPE_OLD )
                {
                    int fx = min( SelectHX1, SelectHX2 );
                    int tx = max( SelectHX1, SelectHX2 );
                    int fy = min( SelectHY1, SelectHY2 );
                    int ty = max( SelectHY1, SelectHY2 );

                    for( int i = fx; i <= tx; i++ )
                        for( int j = fy; j <= ty; j++ )
                            HexMngr.GetHexTrack( i, j ) = 1;
                }
                else if( SelectType == SELECT_TYPE_NEW )
                {
                    UShortPairVec h;
                    HexMngr.GetHexesRect( Rect( SelectHX1, SelectHY1, SelectHX2, SelectHY2 ), h );

                    for( uint i = 0, j = (uint)h.size(); i < j; i++ )
                        HexMngr.GetHexTrack( h[i].first, h[i].second ) = 1;
                }

                HexMngr.RefreshMap();
            }
        }
        else if( CurMode == CUR_MODE_MOVE_SELECTION )
        {
            int offs_hx = (int)SelectHX2 - (int)SelectHX1;
            int offs_hy = (int)SelectHY2 - (int)SelectHY1;
            SelectHX1 = SelectHX2;
            SelectHY1 = SelectHY2;
            int offs_x = GameOpt.MouseX - SelectX;
            int offs_y = GameOpt.MouseY - SelectY;
            SelectX = GameOpt.MouseX;
            SelectY = GameOpt.MouseY;

            SelectMove( offs_hx, offs_hy, offs_x, offs_y );
            HexMngr.RefreshMap();
        }
    }
    else if( IntHold == INT_MAIN )
    {
        IntX = GameOpt.MouseX - IntVectX;
        IntY = GameOpt.MouseY - IntVectY;
    }
    else if( IntHold == INT_OBJECT )
    {
        ObjX = GameOpt.MouseX - ItemVectX;
        ObjY = GameOpt.MouseY - ItemVectY;
    }
}
