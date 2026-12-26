#include "Core.h"

#include "Client.h"
#include "ClientScriptError.h"
#include "GameOptions.h"

using namespace std;

bool FOClient::SScriptFunc::Global_get___ConsoleActive()
{
    return FOClient::ConsoleActive;
}

bool FOClient::SScriptFunc::Global_get___WorldmapActive()
{
    return FOClient::WorldmapActive;
}

bool FOClient::SScriptFunc::Global_get___WorldmapWait()
{
    return FOClient::WorldmapWait;
}

float FOClient::SScriptFunc::Global_get___WorldmapZoom()
{
    return FOClient::WorldmapZoom;
}

int FOClient::SScriptFunc::Global_get___WorldmapOffsetX()
{
    return FOClient::WorldmapOffsetX;
}

int FOClient::SScriptFunc::Global_get___WorldmapOffsetY()
{
    return FOClient::WorldmapOffsetY;
}

int FOClient::SScriptFunc::Global_get___WorldmapGroupCurX()
{
    return FOClient::WorldmapGroupCurX;
}

int FOClient::SScriptFunc::Global_get___WorldmapGroupCurY()
{
    return FOClient::WorldmapGroupCurY;
}

int FOClient::SScriptFunc::Global_get___WorldmapGroupToX()
{
    return FOClient::WorldmapGroupToX;
}

int FOClient::SScriptFunc::Global_get___WorldmapGroupToY()
{
    return FOClient::WorldmapGroupToY;
}

float FOClient::SScriptFunc::Global_get___WorldmapGroupSpeed()
{
    return FOClient::WorldmapGroupSpeed;
}

void FOClient::SScriptFunc::Global_MoveScreen( uint16 hx, uint16 hy, uint speed )
{
    if( hx >= Self->HexMngr.GetMaxHexX() || hy >= Self->HexMngr.GetMaxHexY() )
        SCRIPT_ERROR_R( "Invalid hex args." );
    if( !Self->HexMngr.IsMapLoaded() )
        SCRIPT_ERROR_R( "Map is not loaded." );
    if( !speed )
        Self->HexMngr.FindSetCenter( hx, hy );
    else
        Self->HexMngr.ScrollToHex( hx, hy, double(speed) / 1000.0, false );
}

void FOClient::SScriptFunc::Global_LockScreenScroll( CritterCl* cr )
{
    if( cr && cr->IsNotValid )
        SCRIPT_ERROR_R( "CritterCl arg nullptr." );
    Self->HexMngr.AutoScroll.LockedCritter = (cr ? cr->GetId() : 0);
}

int FOClient::SScriptFunc::Global_GetFog( uint16 zone_x, uint16 zone_y )
{
    if( !Self->Chosen || Self->Chosen->IsNotValid )
        SCRIPT_ERROR_R0( "Chosen data not valid." );
    if( zone_x >= GameOpt.GlobalMapWidth || zone_y >= GameOpt.GlobalMapHeight )
        SCRIPT_ERROR_R0( "Invalid world map pos arg." );
    return Self->WorldmapFog.Get2Bit( zone_x, zone_y );
}

void FOClient::SScriptFunc::Global_RefreshItemsCollection( int collection )
{
    switch( collection )
    {
        case ITEM_COLLECTION_INVENTORY:
            Self->ProcessItemsCollection( ITEM_COLLECTION_INVENTORY, Self->InvContInit, Self->InvCont );
            break;
        case ITEM_COLLECTION_USE:
            Self->ProcessItemsCollection( ITEM_COLLECTION_USE, Self->InvContInit, Self->UseCont );
            break;
        case ITEM_COLLECTION_BARTER:
            Self->ProcessItemsCollection( ITEM_COLLECTION_BARTER, Self->InvContInit, Self->BarterCont1 );
            break;
        case ITEM_COLLECTION_BARTER_OFFER:
            Self->ProcessItemsCollection( ITEM_COLLECTION_BARTER_OFFER, Self->BarterCont1oInit, Self->BarterCont1o );
            break;
        case ITEM_COLLECTION_BARTER_OPPONENT:
            Self->ProcessItemsCollection( ITEM_COLLECTION_BARTER_OPPONENT, Self->BarterCont2Init, Self->BarterCont2 );
            break;
        case ITEM_COLLECTION_BARTER_OPPONENT_OFFER:
            Self->ProcessItemsCollection( ITEM_COLLECTION_BARTER_OPPONENT_OFFER, Self->BarterCont2oInit, Self->BarterCont2o );
            break;
        case ITEM_COLLECTION_PICKUP:
            Self->ProcessItemsCollection( ITEM_COLLECTION_PICKUP, Self->InvContInit, Self->PupCont1 );
            break;
        case ITEM_COLLECTION_PICKUP_FROM:
            Self->ProcessItemsCollection( ITEM_COLLECTION_PICKUP_FROM, Self->PupCont2Init, Self->PupCont2 );
            break;
        default:
            SCRIPT_ERROR( "Invalid items collection." );
            break;
    }
}

