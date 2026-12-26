#include "Core.h"

#include "Client.h"
#include "CraftManager.h"
#include "GameOptions.h"
#include "ItemManager.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void FOClient::FixGenerate( int fix_mode )
{
    if( !Chosen )
    {
        ShowScreen( CLIENT_SCREEN_NONE );
        return;
    }

    FixMode = fix_mode;

    if( fix_mode == FIX_MODE_LIST )
    {
        FixCraftLst.clear();

        CraftItemVec true_crafts;
        MrFixit.GetShowCrafts( Chosen, true_crafts );

        SCraftVec scraft_vec;
        UIntVec script_craft;
        for( uint i = 0, cur_height = 0; i < true_crafts.size(); ++i )
        {
            CraftItem* craft = true_crafts[i];

            if( craft->Script.length() )
            {
                script_craft.push_back( craft->Num );
                if( !FixShowCraft.count( craft->Num ) )
                    continue;
            }

            Rect pos( FixWWin[0], FixWWin[1] + cur_height, FixWWin[2], FixWWin[1] + cur_height + 100 );
            int line_height = SprMngr.GetLinesHeight( FixWWin.W(), 0, craft->Name.c_str(), fixboyFont );
			line_height += 2;

            cur_height += line_height;
            pos.B = FixWWin[1] + cur_height;

            if( (int)cur_height > FixWWin.H() )
            {
                FixCraftLst.push_back( scraft_vec );
                scraft_vec.clear();

                i--;
                cur_height = 0;
                continue;
            }

			bool needSkill = true;
			needSkill = MrFixit.IsTrueSkillCraft(Chosen, craft->Num);
            scraft_vec.push_back( SCraft( pos, craft->Name, craft->Num, MrFixit.IsTrueCraft( Chosen, craft->Num ),
				MrFixit.IsTrueItems(Chosen, craft->NeedItems, craft->NeedItemsVal, craft->NeedItemsOr), needSkill, MrFixit.GetMaxNumCrafts(Chosen, craft->NeedItems, craft->NeedItemsVal) ) );
        }

        if( !scraft_vec.empty() )
            FixCraftLst.push_back( scraft_vec );
        if( script_craft.size() && Timer::FastTick() >= FixNextShowCraftTick )
            Net_SendCraftAsk( script_craft );
    }
    else if( fix_mode == FIX_MODE_FIXIT )
    {
        SCraftVec* cur_vec = GetCurSCrafts();
        if( !cur_vec || FixCurCraft >= (int)cur_vec->size() )
        {
            ShowScreen( CLIENT_SCREEN_NONE );
            return;
        }

        SCraft* scraft = &(*cur_vec)[FixCurCraft];
        CraftItem* craft = MrFixit.GetCraft( scraft->Num );

        if( !craft )
        {
            ShowScreen( CLIENT_SCREEN_NONE );
            return;
        }

        Rect r( FixWWin[0], FixWWin[1], FixWWin[2], FixWWin[1] );
        string str;
        int x;

        for( uint i = 0, j = (uint)FixDrawComp.size(); i < j; i++ )
            delete FixDrawComp[i];
        FixDrawComp.clear();

        // Out items
        UInt8Vec tmp_vec;            // Temp vector
        for( uint i = 0; i < craft->OutItems.size(); i++ )
            tmp_vec.push_back( 0 );  // Push AND
        FixGenerateItems( craft->OutItems, craft->OutItemsVal, tmp_vec, str, r, x, FixResultImageWidth, FixResultImageHeight, true);

        // About
        if( craft->Info.length() )
        {
            str = "\n";
			if ((craft->Info).length() < FixMaxInfoLength) {
				str += craft->Info;
			} else {
				str += craft->Info.substr(0, FixMaxInfoLength) + "...";
			}
			str += "\n";
            FixGenerateStrLine( str, r );
        }

        // Need params
        if( craft->NeedPNum.size() )
        {
            str = "\n";
            str += MsgGame->GetStr( STR_FIX_PARAMS );
            str += "\n";
            for( uint i = 0, j = (uint)craft->NeedPNum.size(); i < j; i++ )
            {
                // Need
                str += MsgGame->GetStr( STR_PARAM_NAME_( craft->NeedPNum[i] ) );
                str += " ";
                str += Str::ItoA( craft->NeedPVal[i] );

                if( craft->NeedPNum[i] >= SKILL_BEGIN && craft->NeedPNum[i] <= SKILL_END )
                    str += "%";

                // You have
				if (Chosen->GetParam(craft->NeedPNum[i]) < craft->NeedPVal[i]) {
					str += "|4290797568 ";
				}
				str += " (";
                str += MsgGame->GetStr( STR_FIX_YOUHAVE );
                str += Str::ItoA( Chosen->GetParam( craft->NeedPNum[i] ) );
                str += ")";
				//str += "|4290797568 ";

                // And, or
                if( i == j - 1 )
                    break;

                str += "\n";
                if( craft->NeedPOr[i] )
                    str += MsgGame->GetStr( STR_OR );
                else
                    str += MsgGame->GetStr( STR_AND );
            }
            FixGenerateStrLine( str, r );
        }

        // Need tools
        if( craft->NeedTools.size() )
        {
            str = "\n";
            str += MsgGame->GetStr( STR_FIX_TOOLS );
            FixGenerateStrLine( str, r );
            FixGenerateItems( craft->NeedTools, craft->NeedToolsVal, craft->NeedToolsOr, str, r, x, FixToolsImageWidth, FixToolsImageHeight);
        }

        // Need items
        if( craft->NeedItems.size() )
        {
            str = "\n";
            str += MsgGame->GetStr( STR_FIX_ITEMS );
            FixGenerateStrLine( str, r );
            FixGenerateItems( craft->NeedItems, craft->NeedItemsVal, craft->NeedItemsOr, str, r, x, FixIngredientsImageWidth, FixIngredientsImageHeight);
        }
    }
    else if( fix_mode == FIX_MODE_RESULT )
    {
        FixResultStr = "ERROR RESULT";

        switch( FixResult )
        {
            case CRAFT_RESULT_NONE:
                FixResultStr = "...";
                break;
            case CRAFT_RESULT_SUCC:
                FixResultStr = MsgGame->GetStr( STR_FIX_SUCCESS );
                break;
            case CRAFT_RESULT_FAIL:
                FixResultStr = MsgGame->GetStr( STR_FIX_FAIL );
                break;
            case CRAFT_RESULT_TIMEOUT:
                FixResultStr = MsgGame->GetStr( STR_FIX_TIMEOUT );
                break;
            default:
                break;
        }
    }
}

