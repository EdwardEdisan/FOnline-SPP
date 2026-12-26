#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Script.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void FOClient::ShowMainScreen( int new_screen )
{
    while( GetActiveScreen() != CLIENT_SCREEN_NONE )
        ShowScreen( CLIENT_SCREEN_NONE );
    int prev_main_screen = ScreenModeMain;
    if( ScreenModeMain )
        RunScreenScript( false, ScreenModeMain, -1, 0, 0 );
    ScreenModeMain = new_screen;
    RunScreenScript( true, new_screen, -1, 0, 0 );

    WorldmapActive = false;

    switch( GetMainScreen() )
    {
        case CLIENT_MAIN_SCREEN_LOGIN:
            SetCurMode( CURSOR_DEFAULT );
            LogFocus = IFACE_LOG_NAME;
            ScreenFadeOut();
            break;
        case CLIENT_MAIN_SCREEN_REGISTRATION:
            SetCurMode( CURSOR_DEFAULT );
            if( !RegNewCr )
            {
                RegNewCr = new CritterCl();
                RegNewCr->InitForRegistration();
            }
            memzero( ChaSkillUp, sizeof(ChaSkillUp) );
            ChaUnspentSkillPoints = RegNewCr->Params[ST_UNSPENT_SKILL_POINTS];
            ChaX = (MODE_WIDTH - RegWMain.W() ) / 2;
            ChaY = (MODE_HEIGHT - RegWMain.H() ) / 2;
            ChaMouseMove( true );
            ScreenFadeOut();
            break;
        case CLIENT_MAIN_SCREEN_CREDITS:
            CreditsNextTick = Timer::FastTick();
            CreditsYPos = MODE_HEIGHT;
            CreaditsExt = Keyb::ShiftDwn;
            break;
        case CLIENT_MAIN_SCREEN_GAME:
            SetCurMode( CURSOR_DEFAULT );
            break;
        case CLIENT_MAIN_SCREEN_WORLDMAP:
            SetCurMode( CURSOR_DEFAULT );
            GmapMouseMove();
            break;
        case CLIENT_MAIN_SCREEN_WAIT:
            SetCurMode( CURSOR_WAIT );
            if( prev_main_screen != CLIENT_MAIN_SCREEN_WAIT )
            {
                ScreenEffects.clear();
                WaitPic = ResMngr.GetRandomSplash();
            }
            break;
        default:
            break;
    }

    MessBoxGenerate();
}

int FOClient::GetActiveScreen( IntVec** screens /* = NULL */ )
{
    static IntVec active_screens;
    active_screens.clear();

    if( Script::PrepareContext( ClientFunctions.GetActiveScreens, _FUNC_, "Game" ) )
    {
        ScriptArray* arr = Script::CreateArray( "int[]" );
        if( arr )
        {
            Script::SetArgObject( arr );
            if( Script::RunPrepared() )
                Script::AssignScriptArrayInVector( active_screens, arr );
            arr->Release();
        }
    }

    if( screens )
        *screens = &active_screens;
    int active = (active_screens.size() ? active_screens.back() : CLIENT_SCREEN_NONE);
    if( active >= CLIENT_MAIN_SCREEN_LOGIN && active <= CLIENT_MAIN_SCREEN_WAIT )
        active = CLIENT_SCREEN_NONE;
    return active;
}

bool FOClient::IsScreenPresent( int screen )
{
    IntVec* active_screens;
    GetActiveScreen( &active_screens );
    return std::find( active_screens->begin(), active_screens->end(), screen ) != active_screens->end();
}