int FOClient::SScriptFunc::Global_GetScroll( int scroll_element )
{
    switch( scroll_element )
    {
        case SCROLL_MESSBOX:
            return Self->MessBoxScroll;
        case SCROLL_INVENTORY:
            return Self->InvScroll;
        case SCROLL_INVENTORY_ITEM_INFO:
            return Self->InvItemInfoScroll;
        case SCROLL_PICKUP:
            return Self->PupScroll1;
        case SCROLL_PICKUP_FROM:
            return Self->PupScroll2;
        case SCROLL_USE:
            return Self->UseScroll;
        case SCROLL_BARTER:
            return Self->BarterScroll1;
        case SCROLL_BARTER_OFFER:
            return Self->BarterScroll1o;
        case SCROLL_BARTER_OPPONENT:
            return Self->BarterScroll2;
        case SCROLL_BARTER_OPPONENT_OFFER:
            return Self->BarterScroll2o;
        case SCROLL_GLOBAL_MAP_CITIES_X:
            return Self->WorldmapTabsScrX;
        case SCROLL_GLOBAL_MAP_CITIES_Y:
            return Self->WorldmapTabsScrY;
        case SCROLL_SPLIT_VALUE:
            return Self->SplitValue;
        case SCROLL_TIMER_VALUE:
            return Self->TimerValue;
        case SCROLL_PERK:
            return Self->PerkScroll;
        case SCROLL_DIALOG_TEXT:
            return Self->DlgMainTextCur;
        case SCROLL_MAP_ZOOM_VALUE:
            return Self->LmapZoom;
        case SCROLL_CHARACTER_PERKS:
            return Self->ChaSwitchScroll[CHA_SWITCH_PERKS];
        case SCROLL_CHARACTER_KARMA:
            return Self->ChaSwitchScroll[CHA_SWITCH_KARMA];
        case SCROLL_CHARACTER_KILLS:
            return Self->ChaSwitchScroll[CHA_SWITCH_KILLS];
        case SCROLL_PIPBOY_STATUS:
            return Self->PipScroll[PIP__STATUS];
        case SCROLL_PIPBOY_STATUS_QUESTS:
            return Self->PipScroll[PIP__STATUS_QUESTS];
        case SCROLL_PIPBOY_STATUS_SCORES:
            return Self->PipScroll[PIP__STATUS_SCORES];
        case SCROLL_PIPBOY_AUTOMAPS:
            return Self->PipScroll[PIP__AUTOMAPS];
        case SCROLL_PIPBOY_ARCHIVES:
            return Self->PipScroll[PIP__ARCHIVES];
        case SCROLL_PIPBOY_ARCHIVES_INFO:
            return Self->PipScroll[PIP__ARCHIVES_INFO];
        default:
            break;
    }
    return 0;
}

int ContainerMaxScroll( int items_count, int cont_height, int item_height )
{
    int height_items = cont_height / item_height;
    if( items_count <= height_items )
        return 0;
    return items_count - height_items;
}