void FOClient::FixGenerateStrLine( string& str, Rect& r )
{
    r.B += SprMngr.GetLinesHeight( FixWWin.W(), 0, str.c_str(), pipboyFont );
    FixDrawComp.push_back( new FixDrawComponent( r, str ) );
    r.T = r.B;
}

void FOClient::FixGenerateItems( UInt16Vec& items_vec, UIntVec& val_vec, UInt8Vec& or_vec, string& str, Rect& r, int& x, int width, int height, bool ignoreNeedColoring)
{
    str = "";
    for( uint i = 0, j = (uint)items_vec.size(); i < j; i++ )
    {
        uint color = COLOR_TEXT_LGREEN;
        str += "|";
        str += Str::FormatBuf( "%u", color );
        str += " ";

		if( i > 0 )
        {
			color = COLOR_TEXT_DGREEN;
			str += "|";
			str += Str::FormatBuf("%u", color);
			str += " ";
			if( or_vec[i - 1] )
                str += MsgGame->GetStr( STR_OR );
            else
                str += MsgGame->GetStr( STR_AND );
        }

		if (!ignoreNeedColoring) {
			if (Chosen->CountItemPid(items_vec[i]) < val_vec[i]) {
				color = COLOR_ARGB(0xFF, 0xAA, 0x66, 0x00);
			} else {
				color = COLOR_TEXT_LGREEN;
			}
			str += "|";
			str += Str::FormatBuf("%u", color);
			str += " ";
		}

        ProtoItem* proto = ItemMngr.GetProtoItem( items_vec[i] );
        if( !proto )
            str += "???";
        else
            str += MsgItem->GetStr( proto->ProtoId * 100 );

        if( val_vec[i] > 1 )
        {
            str += " ";
            str += Str::UItoA( val_vec[i] );
            str += " ";
            str += MsgGame->GetStr( STR_FIX_PIECES );
        }

    }
	str += "\n";
    FixGenerateStrLine( str, r );

    x = FixWWin[0] + FixWWin.W() / 2 - width / 2 * (uint)items_vec.size();
    for( uint i = 0, j = (uint)items_vec.size(); i < j; i++, x += width )
    {
        ProtoItem* proto = ItemMngr.GetProtoItem( items_vec[i] );
        if( !proto )
            continue;

        AnyFrames* anim = ResMngr.GetInvAnim( proto->PicInv );
        if( !anim )
            continue;

        Rect r2 = r;
        r2.L = x;
        r2.R = x + width;
        r2.B += height;

        FixDrawComp.push_back( new FixDrawComponent( r2, anim ) );
    }
    r.B += height;
    r.T = r.B;
}