void FOClient::ShowScreen( int screen, int p0, int p1, int p2 )
{
    SmthSelected smth = TargetSmth;
    ConsoleLastKey = 0;
    ConsoleLastKeyText = "";
    ShowScreenType = 0;
    ShowScreenParam = 0;
    ShowScreenNeedAnswer = false;
    IfaceHold = IFACE_NONE;
    Timer::StartAccelerator( ACCELERATE_NONE );
    DropScroll();

    if( screen == CLIENT_SCREEN_NONE )
    {
        int s = GetActiveScreen();
        if( p0 == -1 )
            SetCurMode( CURSOR_DEFAULT );
        else if( p0 == -2 )
            SetLastCurMode();
        if( s != CLIENT_SCREEN_NONE )
            RunScreenScript( false, s, p0, p1, p2 );
        return;
    }

	//    Needed to fix smart cursor (using tool to scavenge/harvest) hiding mouse pointer while iface screens (Character, Inventory, etc) are activated.
	GameOpt.HideCursor = false;

    switch( screen )
    {
        case CLIENT_SCREEN_INVENTORY:
            SetCurMode( CURSOR_HAND );
            CollectContItems();
            InvHoldId = 0;
            InvScroll = 0;
            InvItemInfo = "";
            InvMouseMove();
            break;
        case CLIENT_SCREEN_PICKUP:
            SetCurMode( CURSOR_HAND );
            CollectContItems();
            PupScroll1 = 0;
            PupScroll2 = 0;
            PupMouseMove();
            break;
        case CLIENT_SCREEN_MINIMAP:
            SetCurMode( CURSOR_DEFAULT );
            //	LmapHold=LMAP_NONE;
            LmapPrepareMap();
            LmapMouseMove();
            break;
        case CLIENT_SCREEN_CHARACTER:
            SetCurMode( CURSOR_DEFAULT );
            memzero( ChaSkillUp, sizeof(ChaSkillUp) );
            if( Chosen )
                ChaUnspentSkillPoints = Chosen->Params[ST_UNSPENT_SKILL_POINTS];
            memzero( ChaSwitchScroll, sizeof(ChaSwitchScroll) );
            if( !Chosen || (ChaSkilldexPic >= (int)SKILLDEX_PARAM( PERK_BEGIN ) && ChaSkilldexPic <= (int)SKILLDEX_PARAM( PERK_END ) && !Chosen->IsRawParam( ChaSkilldexPic ) ) )
            {
                ChaSkilldexPic = -1;
                ChaName[0] = 0;
                ChaDesc[0] = 0;
            }
            ChaPrepareSwitch();
            ChaMouseMove( false );
            break;
        case CLIENT_SCREEN_DIALOG:
            SetCurMode( CURSOR_DEFAULT );
            DlgMouseMove( true );
            break;
        case CLIENT_SCREEN_BARTER:
            SetCurMode( CURSOR_DEFAULT );
            BarterHoldId = 0;
            BarterIsPlayers = false;
            break;
        case CLIENT_SCREEN_PIPBOY:
            SetCurMode( CURSOR_DEFAULT );
            PipMode = PIP__STATUS;
            PipMouseMove();
            break;
        case CLIENT_SCREEN_FIXBOY:
            SetCurMode( CURSOR_DEFAULT );
            FixMode = FIX_MODE_LIST;
            FixCurCraft = -1;
            FixGenerate( FIX_MODE_LIST );
            FixMouseMove();
            break;
        case CLIENT_SCREEN_MENU:
            SetCurMode( CURSOR_DEFAULT );
            break;
        case CLIENT_SCREEN_AIM:
        {
            AimTargetId = 0;
            if( !smth.IsCritter() )
                break;
            CritterCl* cr = GetCritter( smth.GetId() );
            if( !cr )
                break;
            AimTargetId = cr->GetId();
            SetCurMode( CURSOR_DEFAULT );
            AimPic = AimGetPic( cr, "frm" );
            if( !AimPic )
                AimPic = AimGetPic( cr, "png" );
            if( !AimPic )
                AimPic = AimGetPic( cr, "bmp" );
            AimMouseMove();
            break;
        }
        case CLIENT_SCREEN_SAY:
            SetCurMode( CURSOR_DEFAULT );
            SayType = DIALOGSAY_NONE;
            SayTitle = MsgGame->GetStr( STR_SAY_TITLE );
            SayOnlyNumbers = false;
            break;
        case CLIENT_SCREEN_SPLIT:
            SetCurMode( CURSOR_DEFAULT );
            break;
        case CLIENT_SCREEN_TIMER:
            SetCurMode( CURSOR_DEFAULT );
            break;
        case CLIENT_SCREEN_DIALOGBOX:
            SetCurMode( CURSOR_DEFAULT );
            DlgboxType = DIALOGBOX_NONE;
            DlgboxWait = 0;
            Str::Copy( DlgboxText, "" );
            DlgboxButtonsCount = 0;
            DlgboxSelectedButton = 0;
            break;
        case CLIENT_SCREEN_ELEVATOR:
            SetCurMode( CURSOR_DEFAULT );
            break;
        case CLIENT_SCREEN_CHAR_NAME:
            SetCurMode( CURSOR_DEFAULT );
            IfaceHold = IFACE_CHA_NAME_NAME;
            ChaNameX = ChaX + ChaNameWMain[0];
            ChaNameY = ChaY + ChaNameWMain[1];
            break;
        case CLIENT_SCREEN_CHAR_AGE:
            SetCurMode( CURSOR_DEFAULT );
            ChaAgeX = ChaX + ChaAgeWMain[0];
            ChaAgeY = ChaY + ChaAgeWMain[1];
            if( !IsMainScreen( CLIENT_MAIN_SCREEN_REGISTRATION ) )
                ShowScreen( CLIENT_SCREEN_NONE );
            break;
        case CLIENT_SCREEN_CHAR_SEX:
            SetCurMode( CURSOR_DEFAULT );
            ChaSexX = ChaX + ChaSexWMain[0];
            ChaSexY = ChaY + ChaSexWMain[1];
            if( !IsMainScreen( CLIENT_MAIN_SCREEN_REGISTRATION ) )
                ShowScreen( CLIENT_SCREEN_NONE );
            break;
        case CLIENT_SCREEN_WM_TOWN:
        {
            SetCurMode( CURSOR_DEFAULT );
            GmapTownTextPos.clear();
            GmapTownText.clear();

            GmapTownPic = NULL;
            GmapTownPicPos[0] = 0;
            GmapTownPicPos[1] = 0;
            GmapTownPicPos[2] = MODE_WIDTH;
            GmapTownPicPos[3] = MODE_HEIGHT;
            int pic_offsx = 0;
            int pic_offsy = 0;
            uint16 loc_pid = GmapTownLoc.LocPid;

            AnyFrames* anim = ResMngr.GetIfaceAnim( Str::GetHash( MsgGM->GetStr( STR_GM_PIC_( loc_pid ) ) ) );
            if( !anim )
            {
                RunScreenScript( true, screen, p0, p1, p2 );
                ShowScreen( CLIENT_SCREEN_NONE );
                return;
            }
            SpriteInfo* si = SprMngr.GetSpriteInfo( anim->GetCurSprId() );

            GmapTownPic = anim;
            pic_offsx = (MODE_WIDTH - si->Width) / 2;
            pic_offsy = (MODE_HEIGHT - si->Height) / 2;
            GmapTownPicPos[0] = pic_offsx;
            GmapTownPicPos[1] = pic_offsy;
            GmapTownPicPos[2] = pic_offsx + si->Width;
            GmapTownPicPos[3] = pic_offsy + si->Height;

            uint entrance = MsgGM->GetInt( STR_GM_ENTRANCE_COUNT_( loc_pid ) );
            if( !entrance )
                break;

            for( uint i = 0; i < entrance; i++ )
            {
                int x = MsgGM->GetInt( STR_GM_ENTRANCE_PICX_( loc_pid, i ) ) + pic_offsx;
                int y = MsgGM->GetInt( STR_GM_ENTRANCE_PICY_( loc_pid, i ) ) + pic_offsy;

                GmapTownTextPos.push_back( Rect( x, y, MODE_WIDTH, MODE_HEIGHT ) );
                GmapTownText.push_back( string( MsgGM->GetStr( STR_GM_ENTRANCE_NAME_( loc_pid, i ) ) ) );
            }

            if( GmapTownLoc.LocId != WorldmapShowEntrancesLocId || Timer::FastTick() >= WorldmapNextShowEntrancesTick )
            {
                Net_SendRuleGlobal( GM_CMD_ENTRANCES, GmapTownLoc.LocId );
                WorldmapShowEntrancesLocId = GmapTownLoc.LocId;
                WorldmapNextShowEntrancesTick = Timer::FastTick() + GM_ENTRANCES_SEND_TIME;
            }
            break;
        }
        case CLIENT_SCREEN_INPUTBOX:
            SetCurMode( CURSOR_DEFAULT );
            IboxMode = IBOX_MODE_NONE;
            IboxHolodiskId = 0;
            IboxTitleCur = 0;
            IboxTextCur = 0;
            break;
        case CLIENT_SCREEN_SKILLBOX:
            SetCurMode( CURSOR_DEFAULT );
            break;
        case CLIENT_SCREEN_USE:
            SetCurMode( CURSOR_HAND );
            CollectContItems();
            UseHoldId = 0;
            UseScroll = 0;
            UseMouseMove();
            break;
        case CLIENT_SCREEN_PERK:
            SetCurMode( CURSOR_DEFAULT );
            PerkScroll = 0;
            PerkCurPerk = -1;
            PerkPrepare();
            PerkMouseMove();
            break;
        case CLIENT_SCREEN_WM_TOWNVIEW:
            SetCurMode( CURSOR_DEFAULT );
            TViewShowCountours = false;
            TViewType = TOWN_VIEW_FROM_NONE;
            TViewGmapLocId = 0;
            TViewGmapLocEntrance = 0;
            break;
        default:
            break;
    }
    RunScreenScript( true, screen, p0, p1, p2 );
}

void FOClient::HideScreen( int screen, int p0, int p1, int p2 )
{
    RunScreenScript( false, screen, p0, p1, p2 );
}

void FOClient::RunScreenScript( bool show, int screen, int p0, int p1, int p2 )
{
    if( Script::PrepareContext( ClientFunctions.ScreenChange, _FUNC_, "Game" ) )
    {
        Script::SetArgBool( show );
        Script::SetArgUInt( screen );
        Script::SetArgUInt( p0 );
        Script::SetArgUInt( p1 );
        Script::SetArgUInt( p2 );
        Script::RunPrepared();
    }
}
