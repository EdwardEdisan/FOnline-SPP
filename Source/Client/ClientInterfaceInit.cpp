#include "Core.h"
#include "Client.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "Log.h"
#include "ResourceManager.h"
#include "Text.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

bool FOClient::IfaceLoadRect( Rect& comp, const char* name )
{
    char res[MAX_FOTEXT];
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

void FOClient::IfaceLoadRect2( Rect& comp, const char* name, int ox, int oy )
{
    if( IfaceLoadRect( comp, name ) )
        comp = Rect( comp, ox, oy );
}

void FOClient::IfaceLoadSpr( AnyFrames*& comp, const char* name )
{
    char res[MAX_FOTEXT];
    if( !IfaceIni.GetStr( name, "none.png", res ) )
        WriteLog( "Signature<%s> not found.\n", name );
    SprMngr.SurfType = RES_IFACE;
    comp = SprMngr.LoadAnimation( res, PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    if( comp == SpriteManager::DummyAnimation )
        WriteLog( "File<%s> not found.\n", res );
    SprMngr.SurfType = RES_NONE;
}

void FOClient::IfaceLoadAnim( uint& comp, const char* name )
{
    char res[MAX_FOTEXT];
    if( !IfaceIni.GetStr( name, "none.png", res ) )
        WriteLog( "Signature<%s> not found.\n", name );
    if( !(comp = AnimLoad( res, PATH_ART_INTRFACE, RES_IFACE ) ) )
        WriteLog( "Can't load animation<%s>.\n", res );
}

void FOClient::IfaceLoadArray( IntVec& arr, const char* name )
{
    char res[MAX_FOTEXT];
    if( IfaceIni.GetStr( name, "", res ) )
        Str::ParseLine( res, ' ', arr, Str::AtoI );
    else
        WriteLog( "Signature<%s> not found.\n", name );
}

void FOClient::IfaceFreeResources()
{
    AnimFree( RES_IFACE );   // Also free sprites from IfaceLoad*
    ResMngr.FreeResources( RES_IFACE_EXT );
}

bool FOClient::AppendIfaceIni( const char* ini_name )
{
    // Process names collection
    static char default_name[] = "default.ini";
    if( !ini_name || !ini_name[0] )
        ini_name = default_name;

    bool founded = false;
    for( uint i = 0, j = (uint)IfaceIniNames.size(); i < j; i++ )
    {
        if( Str::CompareCase( IfaceIniNames[i].c_str(), ini_name ) )
        {
            founded = true;
            break;
        }
    }
    if( !founded )
        IfaceIniNames.push_back( string( ini_name ) );

    // Build ini file
    IfaceIni.UnloadFile();
    for( uint i = 0, j = (uint)IfaceIniNames.size(); i < j; i++ )
    {
        // Create name
        string file_name = IfaceIniNames[i];
        if( !Str::Substring( ini_name, "\\" ) && !Str::Substring( ini_name, "/" ) )
            file_name = string( FileManager::GetPath( PATH_ART_INTRFACE ) ) + file_name;

        // Data files
        DataFileVec& pfiles = FileManager::GetDataFiles();
        for( int k = (int)pfiles.size() - 1; k >= 0; k-- )
        {
            DataFile* pfile = pfiles[k];
            uint      len;
            uint8*    data = pfile->OpenFile( file_name.c_str(), len );

            if( data )
            {
                AppendIfaceIni( data, len );
                delete[] data;
            }
        }

        // Folder
        file_name = string( FileManager::GetDataPath( PATH_ART_INTRFACE ) ) + file_name;
        FileManager fm;
        if( fm.LoadFile( file_name.c_str(), -1 ) )
            AppendIfaceIni( fm.GetBuf(), fm.GetFsize() );
    }

    return true;
}

void FOClient::AppendIfaceIni( uint8* data, uint len )
{
    typedef multimap<int, pair<char*, uint>, less<int>> IniMMap;
    IniMMap sections;

    int     w = 0, h = 0;
    char*   begin = (char*)data;
    char*   end = Str::Substring( begin, "\nresolution " );
    while( true )
    {
        if( w <= MODE_WIDTH && h <= MODE_HEIGHT )
        {
            uint l = static_cast<uint>( (end ? end : (char*)data + len) - begin );
            sections.insert( PAIR( w, PAIR( begin, l ) ) );
        }

        if( !end )
            break;

        end += Str::Length( "\nresolution " );
        if( sscanf( end, "%d%d", &w, &h ) != 2 )
            break;
        Str::GoTo( end, '\n', true );

        begin = end;
        end = Str::Substring( begin, "\nresolution " );
    }

    for( auto it = sections.begin(), entryEnd = sections.end(); it != entryEnd; ++it )
        IfaceIni.AppendPtrToBegin( (*it).second.first, (*it).second.second );
}

int FOClient::InitIface()
{
    WriteLog( "Interface initialization.\n" );

/************************************************************************/
/* Data                                                                 */
/************************************************************************/
    WriteLog( "Load data.\n" );
    // Other
	SmartMouseLastClick = false;
	LegacyMouseCursor = false;
    IfaceHold = IFACE_NONE;
    TargetSmth.Clear();

	//	default fonts
	pipboyFont = IfaceIni.GetInt("PipBoyFont", FONT_TYPE_DEFAULT);
	dialogFont = IfaceIni.GetInt("DialogFont", FONT_TYPE_DEFAULT);
	fixboyFont = IfaceIni.GetInt("FixboyFont", FONT_TYPE_DEFAULT);
	messboxFont = IfaceIni.GetInt("MessboxFont", FONT_TYPE_DEFAULT);
	loginFont = IfaceIni.GetInt("LoginFont", FONT_TYPE_DEFAULT);
	characterFont = IfaceIni.GetInt("CharacterFont", FONT_TYPE_DEFAULT);
	inventoryFont = IfaceIni.GetInt("InventoryFont", FONT_TYPE_DEFAULT);
	mapFont = IfaceIni.GetInt("MapFont", FONT_TYPE_DEFAULT);

    // Inventory
    IfaceLoadRect( InvWMain, "InvMain" );
    IfaceLoadRect( InvWInv, "InvInv" );
    IfaceLoadRect( InvWChosen, "InvChosen" );
    IfaceLoadRect( InvWSlot1, "InvSlot1" );
    IfaceLoadRect( InvWSlot2, "InvSlot2" );
    IfaceLoadRect( InvWArmor, "InvArmor" );
    IfaceLoadRect( InvBScrUp, "InvScrUp" );
    IfaceLoadRect( InvBScrDn, "InvScrDn" );
    IfaceLoadRect( InvBOk, "InvOk" );
    IfaceLoadRect( InvWText, "InvText" );
    InvX = IfaceIni.GetInt( "InvX", -1 );
    if( InvX == -1 )
        InvX = (MODE_WIDTH - InvWMain[2]) / 2;
    InvY = IfaceIni.GetInt( "InvY", -1 );
    if( InvY == -1 )
        InvY = (MODE_HEIGHT - InvWMain[3]) / 2;
    InvScroll = 0;
    InvHeightItem = IfaceIni.GetInt( "InvHeightItem", 30 );
    for( int i = 0, j = (uint)SlotsExt.size(); i < j; i++ )
        IfaceLoadRect( SlotsExt[i].Region, SlotsExt[i].IniName );
    InvItemInfo = "";
    InvItemInfoScroll = 0;
    InvItemInfoMaxScroll = 0;

    // Use
    IfaceLoadRect( UseWMain, "UseMain" );
    IfaceLoadRect( UseWChosen, "UseChosen" );
    IfaceLoadRect( UseWInv, "UseInv" );
    IfaceLoadRect( UseBScrUp, "UseScrUp" );
    IfaceLoadRect( UseBScrDown, "UseScrDown" );
    IfaceLoadRect( UseBCancel, "UseCancel" );
    UseX = IfaceIni.GetInt( "UseX", -1 );
    if( UseX == -1 )
        UseX = (MODE_WIDTH - UseWMain[2]) / 2;
    UseY = IfaceIni.GetInt( "UseY", -1 );
    if( UseY == -1 )
        UseY = (MODE_HEIGHT - UseWMain[3]) / 2;
    UseVectX = 0;
    UseVectY = 0;
    UseScroll = 0;
    UseHeightItem = IfaceIni.GetInt( "UseHeightItem", 30 );
    UseHoldId = 0;

    // Interface
    IfaceLoadRect( IntWMain, "IntMain" );
    IntX = IfaceIni.GetInt( "IntX", -1 );
    if( IntX == -1 )
        IntX = (MODE_WIDTH - IntWMain.W() ) / 2;
    else if( IntX == -2 )
        IntX = MODE_WIDTH - IntWMain.W();
    else if( IntX == -3 )
        IntX = 0;
    else
    {
        if( IntX < 0 )
            IntX = 0;
        if( IntX + IntWMain.W() > MODE_WIDTH )
            IntX = 0;
    }
    IntY = MODE_HEIGHT - IntWMain.B;
    IfaceLoadRect2( IntWMain, "IntMain", IntX, IntY );
    IfaceLoadRect2( IntWAddMess, "IntAddMessWindow", IntX, IntY );
    IfaceLoadRect2( IntBAddMess, "IntAddMess", IntX, IntY );
    IfaceLoadRect2( IntBMessFilter1, "IntMessFilter1", IntX, IntY );
    IfaceLoadRect2( IntBMessFilter2, "IntMessFilter2", IntX, IntY );
    IfaceLoadRect2( IntBMessFilter3, "IntMessFilter3", IntX, IntY );
    IfaceLoadRect2( IntBItem, "IntItem", IntX, IntY );
    IfaceLoadRect2( IntBChangeSlot, "IntChangeSlot", IntX, IntY );
    IfaceLoadRect2( IntBInv, "IntInv", IntX, IntY );
    IfaceLoadRect2( IntBMenu, "IntMenu", IntX, IntY );
    IfaceLoadRect2( IntBSkill, "IntSkill", IntX, IntY );
    IfaceLoadRect2( IntBMap, "IntMap", IntX, IntY );
    IfaceLoadRect2( IntBChar, "IntCha", IntX, IntY );
    IfaceLoadRect2( IntBPip, "IntPip", IntX, IntY );
    IfaceLoadRect2( IntBFix, "IntFix", IntX, IntY );
    IfaceLoadRect2( IntWMess, "IntMess", IntX, IntY );
    IfaceLoadRect2( IntWMessLarge, "IntMessLarge", IntX, IntY );
    IfaceLoadRect2( IntHP, "IntHp", IntX, IntY );
    IfaceLoadRect2( IntAC, "IntAc", IntX, IntY );
    IfaceLoadRect2( IntAP, "IntAp", IntX, IntY );
    IfaceLoadRect2( IntBreakTime, "IntBreakTime", IntX, IntY );
    IntAPstepX = IfaceIni.GetInt( "IntApStepX", 9 );
    IntAPstepY = IfaceIni.GetInt( "IntApStepY", 0 );
    IntAPMax = IfaceIni.GetInt( "IntApMax", 10 );
    IfaceLoadRect2( IntWCombat, "IntCombat", IntX, IntY );
    IfaceLoadRect2( IntBCombatTurn, "IntCombatTurn", IntX, IntY );
    IfaceLoadRect2( IntBCombatEnd, "IntCombatEnd", IntX, IntY );
    IfaceLoadRect2( IntWApCost, "IntApCost", IntX, IntY );
    IfaceLoadRect2( IntWAmmoCount, "IntAmmoCount", IntX, IntY );
    IfaceLoadRect2( IntWWearProcent, "IntWearProcent", IntX, IntY );
    IntWAmmoCountStr = Rect( IntBItem, 7, 8 );
    IntWWearProcentStr = Rect( IntBItem, 7, 19 );
    IfaceLoadRect2( IntWAmmoCountStr, "IntAmmoCountText", IntX, IntY );
    IfaceLoadRect2( IntWWearProcentStr, "IntWearProcentText", IntX, IntY );
    IntVisible = true;
    IntAddMess = false;
    MessBoxFilters.clear();
    MessBoxScroll = 0;
    MessBoxMaxScroll = 0;
    MessBoxScrollLines = 0;
    IntBItemOffsX = IfaceIni.GetInt( "IntItemOffsX", 0 );
    IntBItemOffsY = IfaceIni.GetInt( "IntItemOffsY", -2 );
    IntAimX = IfaceIni.GetInt( "IntAimX", 0 );
    IntAimX += IntX;
    IntAimY = IfaceIni.GetInt( "IntAimY", 0 );
    IntAimY += IntY;
    IntUseX = IfaceIni.GetInt( "IntUseX", 0 );
    IntUseX += IntX;
    IntUseY = IfaceIni.GetInt( "IntUseY", 0 );
    IntUseY += IntY;
    IntAmmoPoints.clear();
    IntWearPoints.clear();
    IntAmmoTick = 0;
    IntWearTick = 0;

    // Console
    ConsolePicX = IfaceIni.GetInt( "ConsoleMainPicX", 0 );
    ConsolePicY = IfaceIni.GetInt( "ConsoleMainPicY", 0 );
    ConsoleTextX = IfaceIni.GetInt( "ConsoleTextX", 0 );
    ConsoleTextY = IfaceIni.GetInt( "ConsoleTextY", 0 );
    ConsoleActive = false;
    ConsoleLastKey = 0;
    ConsoleLastKeyText = "";
    ConsoleStr = "";
    ConsoleCur = 0;
    ConsoleHistoryCur = 0;

    // Login
    LogFocus = 0;
    IfaceLoadRect( LogMain, "LogMain" );
    LogX = (MODE_WIDTH - LogMain.W() ) / 2;
    LogY = (MODE_HEIGHT - LogMain.H() ) / 2;
    IfaceLoadRect2( LogWName, "LogName", LogX, LogY );
    IfaceLoadRect2( LogWPass, "LogPass", LogX, LogY );
    IfaceLoadRect2( LogBOk, "LogPlay", LogX, LogY );
    IfaceLoadRect2( LogBOkText, "LogPlayText", LogX, LogY );
    IfaceLoadRect2( LogBReg, "LogReg", LogX, LogY );
    IfaceLoadRect2( LogBRegText, "LogRegText", LogX, LogY );
    IfaceLoadRect2( LogBOptions, "LogOptions", LogX, LogY );
    IfaceLoadRect2( LogBOptionsText, "LogOptionsText", LogX, LogY );
    IfaceLoadRect2( LogBCredits, "LogCredits", LogX, LogY );
    IfaceLoadRect2( LogBCreditsText, "LogCreditsText", LogX, LogY );
    IfaceLoadRect2( LogBExit, "LogExit", LogX, LogY );
    IfaceLoadRect2( LogBExitText, "LogExitText", LogX, LogY );
    IfaceLoadRect2( LogWChat, "LogMessageBox", LogX, LogY );
    IfaceLoadRect2( LogWVersion, "LogVersion", LogX, LogY );

    // Dialog
    DlgCurAnswPage = 0;
    DlgMaxAnswPage = 0;
    DlgCurAnsw = -1;
    DlgHoldAnsw = -1;
    DlgVectX = 0;
    DlgVectY = 0;
    DlgIsNpc = 0;
    DlgNpcId = 0;
    DlgEndTick = 0;
    DlgMainText = "";
    DlgMainTextCur = 0;
    DlgMainTextLinesReal = 1;
    IfaceLoadRect( DlgWMain, "DlgMain" );
    IfaceLoadRect( DlgWText, "DlgText" );
    DlgMainTextLinesRect = SprMngr.GetLinesCount( 0, DlgWText.H(), NULL, dialogFont );
    IfaceLoadRect( DlgBScrUp, "DlgScrUp" );
    IfaceLoadRect( DlgBScrDn, "DlgScrDn" );
    IfaceLoadRect( DlgAnsw, "DlgAnsw" );
    IfaceLoadRect2( DlgAnswText, "DlgAnswText", DlgAnsw[0], DlgAnsw[1] );
    IfaceLoadRect2( DlgWMoney, "DlgMoney", DlgAnsw[0], DlgAnsw[1] );
    IfaceLoadRect2( DlgBBarter, "DlgBarter", DlgAnsw[0], DlgAnsw[1] );
    IfaceLoadRect2( DlgBBarterText, "DlgBarterText", DlgAnsw[0], DlgAnsw[1] );
    IfaceLoadRect2( DlgBSay, "DlgSay", DlgAnsw[0], DlgAnsw[1] );
    IfaceLoadRect2( DlgBSayText, "DlgSayText", DlgAnsw[0], DlgAnsw[1] );
    IfaceLoadRect( DlgWAvatar, "DlgAvatar" );
    IfaceLoadRect( DlgWTimer, "DlgTimer" );
    DlgNextAnswX = IfaceIni.GetInt( "DlgNextAnswX", 1 );
    DlgNextAnswY = IfaceIni.GetInt( "DlgNextAnswY", 1 );
    DlgX = IfaceIni.GetInt( "DlgX", -1 );
    if( DlgX == -1 )
        DlgX = MODE_WIDTH / 2 - DlgWMain[2] / 2;
    DlgY = IfaceIni.GetInt( "DlgY", -1 );
    if( DlgY == -1 )
        DlgY = MODE_HEIGHT / 2 - DlgWMain[3] / 2;
    // Barter
    BarterPlayerId = 0;
    IfaceLoadRect( BarterWMain, "BarterMain" );
    IfaceLoadRect2( BarterBOffer, "BarterOffer", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterBOfferText, "BarterOfferText", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterBTalk, "BarterTalk", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterBTalkText, "BarterTalkText", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterWCont1Pic, "BarterCont1Pic", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterWCont2Pic, "BarterCont2Pic", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterWCont1, "BarterCont1", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterWCont2, "BarterCont2", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterWCont1o, "BarterCont1o", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterWCont2o, "BarterCont2o", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterBCont1ScrUp, "BarterCont1ScrUp", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterBCont2ScrUp, "BarterCont2ScrUp", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterBCont1oScrUp, "BarterCont1oScrUp", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterBCont2oScrUp, "BarterCont2oScrUp", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterBCont1ScrDn, "BarterCont1ScrDn", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterBCont2ScrDn, "BarterCont2ScrDn", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterBCont1oScrDn, "BarterCont1oScrDn", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterBCont2oScrDn, "BarterCont2oScrDn", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterWCost1, "BarterCost1", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterWCost2, "BarterCost2", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterWChosen, "BarterChosen", BarterWMain[0], BarterWMain[1] );
    IfaceLoadRect2( BarterWCritter, "BarterCritter", BarterWMain[0], BarterWMain[1] );
    BarterCont1HeightItem = IfaceIni.GetInt( "BarterCont1ItemHeight", 30 );
    BarterCont2HeightItem = IfaceIni.GetInt( "BarterCont2ItemHeight", 30 );
    BarterCont1oHeightItem = IfaceIni.GetInt( "BarterCont1oItemHeight", 30 );
    BarterCont2oHeightItem = IfaceIni.GetInt( "BarterCont2oItemHeight", 30 );
    BarterHoldId = 0;
    BarterCount = 0;
    BarterScroll1 = 0;
    BarterScroll2 = 0;
    BarterScroll1o = 0;
    BarterScroll2o = 0;
    BarterK = 0;
    BarterIsPlayers = false;
    BarterOpponentHide = false;
    BarterOffer = false;
    BarterOpponentOffer = false;

    // LMenu
    LMenuCurNode = 0;
    LMenuActive = false;
    LMenuTryActivated = false;
    LMenuStartTime = 0;
    LMenuX = 0;
    LMenuY = 0;
    LMenuRestoreCurX = 0;
    LMenuRestoreCurY = 0;
    LMenuSet( LMENU_OFF );
    LMenuNodeHeight = IfaceIni.GetInt( "LMenuNodeHeight", 40 );
    LMenuCritNodes.push_back( LMENU_NODE_LOOK );
    LMenuCritNodes.push_back( LMENU_NODE_BREAK );
    LMenuScenNodes.push_back( LMENU_NODE_BREAK );
    LMenuNodes.push_back( LMENU_NODE_BREAK );

    // Minimap
    LmapX = PrepPoint::Pixel( IfaceIni.GetInt( "LmapX", 100 ) );
    LmapY = PrepPoint::Pixel( IfaceIni.GetInt( "LmapY", 100 ) );
    LmapVectX = 0;
    LmapVectY = 0;
    LmapZoom = 2;
    LmapSwitchHi = false;
    LmapPrepareNextTick = 0;
    IfaceLoadRect( LmapMain, "LmapMain" );
    IfaceLoadRect( LmapWMap, "LmapMap" );
    IfaceLoadRect( LmapBOk, "LmapOk" );
    IfaceLoadRect( LmapBScan, "LmapScan" );
    IfaceLoadRect( LmapBLoHi, "LmapLoHi" );

    // Skillbox
    IfaceLoadRect( SboxWMain, "SboxMain" );
    IfaceLoadRect( SboxWMainText, "SboxMainText" );
    IfaceLoadRect( SboxBCancel, "SboxCancel" );
    IfaceLoadRect( SboxBCancelText, "SboxCancelText" );
    IfaceLoadRect( SboxBSneak, "SboxSneak" );
    IfaceLoadRect( SboxBLockpick, "SboxLockpick" );
    IfaceLoadRect( SboxBSteal, "SboxSteal" );
    IfaceLoadRect( SboxBTrap, "SboxTrap" );
    IfaceLoadRect( SboxBFirstAid, "SboxFirstAid" );
    IfaceLoadRect( SboxBDoctor, "SboxDoctor" );
    IfaceLoadRect( SboxBScience, "SboxScience" );
    IfaceLoadRect( SboxBRepair, "SboxRepair" );

    IfaceLoadRect( SboxTSneak, "SboxSneakText" );
    IfaceLoadRect( SboxTLockpick, "SboxLockpickText" );
    IfaceLoadRect( SboxTSteal, "SboxStealText" );
    IfaceLoadRect( SboxTTrap, "SboxTrapText" );
    IfaceLoadRect( SboxTFirstAid, "SboxFirstAidText" );
    IfaceLoadRect( SboxTDoctor, "SboxDoctorText" );
    IfaceLoadRect( SboxTScience, "SboxScienceText" );
    IfaceLoadRect( SboxTRepair, "SboxRepairText" );

    SboxX = IfaceIni.GetInt( "SboxX", -1 );
    SboxY = IfaceIni.GetInt( "SboxY", -1 );
    if( SboxX < 0 )
        SboxX = MODE_WIDTH - SboxWMain[2];
    if( SboxY < 0 )
        SboxY = (MODE_HEIGHT - SboxWMain[3]) / 2;
    SboxVectX = 0;
    SboxVectY = 0;
    CurSkill = 0;

    // Menu option
    IfaceLoadRect( MoptMain, "MoptMain" );
    MoptX = (MODE_WIDTH - MoptMain.W() ) / 2;
    MoptY = (MODE_HEIGHT - MoptMain.H() ) / 2;
    IfaceLoadRect2( MoptMain, "MoptMain", MoptX, MoptY );
    IfaceLoadRect2( MoptOptions, "MoptOptions", MoptX, MoptY );
    IfaceLoadRect2( MoptExit, "MoptExit", MoptX, MoptY );
    IfaceLoadRect2( MoptResume, "MoptResume", MoptX, MoptY );

    // Character
    // Main
    IfaceLoadRect( ChaWMain, "ChaMain" );
    ChaX = (MODE_WIDTH - ChaWMain.W() ) / 2;
    ChaY = (MODE_HEIGHT - ChaWMain.H() ) / 2;
    ChaVectX = 0;
    ChaVectY = 0;
    IfaceLoadRect( ChaBPrint, "ChaPrint" );
    IfaceLoadRect( ChaBPrintText, "ChaPrintText" );
    IfaceLoadRect( ChaBOk, "ChaOk" );
    IfaceLoadRect( ChaBOkText, "ChaOkText" );
    IfaceLoadRect( ChaBCancel, "ChaCancel" );
    IfaceLoadRect( ChaBCancelText, "ChaCancelText" );
    // Switch
    IfaceLoadRect( ChaBSwitch, "ChaSwitch" );
    IfaceLoadRect( ChaTSwitch, "ChaSwitchText" );
    IfaceLoadRect( ChaBSwitchScrUp, "ChaSwitchScrUp" );
    IfaceLoadRect( ChaBSwitchScrDn, "ChaSwitchScrDn" );
    ChaCurSwitch = CHA_SWITCH_PERKS;
    memzero( ChaSwitchScroll, sizeof(ChaSwitchScroll) );
    // Special
    IfaceLoadRect( ChaWSpecialText, "ChaSpecialText" );
    IfaceLoadRect( ChaWSpecialValue, "ChaSpecialValue" );
    IfaceLoadRect( ChaWSpecialLevel, "ChaSpecialLevel" );
    ChaWSpecialNextX = IfaceIni.GetInt( "ChaSpecialNextX", 1 );
    ChaWSpecialNextY = IfaceIni.GetInt( "ChaSpecialNextY", 1 );
    IfaceLoadArray( ChaSpecialParams, "ChaSpecialParams" );
    // Skills
    IfaceLoadRect( ChaWSkillText, "ChaSkillText" );
    IfaceLoadRect( ChaWSkillName, "ChaSkillName" );
    IfaceLoadRect( ChaWSkillValue, "ChaSkillValue" );
    IfaceLoadRect( ChaWUnspentSP, "ChaUnspentSP" );
    IfaceLoadRect( ChaWUnspentSPText, "ChaUnspentSPText" );
    ChaWSkillNextX = IfaceIni.GetInt( "ChaSkillNextX", 1 );
    ChaWSkillNextY = IfaceIni.GetInt( "ChaSkillNextY", 1 );
    memzero( ChaSkillUp, sizeof(ChaSkillUp) );
    ChaUnspentSkillPoints = 0;
    // Slider
    IfaceLoadRect( ChaBSliderMinus, "ChaSliderMinus" );
    IfaceLoadRect( ChaBSliderPlus, "ChaSliderPlus" );
    ChaWSliderX = IfaceIni.GetInt( "ChaSliderX", 1 );
    ChaWSliderY = IfaceIni.GetInt( "ChaSliderY", 1 );
    ChaCurSkill = 0;
    // Level
    IfaceLoadRect( ChaWLevel, "ChaLevel" );
    IfaceLoadRect( ChaWExp, "ChaExp" );
    IfaceLoadRect( ChaWNextLevel, "ChaNextLevel" );
    // Damage
    IfaceLoadRect( ChaWDmgLife, "ChaDmgLife" );
    IfaceLoadRect( ChaWDmg, "ChaDmg" );
    ChaWDmgNextX = IfaceIni.GetInt( "ChaDmgNextX", 1 );
    ChaWDmgNextY = IfaceIni.GetInt( "ChaDmgNextY", 1 );
    // Stats
    IfaceLoadRect( ChaWStatsName, "ChaStatsName" );
    IfaceLoadRect( ChaWStatsValue, "ChaStatsValue" );
    ChaWStatsNextX = IfaceIni.GetInt( "ChaStatsNextX", 1 );
    ChaWStatsNextY = IfaceIni.GetInt( "ChaStatsNextY", 1 );
    // Tips
    IfaceLoadRect( ChaWName, "ChaParamName" );
    IfaceLoadRect( ChaWDesc, "ChaParamDesc" );
    IfaceLoadRect( ChaWPic, "ChaParamPic" );
    memzero( ChaName, sizeof(ChaName) );
    memzero( ChaDesc, sizeof(ChaDesc) );
    ChaSkilldexPic = -1;
    // Buttons
    IfaceLoadRect( ChaBName, "ChaName" );
    IfaceLoadRect( ChaBAge, "ChaAge" );
    IfaceLoadRect( ChaBSex, "ChaSex" );
    // Registration
    RegNewCr = NULL;
    RegWMain = ChaWMain;
    IfaceLoadRect( RegWMain, "RegMain" );
    IfaceLoadRect( RegBSpecialPlus, "RegSpecialPlus" );
    IfaceLoadRect( RegBSpecialMinus, "RegSpecialMinus" );
    IfaceLoadRect( RegBTagSkill, "RegTagSkill" );
    IfaceLoadRect( RegWUnspentSpecial, "RegUnspentSpecial" );
    IfaceLoadRect( RegWUnspentSpecialText, "RegUnspentSpecialText" );
    RegBSpecialNextX = IfaceIni.GetInt( "RegSpecialNextX", 1 );
    RegBSpecialNextY = IfaceIni.GetInt( "RegSpecialNextY", 1 );
    RegBTagSkillNextX = IfaceIni.GetInt( "RegTagSkillNextX", 1 );
    RegBTagSkillNextY = IfaceIni.GetInt( "RegTagSkillNextY", 1 );
    RegCurSpecial = 0;
    RegCurTagSkill = 0;
    // Trait
    IfaceLoadRect( RegBTraitL, "RegTraitL" );
    IfaceLoadRect( RegBTraitR, "RegTraitR" );
    IfaceLoadRect( RegWTraitL, "RegTraitLText" );
    IfaceLoadRect( RegWTraitR, "RegTraitRText" );
    RegTraitNextX = IfaceIni.GetInt( "RegTraitNextX", 1 );
    RegTraitNextY = IfaceIni.GetInt( "RegTraitNextY", 1 );
    RegTraitNum = 0;

    // ChaName
    IfaceLoadRect( ChaNameWMain, "ChaNameMain" );
    IfaceLoadRect( ChaNameWName, "ChaNameName" );
    IfaceLoadRect( ChaNameWNameText, "ChaNameNameText" );
    IfaceLoadRect( ChaNameWPass, "ChaNamePass" );
    IfaceLoadRect( ChaNameWPassText, "ChaNamePassText" );
    ChaNameX = 0;
    ChaNameY = 0;

    // ChaAge
    IfaceLoadRect( ChaAgeWMain, "ChaAgeMain" );
    IfaceLoadRect( ChaAgeBUp, "ChaAgeUp" );
    IfaceLoadRect( ChaAgeBDown, "ChaAgeDown" );
    IfaceLoadRect( ChaAgeWAge, "ChaAgeAge" );
    ChaAgeX = 0;
    ChaAgeY = 0;

    // ChaSex
    IfaceLoadRect( ChaSexWMain, "ChaSexMain" );
    IfaceLoadRect( ChaSexBMale, "ChaSexMale" );
    IfaceLoadRect( ChaSexBFemale, "ChaSexFemale" );
    ChaSexX = 0;
    ChaSexY = 0;

    // Perk
    IfaceLoadRect( PerkWMain, "PerkMain" );
    IfaceLoadRect( PerkWText, "PerkText" );
    IfaceLoadRect( PerkWPerks, "PerkPerks" );
    IfaceLoadRect( PerkWPic, "PerkPic" );
    IfaceLoadRect( PerkBScrUp, "PerkScrUp" );
    IfaceLoadRect( PerkBScrDn, "PerkScrDn" );
    IfaceLoadRect( PerkBOk, "PerkOk" );
    IfaceLoadRect( PerkBCancel, "PerkCancel" );
    IfaceLoadRect( PerkBOkText, "PerkOkText" );
    IfaceLoadRect( PerkBCancelText, "PerkCancelText" );
    PerkX = (MODE_WIDTH - PerkWMain.W() ) / 2;
    PerkY = (MODE_HEIGHT - PerkWMain.H() ) / 2;
    PerkNextX = IfaceIni.GetInt( "PerkNextX", 0 );
    PerkNextY = IfaceIni.GetInt( "PerkNextY", 11 );
    PerkVectX = 0;
    PerkVectY = 0;
    PerkScroll = 0;
    PerkCurPerk = -1;

    // Town view
    IfaceLoadRect( TViewWMain, "TViewMain" );
    IfaceLoadRect( TViewBBack, "TViewBack" );
    IfaceLoadRect( TViewBEnter, "TViewEnter" );
    IfaceLoadRect( TViewBContours, "TViewContours" );
    TViewX = MODE_WIDTH - TViewWMain.W() - 10;
    TViewY = 10;
    TViewVectX = 0;
    TViewVectY = 0;
    TViewShowCountours = false;
    TViewType = TOWN_VIEW_FROM_NONE;
    TViewGmapLocId = 0;
    TViewGmapLocEntrance = 0;

    // Worldmap
    if( !IfaceIni.GetStr( "WorldmapTilesPic", "", WorldmapTilesPic ) )
        WriteLogF( _FUNC_, " - <WorldmapTilesPic> signature not found.\n" );
    WorldmapTilesX = IfaceIni.GetInt( "WorldmapTilesX", 0 );
    WorldmapTilesY = IfaceIni.GetInt( "WorldmapTilesY", 0 );
    WorldmapPic.resize( WorldmapTilesX * WorldmapTilesY );
    WorldmapFog.Create( GM__MAXZONEX, GM__MAXZONEY, NULL );

    // Other
    IfaceLoadRect( WorldmapWMain, "WorldmapMain" );
    WorldmapX = WorldmapWMain.L;
    WorldmapY = WorldmapWMain.T;
    IfaceLoadRect2( WorldmapWMap, "WorldmapMap", WorldmapX, WorldmapY );
    // Anchor the skin and its hit boxes in logical pixels. The terrain uses the full viewport.
    if( IfaceIni.GetInt( "WorldmapAnchorBottom", 0 ) )
    {
        WorldmapX = (MODE_WIDTH - WorldmapWMain.R) / 2;
        WorldmapY = MODE_HEIGHT - WorldmapWMain.B;
        WorldmapWMain = Rect( WorldmapWMain, WorldmapX, WorldmapY );
        WorldmapWMap = Rect( 0, 0, MODE_WIDTH, MODE_HEIGHT );
    }
    IfaceLoadRect2( WorldmapBTown, "WorldmapTown", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapWName, "WorldmapName", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapWChat, "WorldmapMessageBox", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapWPanel, "WorldmapPanel", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapWCar, "WorldmapCar", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapWTime, "WorldmapTime", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapWDayTime, "WorldmapDayTime", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapBInv, "WorldmapInv", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapBMenu, "WorldmapMenu", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapBCha, "WorldmapCha", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapBPip, "WorldmapPip", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapBFix, "WorldmapFix", WorldmapX, WorldmapY );
    WorldmapOffsetX = WorldmapWMap.W() / 2 + WorldmapWMap.L;
    WorldmapOffsetY = WorldmapWMap.H() / 2 + WorldmapWMap.T;
    IfaceLoadRect2( WorldmapWLock, "WorldmapLock", WorldmapX, WorldmapY );
    WorldmapWNameStepX = IfaceIni.GetInt( "WorldmapNameStepX", 0 );
    WorldmapWNameStepY = IfaceIni.GetInt( "WorldmapNameStepY", 22 );
    IfaceLoadRect2( WorldmapWTabs, "WorldmapTabs", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapBTabsScrUp, "WorldmapTabsScrUp", WorldmapX, WorldmapY );
    IfaceLoadRect2( WorldmapBTabsScrDn, "WorldmapTabsScrDn", WorldmapX, WorldmapY );
    IfaceLoadRect( WorldmapWTab, "WorldmapTab" );
    IfaceLoadRect( WorldmapWTabLoc, "WorldmapTabLocImage" );
    IfaceLoadRect( WorldmapBTabLoc, "WorldmapTabLoc" );
    WorldmapTabNextX = IfaceIni.GetInt( "WorldmapTabNextX", 0 );
    WorldmapTabNextY = IfaceIni.GetInt( "WorldmapTabNextY", 0 );
    WorldmapNullParams();
    WorldmapTabsScrX = 0;
    WorldmapTabsScrY = 0;
    WorldmapVectX = 0;
    WorldmapVectY = 0;
    WorldmapMapCutOff.clear();
    SprMngr.PrepareSquare( WorldmapMapCutOff, Rect( 0, 0, MODE_WIDTH, WorldmapWMap.T ), COLOR_XRGB( 0, 0, 0 ) );
    SprMngr.PrepareSquare( WorldmapMapCutOff, Rect( 0, WorldmapWMap.T, WorldmapWMap.L, WorldmapWMap.B ), COLOR_XRGB( 0, 0, 0 ) );
    SprMngr.PrepareSquare( WorldmapMapCutOff, Rect( WorldmapWMap.R, WorldmapWMap.T, MODE_WIDTH, WorldmapWMap.B ), COLOR_XRGB( 0, 0, 0 ) );
    SprMngr.PrepareSquare( WorldmapMapCutOff, Rect( 0, WorldmapWMap.B, MODE_WIDTH, MODE_HEIGHT ), COLOR_XRGB( 0, 0, 0 ) );
    WorldmapNextShowEntrancesTick = 0;
    WorldmapShowEntrancesLocId = 0;
    memzero( WorldmapShowEntrances, sizeof(WorldmapShowEntrances) );
    WorldmapPTownInOffsX = IfaceIni.GetInt( "WorldmapTownInOffsX", 0 );
    WorldmapPTownInOffsY = IfaceIni.GetInt( "WorldmapTownInOffsY", 0 );
    WorldmapPTownViewOffsX = IfaceIni.GetInt( "WorldmapTownViewOffsX", 0 );
    WorldmapPTownViewOffsY = IfaceIni.GetInt( "WorldmapTownViewOffsY", 0 );
    WorldmapZoom = 1.0f;

    // PickUp
    IfaceLoadRect( PupWMain, "PupMain" );
    IfaceLoadRect( PupWInfo, "PupInfo" );
    IfaceLoadRect( PupWCont1, "PupCont1" );
    IfaceLoadRect( PupWCont2, "PupCont2" );
    IfaceLoadRect( PupBTakeAll, "PupTakeAll" );
    IfaceLoadRect( PupBOk, "PupOk" );
    IfaceLoadRect( PupBScrUp1, "PupScrUp1" );
    IfaceLoadRect( PupBScrDw1, "PupScrDw1" );
    IfaceLoadRect( PupBScrUp2, "PupScrUp2" );
    IfaceLoadRect( PupBScrDw2, "PupScrDw2" );
    IfaceLoadRect( PupBNextCritLeft, "PupNextCritLeft" );
    IfaceLoadRect( PupBNextCritRight, "PupNextCritRight" );
    PupX = (MODE_WIDTH - PupWMain.W() ) / 2;
    PupY = (MODE_HEIGHT - PupWMain.H() ) / 2;
    PupHeightItem1 = IfaceIni.GetInt( "PupHeightCont1", 0 );
    PupHeightItem2 = IfaceIni.GetInt( "PupHeightCont2", 0 );
    PupHoldId = 0;
    PupScroll1 = 0;
    PupScroll2 = 0;
    PupScrollCrit = 0;
    PupVectX = 0;
    PupVectY = 0;
    PupTransferType = 0;
    PupContId = 0;
    PupContPid = 0;
    PupCount = 0;
    PupCont2.clear();
    PupLastPutId = 0;

    // Pipboy
    IfaceLoadRect( PipWMain, "PipMain" );
    IfaceLoadRect( PipWMonitor, "PipMonitor" );
    IfaceLoadRect( PipBStatus, "PipStatus" );
    // IfaceLoadRect(PipBGames,"PipGames");
    IfaceLoadRect( PipBAutomaps, "PipAutomaps" );
    IfaceLoadRect( PipBArchives, "PipArchives" );
    IfaceLoadRect( PipBClose, "PipClose" );
    IfaceLoadRect( PipWTime, "PipTime" );
    PipX = (MODE_WIDTH - PipWMain.W() ) / 2;
    PipY = (MODE_HEIGHT - PipWMain.H() ) / 2;
    PipVectX = 0;
    PipVectY = 0;
    PipMode = PIP__NONE;
    memzero( PipScroll, sizeof(PipScroll) );
    PipInfoNum = 0;
    memzero( HoloInfo, sizeof(HoloInfo) );
    ScoresNextUploadTick = 0;
    memzero( BestScores, sizeof(BestScores) );
    Automaps.clear();
    AutomapWaitPids.clear();
    AutomapReceivedPids.clear();
    AutomapPoints.clear();
    AutomapCurMapPid = 0;
    AutomapScrX = 0.0f;
    AutomapScrY = 0.0f;
    AutomapZoom = 1.0f;

    // Aim
    IfaceLoadRect( AimWMain, "AimMain" );
    IfaceLoadRect( AimBCancel, "AimCancel" );
    IfaceLoadRect( AimWHeadT, "AimHeadText" );
    IfaceLoadRect( AimWLArmT, "AimLArmText" );
    IfaceLoadRect( AimWRArmT, "AimRArmText" );
    IfaceLoadRect( AimWTorsoT, "AimTorsoText" );
    IfaceLoadRect( AimWRLegT, "AimRLegText" );
    IfaceLoadRect( AimWLLegT, "AimLLegText" );
    IfaceLoadRect( AimWEyesT, "AimEyesText" );
    IfaceLoadRect( AimWGroinT, "AimGroinText" );
    IfaceLoadRect( AimWHeadP, "AimHeadProc" );
    IfaceLoadRect( AimWLArmP, "AimLArmProc" );
    IfaceLoadRect( AimWRArmP, "AimRArmProc" );
    IfaceLoadRect( AimWTorsoP, "AimTorsoProc" );
    IfaceLoadRect( AimWRLegP, "AimRLegProc" );
    IfaceLoadRect( AimWLLegP, "AimLLegProc" );
    IfaceLoadRect( AimWEyesP, "AimEyesProc" );
    IfaceLoadRect( AimWGroinP, "AimGroinProc" );
    AimPicX = IfaceIni.GetInt( "AimPicX", 0 );
    AimPicY = IfaceIni.GetInt( "AimPicY", 0 );
    AimX = (MODE_WIDTH - AimWMain.W() ) / 2;
    AimY = (MODE_HEIGHT - AimWMain.H() ) / 2;
    AimVectX = 0;
    AimVectY = 0;
    AimPic = NULL;
    AimTargetId = 0;

    // Dialog box
    IfaceLoadRect( DlgboxWTop, "DlgboxTop" );
    IfaceLoadRect( DlgboxWMiddle, "DlgboxMiddle" );
    IfaceLoadRect( DlgboxWBottom, "DlgboxBottom" );
    IfaceLoadRect( DlgboxWText, "DlgboxText" );
    IfaceLoadRect( DlgboxBButton, "DlgboxButton" );
    IfaceLoadRect( DlgboxBButtonText, "DlgboxButtonText" );
    DlgboxX = (MODE_WIDTH - DlgboxWTop.W() ) / 2;
    DlgboxY = (MODE_HEIGHT - DlgboxWTop.H() ) / 2;
    DlgboxVectX = 0;
    DlgboxVectY = 0;
    FollowRuleId = 0;
    DlgboxType = DIALOGBOX_NONE;
    FollowMap = 0;
    DlgboxWait = 0;
    memzero( DlgboxText, sizeof(DlgboxText) );
    FollowType = 0;
    DlgboxButtonsCount = 0;
    DlgboxSelectedButton = 0;
    FollowType = 0;
    FollowRuleId = 0;
    FollowMap = 0;
    PBarterPlayerId = 0;
    PBarterHide = false;

    // Elevator
    ElevatorMainPic = 0;
    ElevatorExtPic = 0;
    ElevatorIndicatorAnim = 0;
    ElevatorButtonPicDown = 0;
    ElevatorButtonsCount = 0;
    ElevatorType = 0;
    ElevatorLevelsCount = 0;
    ElevatorStartLevel = 0;
    ElevatorCurrentLevel = 0;
    ElevatorX = 0;
    ElevatorY = 0;
    ElevatorVectX = 0;
    ElevatorVectY = 0;
    ElevatorSelectedButton = -1;
    ElevatorAnswerDone = false;
    ElevatorSendAnswerTick = 0;

    // Say box
    IfaceLoadRect( SayWMain, "SayMain" );
    IfaceLoadRect( SayWMainText, "SayMainText" );
    IfaceLoadRect( SayWSay, "SaySay" );
    IfaceLoadRect( SayBOk, "SayOk" );
    IfaceLoadRect( SayBOkText, "SayOkText" );
    IfaceLoadRect( SayBCancel, "SayCancel" );
    IfaceLoadRect( SayBCancelText, "SayCancelText" );
    SayX = (MODE_WIDTH - SayWMain.W() ) / 2;
    SayY = (MODE_HEIGHT - SayWMain.H() ) / 2;
    SayVectX = 0;
    SayVectY = 0;
    SayType = DIALOGSAY_NONE;
    SayText = "";

    // Split
    IfaceLoadRect( SplitWMain, "SplitMain" );
    IfaceLoadRect( SplitWTitle, "SplitTitle" );
    IfaceLoadRect( SplitWItem, "SplitItem" );
    IfaceLoadRect( SplitBUp, "SplitUp" );
    IfaceLoadRect( SplitBDown, "SplitDown" );
    IfaceLoadRect( SplitBAll, "SplitAll" );
    IfaceLoadRect( SplitWValue, "SplitValue" );
    IfaceLoadRect( SplitBDone, "SplitDone" );
    IfaceLoadRect( SplitBCancel, "SplitCancel" );
    SplitVectX = 0;
    SplitVectY = 0;
    SplitItemId = 0;
    SplitCont = 0;
    SplitValue = 0;
    SplitMinValue = 0;
    SplitMaxValue = 0;
    SplitValueKeyPressed = false;
    SplitX = (MODE_WIDTH - SplitWMain.W() ) / 2;
    SplitY = (MODE_HEIGHT - SplitWMain.H() ) / 2;
    SplitItemPic = 0;
    SplitItemColor = 0;
    SplitParentScreen = CLIENT_SCREEN_NONE;

    // Timer
    IfaceLoadRect( TimerWMain, "TimerMain" );
    IfaceLoadRect( TimerWTitle, "TimerTitle" );
    IfaceLoadRect( TimerWItem, "TimerItem" );
    IfaceLoadRect( TimerBUp, "TimerUp" );
    IfaceLoadRect( TimerBDown, "TimerDown" );
    IfaceLoadRect( TimerWValue, "TimerValue" );
    IfaceLoadRect( TimerBDone, "TimerDone" );
    IfaceLoadRect( TimerBCancel, "TimerCancel" );
    TimerVectX = 0;
    TimerVectY = 0;
    TimerItemId = 0;
    TimerValue = 0;
    TimerX = (MODE_WIDTH - TimerWMain.W() ) / 2;
    TimerY = (MODE_HEIGHT - TimerWMain.H() ) / 2;
    TimerItemPic = 0;
    TimerItemColor = 0;

    // FixBoy
    IfaceLoadRect( FixWMain, "FixMain" );
    IfaceLoadRect( FixBScrUp, "FixScrUp" );
    IfaceLoadRect( FixBScrDn, "FixScrDn" );
    IfaceLoadRect( FixBDone, "FixDone" );
    IfaceLoadRect( FixWWin, "FixWin" );
    IfaceLoadRect( FixBFix, "FixFix" );
    FixVectX = 0;
    FixVectY = 0;
    FixX = (MODE_WIDTH - FixWMain.W() ) / 2;
    FixY = (MODE_HEIGHT - FixWMain.H() ) / 2;
	FixResultImageWidth = IfaceIni.GetInt("FixResultImageWidth", 120);
	FixResultImageHeight = IfaceIni.GetInt("FixResultImageHeight", 80);
	FixToolsImageWidth = IfaceIni.GetInt("FixToolsImageWidth", 40);
	FixToolsImageHeight = IfaceIni.GetInt("FixToolsImageHeight", 40);
	FixIngredientsImageWidth = IfaceIni.GetInt("FixIngredientsImageWidth", 40);
	FixIngredientsImageHeight = IfaceIni.GetInt("FixIngredientsImageHeight", 40);
	FixMaxInfoLength = IfaceIni.GetInt("FixMaxInfoLength", 170);

    FixMode = FIX_MODE_LIST;
    FixCurCraft = -1;
    FixScrollLst = 0;
    FixScrollFix = 0;
    FixResult = 0;
    FixResultStr = "";
    FixShowCraft.clear();
    FixNextShowCraftTick = 0;

    // Input box
    IfaceLoadRect( IboxWMain, "IboxMain" );
    IfaceLoadRect( IboxWTitle, "IboxTitle" );
    IfaceLoadRect( IboxWText, "IboxText" );
    IfaceLoadRect( IboxBDone, "IboxDone" );
    IfaceLoadRect( IboxBDoneText, "IboxDoneText" );
    IfaceLoadRect( IboxBCancel, "IboxCancel" );
    IfaceLoadRect( IboxBCancelText, "IboxCancelText" );
    IboxMode = IBOX_MODE_NONE;
    IboxX = (MODE_WIDTH - IboxWMain.W() ) / 2;
    IboxY = (MODE_HEIGHT - IboxWMain.H() ) / 2;
    IboxVectX = 0;
    IboxVectY = 0;
    IboxTitle = "";
    IboxText = "";
    IboxTitleCur = 0;
    IboxTextCur = 0;
    IboxLastKey = 0;
    IboxLastKeyText = "";
    IboxHolodiskId = 0;

/************************************************************************/
/* Sprites                                                              */
/************************************************************************/
    WriteLog( "Load sprites.\n" );
    IfaceFreeResources();

    // Hex field sprites
    SprMngr.SurfType = RES_IFACE;
    HexMngr.ReloadSprites();
    SprMngr.SurfType = RES_NONE;

    // Interface
    IfaceLoadSpr( IntPWAddMess, "IntAddMessWindowPic" );
    IfaceLoadSpr( IntPBAddMessDn, "IntAddMessPicDn" );
    IfaceLoadSpr( IntPBMessFilter1Dn, "IntMessFilter1PicDn" );
    IfaceLoadSpr( IntPBMessFilter2Dn, "IntMessFilter2PicDn" );
    IfaceLoadSpr( IntPBMessFilter3Dn, "IntMessFilter3PicDn" );
    IfaceLoadSpr( IntDiodeG, "IntApGreenPic" );
    IfaceLoadSpr( IntDiodeY, "IntApYellowPic" );
    IfaceLoadSpr( IntDiodeR, "IntApRedPic" );
    IfaceLoadSpr( IntBreakTimePic, "IntBreakTimePic" );
    IfaceLoadSpr( IntPBScrUpDn, "IntScrUpPicDn" );
    IfaceLoadSpr( IntPBScrDnDn, "IntScrDownPicDn" );
    IfaceLoadSpr( IntPBSlotsDn, "IntChangeSlotPicDn" );
    IfaceLoadSpr( IntPBInvDn, "IntInvPicDn" );
    IfaceLoadSpr( IntPBMenuDn, "IntMenuPicDn" );
    IfaceLoadSpr( IntPBSkillDn, "IntSkillPicDn" );
    IfaceLoadSpr( IntPBMapDn, "IntMapPicDn" );
    IfaceLoadSpr( IntPBChaDn, "IntChaPicDn" );
    IfaceLoadSpr( IntPBPipDn, "IntPipPicDn" );
    IfaceLoadSpr( IntPBFixDn, "IntFixPicDn" );
    IfaceLoadSpr( IntBItemPicDn, "IntItemPicDn" );
    IfaceLoadSpr( IntAimPic, "IntAimPic" );
    IfaceLoadSpr( IntWApCostPicNone, "IntApCostPic" );
    IfaceLoadAnim( IntWCombatAnim, "IntCombatAnim" );
    IfaceLoadSpr( IntBCombatTurnPicDown, "IntCombatTurnPicDn" );
    IfaceLoadSpr( IntBCombatEndPicDown, "IntCombatEndPicDn" );
    IfaceLoadSpr( IntMainPic, "IntMainPic" );

    // Console
    IfaceLoadSpr( ConsolePic, "ConsoleMainPic" );

    // Default animations
    SprMngr.SurfType = RES_IFACE;
    ItemHex::DefaultAnim = SprMngr.LoadAnimation( "art\\items\\reserved.frm", PATH_DATA, ANIM_USE_DUMMY | ANIM_FRM_ANIM_PIX );
    CritterCl::DefaultAnim = SprMngr.LoadAnimation( "art\\critters\\reservaa.frm", PATH_DATA, ANIM_USE_DUMMY | ANIM_FRM_ANIM_PIX );
    SprMngr.SurfType = RES_NONE;

    // Inventory
    IfaceLoadSpr( InvPWMain, "InvMainPic" );
    IfaceLoadSpr( InvPBOkUp, "InvOkPic" );
    IfaceLoadSpr( InvPBOkDw, "InvOkPicDn" );
    IfaceLoadSpr( InvPBScrUpUp, "InvScrUpPic" );
    IfaceLoadSpr( InvPBScrUpDw, "InvScrUpPicDn" );
    IfaceLoadSpr( InvPBScrUpOff, "InvScrUpPicNa" );
    IfaceLoadSpr( InvPBScrDwUp, "InvScrDnPic" );
    IfaceLoadSpr( InvPBScrDwDw, "InvScrDnPicDn" );
    IfaceLoadSpr( InvPBScrDwOff, "InvScrDnPicNa" );

    // Use
    IfaceLoadSpr( UseWMainPicNone, "UseMainPic" );
    IfaceLoadSpr( UseBCancelPicDown, "UseCancelPicDn" );
    IfaceLoadSpr( UseBScrUpPicDown, "UseScrUpPicDn" );
    IfaceLoadSpr( UseBScrUpPicUp, "UseScrUpPic" );
    IfaceLoadSpr( UseBScrUpPicOff, "UseScrUpPicOff" );
    IfaceLoadSpr( UseBScrDownPicDown, "UseScrDownPicDn" );
    IfaceLoadSpr( UseBScrDownPicUp, "UseScrDownPic" );
    IfaceLoadSpr( UseBScrDownPicOff, "UseScrDownPicOff" );

    // Login/Password
    IfaceLoadSpr( LogPMain, "LogMainPic" );
    IfaceLoadSpr( LogPBLogin, "LogPlayPicDn" );
    IfaceLoadSpr( LogPBReg, "LogRegPicDn" );
    IfaceLoadSpr( LogPBOptions, "LogOptionsPicDn" );
    IfaceLoadSpr( LogPBCredits, "LogCreditsPicDn" );
    IfaceLoadSpr( LogPBExit, "LogExitPicDn" );

    // Dialog
    IfaceLoadSpr( DlgPMain, "DlgMainPic" );
    IfaceLoadSpr( DlgPAnsw, "DlgAnswPic" );
    IfaceLoadSpr( DlgPBBarter, "DlgBarterPicDn" );
    IfaceLoadSpr( DlgPBSay, "DlgSayPicDn" );
    DlgAvatarPic = NULL;
    // Barter
    IfaceLoadSpr( BarterPMain, "BarterMainPic" );
    IfaceLoadSpr( BarterPBOfferDn, "BarterOfferPic" );
    IfaceLoadSpr( BarterPBTalkDn, "BarterTalkPic" );
    IfaceLoadSpr( BarterPBC1ScrUpDn, "BarterCont1ScrUpPicDn" );
    IfaceLoadSpr( BarterPBC2ScrUpDn, "BarterCont2ScrUpPicDn" );
    IfaceLoadSpr( BarterPBC1oScrUpDn, "BarterCont1oScrUpPicDn" );
    IfaceLoadSpr( BarterPBC2oScrUpDn, "BarterCont2oScrUpPicDn" );
    IfaceLoadSpr( BarterPBC1ScrDnDn, "BarterCont1ScrDnPicDn" );
    IfaceLoadSpr( BarterPBC2ScrDnDn, "BarterCont2ScrDnPicDn" );
    IfaceLoadSpr( BarterPBC1oScrDnDn, "BarterCont1oScrDnPicDn" );
    IfaceLoadSpr( BarterPBC2oScrDnDn, "BarterCont2oScrDnPicDn" );

    // Cursors
    SprMngr.SurfType = RES_IFACE;
    CurPMove = SprMngr.LoadAnimation( "msef001.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPMoveBlock = SprMngr.LoadAnimation( "msef002.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPUseItem = SprMngr.LoadAnimation( "acttohit.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPUseSkill = SprMngr.LoadAnimation( "crossuse.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPWait = SprMngr.LoadAnimation( "wait2.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPHand = SprMngr.LoadAnimation( "hand.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPDef = SprMngr.LoadAnimation( "actarrow.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPScrRt = SprMngr.LoadAnimation( "screast.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPScrLt = SprMngr.LoadAnimation( "scrwest.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPScrUp = SprMngr.LoadAnimation( "scrnorth.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPScrDw = SprMngr.LoadAnimation( "scrsouth.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPScrRU = SprMngr.LoadAnimation( "scrneast.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPScrLU = SprMngr.LoadAnimation( "scrnwest.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPScrRD = SprMngr.LoadAnimation( "scrseast.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    CurPScrLD = SprMngr.LoadAnimation( "scrswest.frm", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    SprMngr.SurfType = RES_NONE;
    if( !CurPMove )
        return __LINE__;
    if( !CurPMoveBlock )
        return __LINE__;
    if( !CurPUseItem )
        return __LINE__;
    if( !CurPUseSkill )
        return __LINE__;
    if( !CurPWait )
        return __LINE__;
    if( !CurPHand )
        return __LINE__;
    if( !CurPDef )
        return __LINE__;
    if( !CurPScrRt )
        return __LINE__;
    if( !CurPScrLt )
        return __LINE__;
    if( !CurPScrUp )
        return __LINE__;
    if( !CurPScrDw )
        return __LINE__;
    if( !CurPScrRU )
        return __LINE__;
    if( !CurPScrLU )
        return __LINE__;
    if( !CurPScrRD )
        return __LINE__;
    if( !CurPScrLD )
        return __LINE__;

    // LMenu
    IfaceLoadSpr( LmenuPTalkOff, "LMenuTalkPic" );
    IfaceLoadSpr( LmenuPTalkOn, "LMenuTalkPicDn" );
    IfaceLoadSpr( LmenuPLookOff, "LMenuLookPic" );
    IfaceLoadSpr( LmenuPLookOn, "LMenuLookPicDn" );
    IfaceLoadSpr( LmenuPBreakOff, "LMenuCancelPic" );
    IfaceLoadSpr( LmenuPBreakOn, "LMenuCancelPicDn" );
    IfaceLoadSpr( LmenuPUseOff, "LMenuUsePic" );
    IfaceLoadSpr( LmenuPUseOn, "LMenuUsePicDn" );
    IfaceLoadSpr( LmenuPGMFollowOff, "LMenuGMFollowPic" );
    IfaceLoadSpr( LmenuPGMFollowOn, "LMenuGMFollowPicDn" );
    IfaceLoadSpr( LmenuPRotateOff, "LMenuRotatePic" );
    IfaceLoadSpr( LmenuPRotateOn, "LMenuRotatePicDn" );
    IfaceLoadSpr( LmenuPDropOff, "LMenuDropPic" );
    IfaceLoadSpr( LmenuPDropOn, "LMenuDropPicDn" );
    IfaceLoadSpr( LmenuPUnloadOff, "LMenuUnloadPic" );
    IfaceLoadSpr( LmenuPUnloadOn, "LMenuUnloadPicDn" );
    IfaceLoadSpr( LmenuPSortUpOff, "LMenuSortUpPic" );
    IfaceLoadSpr( LmenuPSortUpOn, "LMenuSortUpPicDn" );
    IfaceLoadSpr( LmenuPSortDownOff, "LMenuSortDownPic" );
    IfaceLoadSpr( LmenuPSortDownOn, "LMenuSortDownPicDn" );
    IfaceLoadSpr( LmenuPPickItemOff, "LMenuPickItemPic" );
    IfaceLoadSpr( LmenuPPickItemOn, "LMenuPickItemPicDn" );
    IfaceLoadSpr( LmenuPPushOff, "LMenuPushPic" );
    IfaceLoadSpr( LmenuPPushOn, "LMenuPushPicDn" );
    IfaceLoadSpr( LmenuPBagOff, "LMenuBagPic" );
    IfaceLoadSpr( LmenuPBagOn, "LMenuBagPicDn" );
    IfaceLoadSpr( LmenuPSkillOff, "LMenuSkillPic" );
    IfaceLoadSpr( LmenuPSkillOn, "LMenuSkillPicDn" );
    IfaceLoadSpr( LmenuPBarterOpenOff, "LMenuBarterOpenPic" );
    IfaceLoadSpr( LmenuPBarterOpenOn, "LMenuBarterOpenPicDn" );
    IfaceLoadSpr( LmenuPBarterHideOff, "LMenuBarterHidePic" );
    IfaceLoadSpr( LmenuPBarterHideOn, "LMenuBarterHidePicDn" );
    IfaceLoadSpr( LmenuPWorldmapKickOff, "LMenuWorldmapKickPic" );
    IfaceLoadSpr( LmenuPWorldmapKickOn, "LMenuWorldmapKickPicDn" );
    IfaceLoadSpr( LmenuPWorldmapRuleOff, "LMenuWorldmapRulePic" );
    IfaceLoadSpr( LmenuPWorldmapRuleOn, "LMenuWorldmapRulePicDn" );
    IfaceLoadSpr( LmenuPVoteUpOff, "LMenuVoteUpPic" );
    IfaceLoadSpr( LmenuPVoteUpOn, "LMenuVoteUpPicDn" );
    IfaceLoadSpr( LmenuPVoteDownOff, "LMenuVoteDownPic" );
    IfaceLoadSpr( LmenuPVoteDownOn, "LMenuVoteDownPicDn" );

    // MiniMap
    IfaceLoadSpr( LmapPMain, "LmapMainPic" );
    IfaceLoadSpr( LmapPBOkDw, "LmapOkPicDn" );
    IfaceLoadSpr( LmapPBScanDw, "LmapScanPicDn" );
    IfaceLoadSpr( LmapPBLoHiDw, "LmapLoHiPicDn" );
    SprMngr.SurfType = RES_IFACE;
    LmapPPix = SprMngr.LoadAnimation( "green_pix.png", PATH_ART_INTRFACE, ANIM_USE_DUMMY );
    SprMngr.SurfType = RES_NONE;
    if( !LmapPPix )
        return __LINE__;

    // Skillbox
    IfaceLoadSpr( SboxPMain, "SboxMainPic" );
    IfaceLoadSpr( SboxPBCancelDn, "SboxCancelPicDn" );
    IfaceLoadSpr( SboxPBSneakDn, "SboxSneakPicDn" );
    IfaceLoadSpr( SboxPBLockPickDn, "SboxLockpickPicDn" );
    IfaceLoadSpr( SboxPBStealDn, "SboxStealPicDn" );
    IfaceLoadSpr( SboxPBTrapsDn, "SboxTrapPicDn" );
    IfaceLoadSpr( SboxPBFirstaidDn, "SboxFirstAidPicDn" );
    IfaceLoadSpr( SboxPBDoctorDn, "SboxDoctorPicDn" );
    IfaceLoadSpr( SboxPBScienceDn, "SboxSciencePicDn" );
    IfaceLoadSpr( SboxPBRepairDn, "SboxRepairPicDn" );

    // Menu option
    IfaceLoadSpr( MoptMainPic, "MoptMainPic" );
    IfaceLoadSpr( MoptOptionsPicDown, "MoptOptionsPicDn" );
    IfaceLoadSpr( MoptExitPicDown, "MoptExitPicDn" );
    IfaceLoadSpr( MoptResumePicDown, "MoptResumePicDn" );

    // Character
    IfaceLoadSpr( ChaPMain, "ChaMainPic" );
    IfaceLoadSpr( ChaPBPrintDn, "ChaPrintPicDn" );
    IfaceLoadSpr( ChaPBOkDn, "ChaOkPicDn" );
    IfaceLoadSpr( ChaPBCancelDn, "ChaCancelPicDn" );
    IfaceLoadSpr( ChaPWSlider, "ChaSliderPic" );
    IfaceLoadSpr( ChaPBSliderPlusDn, "ChaSliderPlusPicDn" );
    IfaceLoadSpr( ChaPBSliderMinusDn, "ChaSliderMinusPicDn" );

    // Switch
    IfaceLoadSpr( ChaPBSwitchPerks, "ChaSwitchPerksPic" );
    IfaceLoadSpr( ChaPBSwitchKarma, "ChaSwitchKarmaPic" );
    IfaceLoadSpr( ChaPBSwitchKills, "ChaSwitchKillsPic" );
    IfaceLoadSpr( ChaPBSwitchMask, "ChaSwitchMaskPic" );
    IfaceLoadSpr( ChaPBSwitchScrUpUp, "ChaSwitchScrUpPic" );
    IfaceLoadSpr( ChaPBSwitchScrUpDn, "ChaSwitchScrUpPicDn" );
    IfaceLoadSpr( ChaPBSwitchScrDnUp, "ChaSwitchScrDnPic" );
    IfaceLoadSpr( ChaPBSwitchScrDnDn, "ChaSwitchScrDnPicDn" );

    // Registration
    IfaceLoadSpr( RegPMain, "RegMainPic" );
    IfaceLoadSpr( RegPBSpecialPlusDn, "RegSpecialPlusPicDn" );
    IfaceLoadSpr( RegPBSpecialMinusDn, "RegSpecialMinusPicDn" );
    IfaceLoadSpr( RegPBTagSkillDn, "RegTagSkillPicDn" );

    // Traits
    IfaceLoadSpr( RegPBTraitDn, "RegTraitPicDn" );

    // Buttons
    IfaceLoadSpr( ChaPBNameDn, "ChaNamePicDn" );
    IfaceLoadSpr( ChaPBAgeDn, "ChaAgePicDn" );
    IfaceLoadSpr( ChaPBSexDn, "ChaSexPicDn" );

    // ChaName
    IfaceLoadSpr( ChaNameMainPic, "ChaNameMainPic" );

    // ChaAge
    IfaceLoadSpr( ChaAgePic, "ChaAgeMainPic" );
    IfaceLoadSpr( ChaAgeBUpDn, "ChaAgeUpPicDn" );
    IfaceLoadSpr( ChaAgeBDownDn, "ChaAgeDownPicDn" );

    // ChaSex
    IfaceLoadSpr( ChaSexPic, "ChaSexMainPic" );
    IfaceLoadSpr( ChaSexBMaleDn, "ChaSexMalePicDn" );
    IfaceLoadSpr( ChaSexBFemaleDn, "ChaSexFemalePicDn" );

    // Perk
    IfaceLoadSpr( PerkPMain, "PerkMainPic" );
    IfaceLoadSpr( PerkPBScrUpDn, "PerkScrUpPic" );
    IfaceLoadSpr( PerkPBScrDnDn, "PerkScrDnPic" );
    IfaceLoadSpr( PerkPBOkDn, "PerkOkPic" );
    IfaceLoadSpr( PerkPBCancelDn, "PerkCancelPic" );

    // Town view
    IfaceLoadSpr( TViewWMainPic, "TViewMainPic" );
    IfaceLoadSpr( TViewBBackPicDn, "TViewBackPicDn" );
    IfaceLoadSpr( TViewBEnterPicDn, "TViewEnterPicDn" );
    IfaceLoadSpr( TViewBContoursPicDn, "TViewContoursPicDn" );

    // Worldmap
    IfaceLoadSpr( WorldmapWMainPic, "WorldmapMainPic" );
    IfaceLoadSpr( WorldmapPBTownDw, "WorldmapTownPicDn" );
    IfaceLoadSpr( WorldmapPGr, "WorldmapGroupLocPic" );
    IfaceLoadSpr( WorldmapPTarg, "WorldmapGroupTargPic" );
    IfaceLoadSpr( WorldmapPStay, "WorldmapStayPic" );
    IfaceLoadSpr( WorldmapPStayDn, "WorldmapStayPicDn" );
    IfaceLoadSpr( WorldmapPStayMask, "WorldmapStayPicMask" );
    IfaceLoadSpr( WorldmapPTownInPic, "WorldmapTownInPic" );
    IfaceLoadSpr( WorldmapPTownInPicDn, "WorldmapTownInPicDn" );
    IfaceLoadSpr( WorldmapPTownInPicMask, "WorldmapTownInPicMask" );
    IfaceLoadSpr( WorldmapPTownViewPic, "WorldmapTownViewPic" );
    IfaceLoadSpr( WorldmapPTownViewPicDn, "WorldmapTownViewPicDn" );
    IfaceLoadSpr( WorldmapPTownViewPicMask, "WorldmapTownViewPicMask" );
    IfaceLoadSpr( WorldmapLocPic, "WorldmapLocPic" );
    IfaceLoadSpr( WorldmapPFollowCrit, "WorldmapFollowCritPic" );
    IfaceLoadSpr( WorldmapPFollowCritSelf, "WorldmapFollowCritSelfPic" );
    IfaceLoadSpr( WorldmapPWTab, "WorldmapTabPic" );
    IfaceLoadSpr( WorldmapPWBlankTab, "WorldmapBlankTabPic" );
    IfaceLoadSpr( WorldmapPBTabLoc, "WorldmapTabLocPicDn" );
    IfaceLoadSpr( WorldmapPTabScrUpDw, "WorldmapTabsScrUpPicDn" );
    IfaceLoadSpr( WorldmapPTabScrDwDw, "WorldmapTabsScrDnPicDn" );
    IfaceLoadAnim( WorldmapWDayTimeAnim, "WorldmapDayTimeAnim" );
    IfaceLoadSpr( WorldmapBInvPicDown, "WorldmapInvPicDn" );
    IfaceLoadSpr( WorldmapBMenuPicDown, "WorldmapMenuPicDn" );
    IfaceLoadSpr( WorldmapBChaPicDown, "WorldmapChaPicDn" );
    IfaceLoadSpr( WorldmapBPipPicDown, "WorldmapPipPicDn" );
    IfaceLoadSpr( WorldmapBFixPicDown, "WorldmapFixPicDn" );
    IfaceLoadSpr( WorldmapPLightPic0, "WorldmapLightPic0" );
    IfaceLoadSpr( WorldmapPLightPic1, "WorldmapLightPic1" );

    // PickUp
    IfaceLoadSpr( PupPMain, "PupMainPic" );
    IfaceLoadSpr( PupPTakeAllOn, "PupTAPicDn" );
    IfaceLoadSpr( PupPBOkOn, "PupOkPicDn" );
    IfaceLoadSpr( PupPBScrUpOn1, "PupScrUp1PicDn" );
    IfaceLoadSpr( PupPBScrUpOff1, "PupScrUp1PicOff" );
    IfaceLoadSpr( PupPBScrDwOn1, "PupScrDw1PicDn" );
    IfaceLoadSpr( PupPBScrDwOff1, "PupScrDw1PicOff" );
    IfaceLoadSpr( PupPBScrUpOn2, "PupScrUp2PicDn" );
    IfaceLoadSpr( PupPBScrUpOff2, "PupScrUp2PicOff" );
    IfaceLoadSpr( PupPBScrDwOn2, "PupScrDw2PicDn" );
    IfaceLoadSpr( PupPBScrDwOff2, "PupScrDw2PicOff" );
    IfaceLoadSpr( PupBNextCritLeftPicUp, "PupNextCritLeftPic" );
    IfaceLoadSpr( PupBNextCritLeftPicDown, "PupNextCritLeftPicDn" );
    IfaceLoadSpr( PupBNextCritRightPicUp, "PupNextCritRightPic" );
    IfaceLoadSpr( PupBNextCritRightPicDown, "PupNextCritRightPicDn" );

    // Pipboy
    IfaceLoadSpr( PipPMain, "PipMainPic" );
    IfaceLoadSpr( PipPWMonitor, "PipMonitorPic" );
    IfaceLoadSpr( PipPBStatusDn, "PipStatusPicDn" );
    // IfaceLoadSpr(PipPBGamesDn,"PipGamesPicDn");
    IfaceLoadSpr( PipPBAutomapsDn, "PipAutomapsPicDn" );
    IfaceLoadSpr( PipPBArchivesDn, "PipArchivesPicDn" );
    IfaceLoadSpr( PipPBCloseDn, "PipClosePicDn" );

    // Aim
    IfaceLoadSpr( AimPWMain, "AimMainPic" );
    IfaceLoadSpr( AimPBCancelDn, "AimCancelPicDn" );

    // Dialog box
    IfaceLoadSpr( DlgboxWTopPicNone, "DlgboxTopPic" );
    IfaceLoadSpr( DlgboxWMiddlePicNone, "DlgboxMiddlePic" );
    IfaceLoadSpr( DlgboxWBottomPicNone, "DlgboxBottomPic" );
    IfaceLoadSpr( DlgboxBButtonPicDown, "DlgboxButtonPicDn" );

    // Say box
    IfaceLoadSpr( SayWMainPicNone, "SayMainPic" );
    IfaceLoadSpr( SayBOkPicDown, "SayOkPicDn" );
    IfaceLoadSpr( SayBCancelPicDown, "SayCancelPicDn" );

    // Split
    IfaceLoadSpr( SplitMainPic, "SplitMainPic" );
    IfaceLoadSpr( SplitPBUpDn, "SplitUpPicDn" );
    IfaceLoadSpr( SplitPBDnDn, "SplitDownPicDn" );
    IfaceLoadSpr( SplitPBAllDn, "SplitAllPicDn" );
    IfaceLoadSpr( SplitPBDoneDn, "SplitDonePic" );
    IfaceLoadSpr( SplitPBCancelDn, "SplitCancelPic" );

    // Timer
    IfaceLoadSpr( TimerMainPic, "TimerMainPic" );
    IfaceLoadSpr( TimerBUpPicDown, "TimerUpPicDn" );
    IfaceLoadSpr( TimerBDownPicDown, "TimerDownPicDn" );
    IfaceLoadSpr( TimerBDonePicDown, "TimerDonePicDn" );
    IfaceLoadSpr( TimerBCancelPicDown, "TimerCancelPicDn" );

    // FixBoy
    IfaceLoadSpr( FixMainPic, "FixMainPic" );
    IfaceLoadSpr( FixPBScrUpDn, "FixScrUpPicDn" );
    IfaceLoadSpr( FixPBScrDnDn, "FixScrDnPicDn" );
    IfaceLoadSpr( FixPBDoneDn, "FixDonePicDn" );
    IfaceLoadSpr( FixPBFixDn, "FixFixPicDn" );

    // Input box
    IfaceLoadSpr( IboxWMainPicNone, "IboxMainPic" );
    IfaceLoadSpr( IboxBDonePicDown, "IboxDonePicDn" );
    IfaceLoadSpr( IboxBCancelPicDown, "IboxCancelPicDn" );

    WriteLog( "Interface initialization complete.\n" );
    return 0;
}