int FOClient::GetMouseCraft()
{
    if( IfaceHold != IFACE_NONE )
        return -1;
    if( !IsCurInRect( FixWWin, FixX, FixY ) )
        return -1;

    SCraftVec* cur_vec = GetCurSCrafts();
    if( !cur_vec )
        return -1;

    for( uint i = 0, j = (uint)cur_vec->size(); i < j; i++ )
    {
        SCraft* scraft = &(*cur_vec)[i];
        if( IsCurInRect( scraft->Pos, FixX, FixY ) )
            return i;
    }

    return -1;
}

FOClient::SCraftVec* FOClient::GetCurSCrafts()
{
    if( FixCraftLst.empty() )
        return NULL;
    if( FixScrollLst >= (int)FixCraftLst.size() )
        FixScrollLst = (int)FixCraftLst.size() - 1;
    return &FixCraftLst[FixScrollLst];
}

void FOClient::FixDraw()
{
    SprMngr.DrawSprite( FixMainPic, FixWMain[0] + FixX, FixWMain[1] + FixY );

    switch( IfaceHold )
    {
        case IFACE_FIX_SCRUP:
            SprMngr.DrawSprite( FixPBScrUpDn, FixBScrUp[0] + FixX, FixBScrUp[1] + FixY );
            break;
        case IFACE_FIX_SCRDN:
            SprMngr.DrawSprite( FixPBScrDnDn, FixBScrDn[0] + FixX, FixBScrDn[1] + FixY );
            break;
        case IFACE_FIX_DONE:
            SprMngr.DrawSprite( FixPBDoneDn, FixBDone[0] + FixX, FixBDone[1] + FixY );
            break;
        case IFACE_FIX_FIX:
            SprMngr.DrawSprite( FixPBFixDn, FixBFix[0] + FixX, FixBFix[1] + FixY );
            break;
        default:
            break;
    }

    if( FixMode != FIX_MODE_FIXIT )
        SprMngr.DrawSprite( FixPBFixDn, FixBFix[0] + FixX, FixBFix[1] + FixY );

    if( FixMode == FIX_MODE_FIXIT )
    {
        for( uint i = 0, j = (uint)FixDrawComp.size(); i < j; i++ )
        {
            FixDrawComponent* c = FixDrawComp[i];
            if( !c->IsText )
                SprMngr.DrawSpriteSize( c->Anim, c->Place.L + FixX, c->Place.T + FixY, (float)c->Place.W(), (float)c->Place.H(), false, true );
        }
    }

    SprMngr.Flush();

    switch( FixMode )
    {
        case FIX_MODE_LIST:
        {
            // Crafts names
            SCraftVec* cur_vec = GetCurSCrafts();
            if( !cur_vec )
                break;

            for( uint i = 0, j = (uint)cur_vec->size(); i < j; i++ )
            {
                SCraft* scraft = &(*cur_vec)[i];
                uint col = COLOR_TEXT;
				if (!scraft->IsTrue) {
					if (!scraft->HaveSkill) {
						col = 0xFF404040;		//	darkgrey
					} else if (scraft->HaveMats) {
						col = 0xFFCA6600;		//	COLOR_DARKISHORANGE
					} else {
						col = COLOR_TEXT_DRED;
					}
				}
                if( i == (uint)FixCurCraft )
                {
                    if( IfaceHold == IFACE_FIX_CHOOSE )
                        col = COLOR_TEXT_DBLUE;
                    else
                        col = COLOR_TEXT_DGREEN;
                }

                SprMngr.DrawStr( Rect( scraft->Pos, FixX, FixY ), scraft->Name.c_str(), 0, col, fixboyFont );
				if (scraft->MaxPossibleCrafts > 0) {
					Rect amountDrawPos = Rect(scraft->Pos.R - 50, scraft->Pos.T, scraft->Pos.R, scraft->Pos.B);
					SprMngr.DrawStr(Rect(amountDrawPos, FixX, FixY), std::to_string(static_cast<unsigned long long>(scraft->MaxPossibleCrafts)).c_str(), FONT_FLAG_CENTERX, col, fixboyFont);
				}
            }

            // Number of page
            char str[64];
            Str::Format( str, "%u/%u", FixScrollLst + 1, FixCraftLst.size() );
            SprMngr.DrawStr( Rect( FixWWin[2] - 10 + FixX, FixWWin[3] - 5 + FixY, FixWWin[2] + 20 + FixX, FixWWin[3] + FixY ), str, FONT_FLAG_NOBREAK | FONT_FLAG_CENTERR, COLOR_TEXT, fixboyFont);
            break;
        }
        case FIX_MODE_FIXIT:
        {
            for( uint i = 0, j = (uint)FixDrawComp.size(); i < j; i++ )
            {
                FixDrawComponent* c = FixDrawComp[i];
				if (c->IsText) {
					SprMngr.DrawStr(Rect(c->Place, FixX, FixY), c->Text.c_str(), FONT_FLAG_CENTERX, 0U, fixboyFont);
				}
            }
            break;
        }
        case FIX_MODE_RESULT:
        {
            SprMngr.DrawStr( Rect( FixWWin, FixX, FixY ), FixResultStr.c_str(), FONT_FLAG_CENTERX, 0U, fixboyFont);
            break;
        }
        default:
            break;
    }
}