void FOClient::SScriptFunc::Global_SetScroll( int scroll_element, int value )
{
    int* scroll = NULL;
    int  min_value = 0;
    int  max_value = 1000000000;
    switch( scroll_element )
    {
        case SCROLL_MESSBOX:
            scroll = &Self->MessBoxScroll;
            max_value = Self->MessBoxMaxScroll;
            break;
        case SCROLL_INVENTORY:
            scroll = &Self->InvScroll;
            max_value = ContainerMaxScroll( (int)Self->InvCont.size(), Self->InvWInv.H(), Self->InvHeightItem );
            break;
        case SCROLL_INVENTORY_ITEM_INFO:
            scroll = &Self->InvItemInfoScroll;
            max_value = Self->InvItemInfoMaxScroll;
            break;
        case SCROLL_PICKUP:
            scroll = &Self->PupScroll1;
            max_value = ContainerMaxScroll( (int)Self->PupCont1.size(), Self->PupWCont1.H(), Self->PupHeightItem1 );
            break;
        case SCROLL_PICKUP_FROM:
            scroll = &Self->PupScroll2;
            max_value = ContainerMaxScroll( (int)Self->PupCont2.size(), Self->PupWCont2.H(), Self->PupHeightItem2 );
            break;
        case SCROLL_USE:
            scroll = &Self->UseScroll;
            max_value = ContainerMaxScroll( (int)Self->UseCont.size(), Self->UseWInv.H(), Self->UseHeightItem );
            break;
        case SCROLL_BARTER:
            scroll = &Self->BarterScroll1;
            max_value = ContainerMaxScroll( (int)Self->BarterCont1.size(), Self->BarterWCont1.H(), Self->BarterCont1HeightItem );
            break;
        case SCROLL_BARTER_OFFER:
            scroll = &Self->BarterScroll1o;
            max_value = ContainerMaxScroll( (int)Self->BarterCont1o.size(), Self->BarterWCont1o.H(), Self->BarterCont1oHeightItem );
            break;
        case SCROLL_BARTER_OPPONENT:
            scroll = &Self->BarterScroll2;
            max_value = ContainerMaxScroll( (int)Self->BarterCont2.size(), Self->BarterWCont2.H(), Self->BarterCont2HeightItem );
            break;
        case SCROLL_BARTER_OPPONENT_OFFER:
            scroll = &Self->BarterScroll2o;
            max_value = ContainerMaxScroll( (int)Self->BarterCont2o.size(), Self->BarterWCont2o.H(), Self->BarterCont2oHeightItem );
            break;
        case SCROLL_GLOBAL_MAP_CITIES_X:
            scroll = &Self->WorldmapTabsScrX;
            break;
        case SCROLL_GLOBAL_MAP_CITIES_Y:
            scroll = &Self->WorldmapTabsScrY;
            break;
        case SCROLL_SPLIT_VALUE:
            scroll = &Self->SplitValue;
            max_value = MAX_SPLIT_VALUE - 1;
            break;
        case SCROLL_TIMER_VALUE:
            scroll = &Self->TimerValue;
            min_value = TIMER_MIN_VALUE;
            max_value = TIMER_MAX_VALUE;
            break;
        case SCROLL_PERK:
            scroll = &Self->PerkScroll;
            max_value = (int)Self->PerkCollection.size() - 1;
            break;
        case SCROLL_DIALOG_TEXT:
            scroll = &Self->DlgMainTextCur;
            max_value = Self->DlgMainTextLinesReal - Self->DlgMainTextLinesRect;
            break;
        case SCROLL_MAP_ZOOM_VALUE:
            scroll = &Self->LmapZoom;
            min_value = 2;
            max_value = 13;
            break;
        case SCROLL_CHARACTER_PERKS:
            scroll = &Self->ChaSwitchScroll[CHA_SWITCH_PERKS];
            break;
        case SCROLL_CHARACTER_KARMA:
            scroll = &Self->ChaSwitchScroll[CHA_SWITCH_KARMA];
            break;
        case SCROLL_CHARACTER_KILLS:
            scroll = &Self->ChaSwitchScroll[CHA_SWITCH_KILLS];
            break;
        case SCROLL_PIPBOY_STATUS:
            scroll = &Self->PipScroll[PIP__STATUS];
            break;
        case SCROLL_PIPBOY_STATUS_QUESTS:
            scroll = &Self->PipScroll[PIP__STATUS_QUESTS];
            break;
        case SCROLL_PIPBOY_STATUS_SCORES:
            scroll = &Self->PipScroll[PIP__STATUS_SCORES];
            break;
        case SCROLL_PIPBOY_AUTOMAPS:
            scroll = &Self->PipScroll[PIP__AUTOMAPS];
            break;
        case SCROLL_PIPBOY_ARCHIVES:
            scroll = &Self->PipScroll[PIP__ARCHIVES];
            break;
        case SCROLL_PIPBOY_ARCHIVES_INFO:
            scroll = &Self->PipScroll[PIP__ARCHIVES_INFO];
            break;
        default:
            return;
    }
    *scroll = CLAMP( value, min_value, max_value );
}