void FOClient::FixLMouseDown()
{
    IfaceHold = IFACE_NONE;
    if( !IsCurInRect( FixWMain, FixX, FixY ) )
        return;

    if( IsCurInRect( FixBScrUp, FixX, FixY ) )
        IfaceHold = IFACE_FIX_SCRUP;
    else if( IsCurInRect( FixBScrDn, FixX, FixY ) )
        IfaceHold = IFACE_FIX_SCRDN;
    else if( IsCurInRect( FixBDone, FixX, FixY ) )
        IfaceHold = IFACE_FIX_DONE;
    else if( IsCurInRect( FixBFix, FixX, FixY ) )
        IfaceHold = IFACE_FIX_FIX;
    else if( FixMode == FIX_MODE_LIST && IsCurInRect( FixWWin, FixX, FixY ) )
    {
        FixCurCraft = GetMouseCraft();
        if( FixCurCraft != -1 )
            IfaceHold = IFACE_FIX_CHOOSE;
    }

    if( IfaceHold != IFACE_NONE )
        return;

    FixVectX = GameOpt.MouseX - FixX;
    FixVectY = GameOpt.MouseY - FixY;
    IfaceHold = IFACE_FIX_MAIN;
}

void FOClient::FixLMouseUp()
{
    switch( IfaceHold )
    {
        case IFACE_FIX_SCRUP:
        {
            if( !IsCurInRect( FixBScrUp, FixX, FixY ) )
                break;

            if( FixMode == FIX_MODE_LIST )
            {
                if( FixScrollLst > 0 )
                    FixScrollLst--;
            }
            else if( FixMode == FIX_MODE_FIXIT )
            {
                if( FixScrollFix > 0 )
                    FixScrollFix--;
            }
            break;
        }
        case IFACE_FIX_SCRDN:
        {
            if( !IsCurInRect( FixBScrDn, FixX, FixY ) )
                break;

            if( FixMode == FIX_MODE_LIST )
            {
                if( FixScrollLst < (int)FixCraftLst.size() - 1 )
                    FixScrollLst++;
            }
            else if( FixMode == FIX_MODE_FIXIT )
            {
                if( FixScrollFix < (int)FixCraftFix.size() - 1 )
                    FixScrollFix++;
            }
            break;
        }
        case IFACE_FIX_DONE:
        {
            if( !IsCurInRect( FixBDone, FixX, FixY ) )
                break;

            if( FixMode != FIX_MODE_LIST )
                FixGenerate( FIX_MODE_LIST );
            else
                ShowScreen( CLIENT_SCREEN_NONE );
            break;
        }
        case IFACE_FIX_FIX:
        {
            if( !IsCurInRect( FixBFix, FixX, FixY ) )
                break;
            if( FixMode != FIX_MODE_FIXIT )
                break;

            SCraftVec* cur_vec = GetCurSCrafts();
            if( !cur_vec )
                break;
            if( FixCurCraft >= (int)cur_vec->size() )
                break;

            SCraft& craft = (*cur_vec)[FixCurCraft];
            uint num = craft.Num;

            FixResult = CRAFT_RESULT_NONE;
            FixGenerate( FIX_MODE_RESULT );
            Net_SendCraft( num );
            WaitPing();
            break;
        }
        case IFACE_FIX_CHOOSE:
        {
            if( FixMode != FIX_MODE_LIST )
                break;
            if( FixCurCraft < 0 )
                break;
            IfaceHold = IFACE_NONE;
            if( FixCurCraft != GetMouseCraft() )
                break;
            SCraftVec* cur_vec = GetCurSCrafts();
            if( !cur_vec )
                break;
            if( FixCurCraft >= (int)cur_vec->size() )
                break;

            FixGenerate( FIX_MODE_FIXIT );
            break;
        }
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::FixRMouseDown() {
	/*
	if (FixMode == FIX_MODE_FIXIT && IsCurInRect(FixWWin, FixX, FixY)) {
		FixGenerate(FIX_MODE_LIST);
	}
	*/
}

void FOClient::FixRMouseUp() {
	if (FixMode == FIX_MODE_FIXIT && IsCurInRect(FixWWin, FixX, FixY)) {
		FixGenerate(FIX_MODE_LIST);
	}
	if (FixMode == FIX_MODE_RESULT && IsCurInRect(FixWWin, FixX, FixY)) {
		FixGenerate(FIX_MODE_LIST);
	}
}

void FOClient::FixMouseMove()
{
    if( FixMode == FIX_MODE_LIST && IfaceHold == IFACE_NONE )
        FixCurCraft = GetMouseCraft();

    if( IfaceHold == IFACE_FIX_MAIN )
    {
        FixX = GameOpt.MouseX - FixVectX;
        FixY = GameOpt.MouseY - FixVectY;

        if( FixX < 0 )
            FixX = 0;
        if( FixX + FixWMain[2] > MODE_WIDTH )
            FixX = MODE_WIDTH - FixWMain[2];
        if( FixY < 0 )
            FixY = 0;
        if( FixY + FixWMain[3] > MODE_HEIGHT )
            FixY = MODE_HEIGHT - FixWMain[3];
    }
}