void FOClient::SScriptFunc::Global_ShowScreen( int screen, int p0, int p1, int p2 )
{
    Self->ShowScreen( screen, p0, p1, p2 );
}

void FOClient::SScriptFunc::Global_HideScreen( int screen, int p0, int p1, int p2 )
{
    if( screen )
        Self->HideScreen( screen, p0, p1, p2 );
    else
        Self->ShowScreen( CLIENT_SCREEN_NONE, p0, p1, p2 );
}

void FOClient::SScriptFunc::Global_GetHardcodedScreenPos( int screen, int& x, int& y )
{
    switch( screen )
    {
        case CLIENT_MAIN_SCREEN_LOGIN:
            x = Self->LogX;
            y = Self->LogY;
            break;
        case CLIENT_MAIN_SCREEN_REGISTRATION:
            x = Self->ChaX;
            y = Self->ChaY;
            break;
        case CLIENT_MAIN_SCREEN_GAME:
            x = Self->IntX;
            y = Self->IntY;
            break;
        case CLIENT_MAIN_SCREEN_WORLDMAP:
            x = Self->WorldmapX;
            y = Self->WorldmapY;
            break;
        case CLIENT_MAIN_SCREEN_WAIT:
            x = 0;
            y = 0;
            break;
        case CLIENT_SCREEN_INVENTORY:
            x = Self->InvX;
            y = Self->InvY;
            break;
        case CLIENT_SCREEN_PICKUP:
            x = Self->PupX;
            y = Self->PupY;
            break;
        case CLIENT_SCREEN_MINIMAP:
            x = Self->LmapX;
            y = Self->LmapY;
            break;
        case CLIENT_SCREEN_CHARACTER:
            x = Self->ChaX;
            y = Self->ChaY;
            break;
        case CLIENT_SCREEN_DIALOG:
            x = Self->DlgX;
            y = Self->DlgY;
            break;
        case CLIENT_SCREEN_BARTER:
            x = Self->DlgX;
            y = Self->DlgY;
            break;
        case CLIENT_SCREEN_PIPBOY:
            x = Self->PipX;
            y = Self->PipY;
            break;
        case CLIENT_SCREEN_FIXBOY:
            x = Self->FixX;
            y = Self->FixY;
            break;
        case CLIENT_SCREEN_MENU:
            x = Self->MoptX;
            y = Self->MoptY;
            break;
        case CLIENT_SCREEN_AIM:
            x = Self->AimX;
            y = Self->AimY;
            break;
        case CLIENT_SCREEN_SPLIT:
            x = Self->SplitX;
            y = Self->SplitY;
            break;
        case CLIENT_SCREEN_TIMER:
            x = Self->TimerX;
            y = Self->TimerY;
            break;
        case CLIENT_SCREEN_DIALOGBOX:
            x = Self->DlgboxX;
            y = Self->DlgboxY;
            break;
        case CLIENT_SCREEN_ELEVATOR:
            x = Self->ElevatorX;
            y = Self->ElevatorY;
            break;
        case CLIENT_SCREEN_SAY:
            x = Self->SayX;
            y = Self->SayY;
            break;
        case CLIENT_SCREEN_CHAR_NAME:
            x = Self->ChaNameX;
            y = Self->ChaNameY;
            break;
        case CLIENT_SCREEN_CHAR_AGE:
            x = Self->ChaAgeX;
            y = Self->ChaAgeY;
            break;
        case CLIENT_SCREEN_CHAR_SEX:
            x = Self->ChaSexX;
            y = Self->ChaSexY;
            break;
        case CLIENT_SCREEN_WM_TOWN:
            x = 0;
            y = 0;
            break;
        case CLIENT_SCREEN_INPUTBOX:
            x = Self->IboxX;
            y = Self->IboxY;
            break;
        case CLIENT_SCREEN_SKILLBOX:
            x = Self->SboxX;
            y = Self->SboxY;
            break;
        case CLIENT_SCREEN_USE:
            x = Self->UseX;
            y = Self->UseY;
            break;
        case CLIENT_SCREEN_PERK:
            x = Self->PerkX;
            y = Self->PerkY;
            break;
        default:
            x = 0;
            y = 0;
            break;
    }
}

void FOClient::SScriptFunc::Global_DrawHardcodedScreen( int screen )
{
    switch( screen )
    {
        case CLIENT_MAIN_SCREEN_LOGIN:
            Self->LogDraw();
            break;
        case CLIENT_MAIN_SCREEN_REGISTRATION:
            Self->ChaDraw( true );
            break;
        case CLIENT_MAIN_SCREEN_CREDITS:
            Self->CreditsDraw();
            break;
        case CLIENT_MAIN_SCREEN_OPTIONS:
            break;
        case CLIENT_MAIN_SCREEN_GAME:
            Self->IntDraw();
            break;
        case CLIENT_MAIN_SCREEN_WORLDMAP:
            Self->GmapDraw();
            break;
        case CLIENT_MAIN_SCREEN_WAIT:
            Self->WaitDraw();
            break;
        case CLIENT_SCREEN_INVENTORY:
            Self->InvDraw();
            break;
        case CLIENT_SCREEN_PICKUP:
            Self->PupDraw();
            break;
        case CLIENT_SCREEN_MINIMAP:
            Self->LmapDraw();
            break;
        case CLIENT_SCREEN_DIALOG:
            Self->DlgDraw( true );
            break;
        case CLIENT_SCREEN_BARTER:
            Self->DlgDraw( false );
            break;
        case CLIENT_SCREEN_PIPBOY:
            Self->PipDraw();
            break;
        case CLIENT_SCREEN_FIXBOY:
            Self->FixDraw();
            break;
        case CLIENT_SCREEN_MENU:
            Self->MoptDraw();
            break;
        case CLIENT_SCREEN_CHARACTER:
            Self->ChaDraw( false );
            break;
        case CLIENT_SCREEN_AIM:
            Self->AimDraw();
            break;
        case CLIENT_SCREEN_SPLIT:
            Self->SplitDraw();
            break;
        case CLIENT_SCREEN_TIMER:
            Self->TimerDraw();
            break;
        case CLIENT_SCREEN_DIALOGBOX:
            Self->DlgboxDraw();
            break;
        case CLIENT_SCREEN_ELEVATOR:
            Self->ElevatorDraw();
            break;
        case CLIENT_SCREEN_SAY:
            Self->SayDraw();
            break;
        case CLIENT_SCREEN_CHAR_NAME:
            Self->ChaNameDraw();
            break;
        case CLIENT_SCREEN_CHAR_AGE:
            Self->ChaAgeDraw();
            break;
        case CLIENT_SCREEN_CHAR_SEX:
            Self->ChaSexDraw();
            break;
        case CLIENT_SCREEN_WM_TOWN:
            Self->GmapTownDraw();
            break;
        case CLIENT_SCREEN_INPUTBOX:
            Self->IboxDraw();
            break;
        case CLIENT_SCREEN_SKILLBOX:
            Self->SboxDraw();
            break;
        case CLIENT_SCREEN_USE:
            Self->UseDraw();
            break;
        case CLIENT_SCREEN_PERK:
            Self->PerkDraw();
            break;
        case CLIENT_SCREEN_WM_TOWNVIEW:
            Self->TViewDraw();
            break;
        default:
            break;
    }
}
