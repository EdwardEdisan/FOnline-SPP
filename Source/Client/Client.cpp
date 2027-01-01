#include "Core.h"

#include "Client.h"
#include "CommandLine.h"
#include "ConfigFile.h"
#include "ConstantsManager.h"
#include "CraftManager.h"
#include "CritterType.h"
#include "Crypt.h"
#include "Defence.h"
#include "Exception.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "GraphicLoader.h"
#include "Ini.h"
#include "ItemManager.h"
#include "Keyboard.h"
#include "Log.h"
#include "LocalSession.h"
#include "FL/Fl.H"
#include "FL/x.H"
#include "App.h"
#include "Window.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "SoundManager.h"
#include "Text.h"
#include "Thread.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

FOClient::IfaceAnim::IfaceAnim( AnyFrames* frm, int res_type ) : Frames( frm ), Flags( 0 ), CurSpr( 0 ), LastTick( Timer::GameTick() ), ResType( res_type )
{}

FOClient*    FOClient::Self = NULL;
bool         FOClient::SpritesCanDraw = false;
uint*        FOClient::UID4 = NULL;
uint         FOClient::UIDCACHE[5] = {};
uint         FOClient::UIDCACHE2[5] = {};
uint         FOClient::UIDXOR = 0xF145668A;
uint         FOClient::UIDCALC = 0x45012345;
uint         FOClient::UIDOR = 0;

FOClient::FOClient() : Active( false )
{
    Self = this;

    ComLen = 4096;
    ComBuf = new char[ComLen];
    ZStreamOk = false;
    Sock = INVALID_SOCKET;
    BytesReceive = 0;
    BytesRealReceive = 0;
    BytesSend = 0;
    IsConnected = false;
    InitNetReason = INIT_NET_REASON_NONE;

    Chosen = NULL;
    PingTick = 0;
    PingCallTick = 0;
    IsTurnBased = false;
    turnClock = {};
    TurnBasedCurCritterId = 0;
    DaySumRGB = 0;
    CurMode = 0;
    CurModeLast = 0;

    GmapCar.Car = NULL;
    Animations.resize( 10000 );

    CurVideo = NULL;
    MusicVolumeRestore = -1;

    UIDFail = false;
    MoveLastHx = UINT16_MAX;
    MoveLastHy = UINT16_MAX;

}

void _PreRestore()
{
    FOClient::Self->HexMngr.PreRestore();
}

void _PostRestore()
{
    FOClient::Self->HexMngr.PostRestore();
    FOClient::Self->SetDayTime( true );
}

uint* UID1;
bool FOClient::Init()
{
    WriteLog( "Engine initialization...\n" );

	//	these default values should be overwriten from faction.ini config
	pipboyFont = FONT_TYPE_DEFAULT;
	dialogFont = FONT_TYPE_DEFAULT;
	fixboyFont = FONT_TYPE_DEFAULT;
	messboxFont = FONT_TYPE_DEFAULT;
	loginFont = FONT_TYPE_DEFAULT;
	characterFont = FONT_TYPE_DEFAULT;
	inventoryFont = FONT_TYPE_DEFAULT;
	mapFont = FONT_TYPE_DEFAULT;

	fontManager = FontManager();
	fontManager.add(FONT_TYPE_DEFAULT);
	fontManager.add(FONT_TYPE_DEFAULT_12);
	fontManager.add(FONT_TYPE_DEFAULT_14);
	fontManager.add(FONT_TYPE_DEFAULT_16);
	fontManager.add(FONT_TYPE_DEFAULT_18);

	showTimestamps = false;

	InitMessTabs();

	activeQuestTab = FOClient::ActiveQuestTab::ALL;

    // Check the sizes of base types
    #include "StaticAssert.h"

    GET_UID0( UID0 );
    UID_PREPARE_UID4_0;

    // Another check for already runned window
    #ifndef DEV_VERSION
    {
        # ifdef FO_WINDOWS
        HANDLE h = CreateEvent( NULL, FALSE, FALSE, "_fcsync_" ); // last change 20.09.2018
        if( !h || h == INVALID_HANDLE_VALUE || GetLastError() == ERROR_ALREADY_EXISTS )
            memset( MulWndArray, 1, sizeof(MulWndArray) );
        # else
        // Todo: Linux
        # endif
    }
    #endif

    // Register dll script data
    struct CritterChangeParameter_
    {
        static void CritterChangeParameter( void*, uint ) {}
    };                                                                                    // Dummy
    GameOpt.CritterChangeParameter = &CritterChangeParameter_::CritterChangeParameter;

    GameOpt.CritterTypes = &CritType::GetRealCritType( 0 );

    struct GetDrawingSprites_
    {
        static void* GetDrawingSprites( uint& count )
        {
            Sprites& tree = Self->HexMngr.GetDrawTree();
            count = tree.Size();
            if( !count ) return NULL;
            return &(*tree.Begin() );
        }
    };
    GameOpt.GetDrawingSprites = &GetDrawingSprites_::GetDrawingSprites;

    struct GetSpriteInfo_
    {
        static void* GetSpriteInfo( uint spr_id )
        {
            return SprMngr.GetSpriteInfo( spr_id );
        }
    };
    GameOpt.GetSpriteInfo = &GetSpriteInfo_::GetSpriteInfo;

    struct GetSpriteColor_
    {
        static uint GetSpriteColor( uint spr_id, int x, int y, bool with_zoom )
        {
            return SprMngr.GetPixColor( spr_id, x, y, with_zoom );
        }
    };
    GameOpt.GetSpriteColor = &GetSpriteColor_::GetSpriteColor;

    struct IsSpriteHit_
    {
        static bool IsSpriteHit( void* sprite, int x, int y, bool check_egg )
        {
            Sprite*     sprite_ = (Sprite*)sprite;
            if( !sprite_ || !sprite_->Valid ) return false;
            SpriteInfo* si = SprMngr.GetSpriteInfo( sprite_->PSprId ? *sprite_->PSprId : sprite_->SprId );
            if( !si ) return false;
            if( si->Anim3d ) return si->Anim3d->IsIntersect( x, y );
            int sx = sprite_->ScrX - si->Width / 2 + si->OffsX + GameOpt.ScrOx + (sprite_->OffsX ? *sprite_->OffsX : 0);
            int sy = sprite_->ScrY - si->Height + si->OffsY + GameOpt.ScrOy + (sprite_->OffsY ? *sprite_->OffsY : 0);
            if( !(sprite_ = sprite_->GetIntersected( x - sx, y - sy ) ) ) return false;
            if( check_egg && SprMngr.CompareHexEgg( sprite_->HexX, sprite_->HexY, sprite_->EggType ) && SprMngr.IsEggTransp( x, y ) ) return false;
            return true;
        }
    };
    GameOpt.IsSpriteHit = &IsSpriteHit_::IsSpriteHit;

    struct GetNameByHash_
    {
        static const char* GetNameByHash( uint hash ) { return Str::GetName( hash ); }
    };
    GameOpt.GetNameByHash = &GetNameByHash_::GetNameByHash;
    struct GetHashByName_
    {
        static uint GetHashByName( const char* name ) { return Str::GetHash( name ); }
    };
    GameOpt.GetHashByName = &GetHashByName_::GetHashByName;

    // Input
    Keyb::InitKeyb();

    // Paths
    FileManager::SetDataPath( GameOpt.DataPath.c_str() );

    // Data files
    FileManager::InitDataFiles( ".\\" );

    // Cache
    FileManager::CreateDirectoryTree( FileManager::GetFullPath( "", PATH_CACHE ) );
    if( !Crypt.SetCacheTable( FileManager::GetFullPath( "default.cache", PATH_CACHE ) ) )
    {
        WriteLogF( _FUNC_, " - Can't set default cache.\n" );
        return false;
    }

    char cache_name[MAX_FOPATH];
    Str::Format( cache_name, LocalSession::guest ? "join-%s.%u" : "%s.%u", GameOpt.Host.c_str(), GameOpt.Port );

    char cache_fname[MAX_FOPATH];
    FileManager::GetFullPath( cache_name, PATH_CACHE, cache_fname );
    Str::Append( cache_fname, ".cache" );

    bool refresh_cache = (!CommandLine->IsOption( "DefCache" ) && !Crypt.IsCacheTable( cache_fname ) );

    if( !CommandLine->IsOption( "DefCache" ) && !Crypt.SetCacheTable( cache_fname ) )
    {
        WriteLogF( _FUNC_, " - Can't set cache<%s>.\n", cache_fname );
        return false;
    }

    FileManager::SetCacheName( cache_name );

    UID_PREPARE_UID4_1;

    // Check password in command line
    Password = CommandLine->GetStr( "UserPass" );

    // User and password
    if( !GameOpt.Name.length() && Password.empty() )
    {
        bool  fail = false;

        uint  len;
        char* str = (char*)Crypt.GetCache( "__name", len );
        if( str && len <= UTF8_BUF_SIZE( MAX_NAME ) )
            GameOpt.Name = str;
        else
            fail = true;
        delete[] str;

        str = (char*)Crypt.GetCache( "__pass", len );
        if( str && len <= UTF8_BUF_SIZE( MAX_NAME ) )
            Password = str;
        else
            fail = true;
        delete[] str;

        if( fail )
        {
            GameOpt.Name = "login";
            Password = "password";
            Crypt.SetCache( "__name", (uint8*)GameOpt.Name.c_str(), (uint)GameOpt.Name.length() + 1 );
            Crypt.SetCache( "__pass", (uint8*)Password.c_str(), (uint)Password.length() + 1 );
            refresh_cache = true;
        }
    }

    UID_PREPARE_UID4_2;

    // Sprite manager
    SpriteMngrParams params;
    params.PreRestoreFunc = &_PreRestore;
    params.PostRestoreFunc = &_PostRestore;
    if( !SprMngr.Init( params ) )
        return false;
    GET_UID1( UID1 );

    // Fonts
    if( !SprMngr.LoadFontFO( FONT_TYPE_FO, "OldDefault" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_TYPE_NUM, "Numbers" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_TYPE_BIG_NUM, "BigNumbers" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_TYPE_SAND_NUM, "SandNumbers" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_TYPE_SPECIAL, "Special" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_TYPE_DEFAULT, "Default" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_TYPE_THIN, "Thin" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_TYPE_FAT, "Fat" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_TYPE_BIG, "Big" ) )
        return false;
    SprMngr.SetDefaultFont( FONT_TYPE_DEFAULT, COLOR_TEXT );

    // Additional fonts
    if( !SprMngr.LoadFontFO( FONT_TYPE_DIALOG, "Dialog" ) )
    {
        if( !SprMngr.LoadFontFO( FONT_TYPE_DIALOG, "Default" ) )
            return false;
    }

	if (!SprMngr.LoadFontFO(FONT_TYPE_DEFAULT_12, "foclassic-dialog_12")) {
		if (!SprMngr.LoadFontFO(FONT_TYPE_DEFAULT_12, "Default"))
			return false;
	}

	if (!SprMngr.LoadFontFO(FONT_TYPE_DEFAULT_14, "foclassic-dialog_14")) {
		if (!SprMngr.LoadFontFO(FONT_TYPE_DEFAULT_14, "Default"))
			return false;
	}

	if (!SprMngr.LoadFontFO(FONT_TYPE_DEFAULT_16, "foclassic-dialog_16")) {
		if (!SprMngr.LoadFontFO(FONT_TYPE_DEFAULT_16, "Default"))
			return false;
	}

	if (!SprMngr.LoadFontFO(FONT_TYPE_DEFAULT_18, "foclassic-dialog_18")) {
		if (!SprMngr.LoadFontFO(FONT_TYPE_DEFAULT_18, "Default"))
			return false;
	}

	// BMF to FOFNT convertation
    if( false )
        SprMngr.LoadFontBMF( 11111, "DefaultExt" );

    // Sound manager
    SndMngr.Init();
    SndMngr.SetSoundVolume( ConfigFile->GetInt( SECTION_CLIENT, "SoundVolume", 100 ) );
    SndMngr.SetMusicVolume( ConfigFile->GetInt( SECTION_CLIENT, "MusicVolume", 100 ) );

    UID_PREPARE_UID4_3;

    // Language Packs
    string lang_name = ConfigFile->GetStr( SECTION_CLIENT, "Language", DEFAULT_LANGUAGE );
    transform( lang_name.begin(), lang_name.end(), lang_name.begin(), []( unsigned char ch ) { return static_cast<char>( ::tolower( ch ) ); } );
    if( lang_name.length() != 4 )
        lang_name = DEFAULT_LANGUAGE;

    CurLang.Init( lang_name.c_str(), PATH_TEXTS );

    MsgText = &CurLang.Msg[TEXTMSG_TEXT];
    MsgDlg = &CurLang.Msg[TEXTMSG_DLG];
    MsgItem = &CurLang.Msg[TEXTMSG_ITEM];
    MsgGame = &CurLang.Msg[TEXTMSG_GAME];
    MsgGM = &CurLang.Msg[TEXTMSG_GM];
    MsgCombat = &CurLang.Msg[TEXTMSG_COMBAT];
    MsgQuest = &CurLang.Msg[TEXTMSG_QUEST];
    MsgHolo = &CurLang.Msg[TEXTMSG_HOLO];
    MsgCraft = &CurLang.Msg[TEXTMSG_CRAFT];
    MsgInternal = &CurLang.Msg[TEXTMSG_INTERNAL];
    MsgUserHolo = new FOMsg;
    MsgUserHolo->LoadMsgFile( USER_HOLO_TEXTMSG_FILE, PATH_TEXTS );

    // CritterCl types
    CritType::InitFromMsg( MsgInternal );
    GET_UID2( UID2 );

    // Resource manager
    ResMngr.Refresh();

    UID_PREPARE_UID4_4;

    // Wait screen
    ScreenModeMain = CLIENT_MAIN_SCREEN_WAIT;
    CurMode = CURSOR_WAIT;
    WaitPic = ResMngr.GetRandomSplash();
    if( SprMngr.BeginScene( COLOR_XRGB( 0, 0, 0 ) ) )
    {
        WaitDraw();
        SprMngr.EndScene();
    }

    // Constants
    ConstantsManager::Initialize( PATH_DATA );

    // Base ini options
    if( !AppendIfaceIni( NULL ) )
        return false;

    // Scripts
    if( !ReloadScripts( true ) )
        refresh_cache = true;

    #if defined(FO_WINDOWS)
    // Offline graphics tests run before the server supplies client_main.fos.
    if( CommandLine->IsOption( "GraphicsSmoke" ) && CommandLine->IsOption( "CheckWorldmap" ) )
        AppendIfaceIni( "faction.ini" );
    #endif
    // Load interface
    int res = InitIface();
    if( res != 0 )
    {
        WriteLog( "Init interface fail, error<%d>.\n", res );
        return false;
    }

    // Quest Manager
    QuestMngr.Init( MsgQuest );

    // Item manager
    if( !ItemMngr.Init() )
        return false;

    // Item prototypes
    ItemMngr.ClearProtos();
    uint   protos_len;
    uint8* protos = Crypt.GetCache( "item_protos", protos_len );
    if( protos )
    {
        uint8* protos_uc = Crypt.Uncompress( protos, protos_len, 15 );
        delete[] protos;

        uint   protos_count_len;
        uint8* protos_count = Crypt.GetCache( "item_protos_count", protos_count_len );
        uint   count = 0;
        if( protos_count )
        {
            count = *(uint*)protos_count;
            delete[] protos_count;
            if( count != protos_len / sizeof(ProtoItem) )
                count = 0;
        }

        if( protos_uc )
        {
            if( count )
            {
                ProtoItemVec proto_items;
                proto_items.resize( count );
                memcpy( (void*)&proto_items[0], protos_uc, protos_len );
                ItemMngr.ParseProtos( proto_items );
            }

            delete[] protos_uc;
        }
    }

    // MrFixit
    MrFixit.LoadCrafts( *MsgCraft );
    MrFixit.GenerateNames( *MsgGame, *MsgItem );  // After Item manager init

    // Hex manager
    if( !HexMngr.Init() )
        return false;
    GET_UID3( UID3 );

    // Other
    SetGameColor( COLOR_IFACE );
    ScreenOffsX = 0;
    ScreenOffsY = 0;
    ScreenOffsXf = 0.0f;
    ScreenOffsYf = 0.0f;
    ScreenOffsStep = 0.0f;
    ScreenOffsNextTick = 0;
    RebuildLookBorders = false;
    DrawLookBorders = false;
    DrawShootBorders = false;

    UID_PREPARE_UID4_5;

    LookBorders.clear();
    ShootBorders.clear();

    UID_PREPARE_UID4_6;

    WriteLog( "Engine initialization complete.\n" );
    Active = true;
    GET_UID4( UID4 );

    // Start game
    // Check cache
    if( LocalSession::enabled )
    {
        WorldNeedsCache = refresh_cache;
        WriteLog( "Local world menu ready, cold cache %d.\n", (int)refresh_cache );
    }
    else if( refresh_cache )
    {
        InitNetReason = INIT_NET_REASON_CACHE;
    }
    // Begin game
    else if( CommandLine->IsOption( "Start" ) )
    {
        LogTryConnect();
    }
    // Intro
    else if( !CommandLine->IsOption( "SkipIntro" ) )
    {
        if( MsgGame->Count( STR_MUSIC_MAIN_THEME ) )
            MusicAfterVideo = MsgGame->GetStr( STR_MUSIC_MAIN_THEME );
        for( uint i = STR_VIDEO_INTRO_BEGIN; i < STR_VIDEO_INTRO_END; i++ )
            if( MsgGame->Count( i ) )
                AddVideo( MsgGame->GetStr( i, 0 ), true, false );

        if( !IsVideoPlayed() )
        {
            ScreenFadeOut();
            if( MusicAfterVideo != "" )
            {
                SndMngr.PlayMusic( MusicAfterVideo.c_str() );
                MusicAfterVideo = "";
            }
        }
    }

    // Disable dumps if multiple window detected
    if( MulWndArray[11] )
        CatchExceptions( NULL );

    return true;
}

void FOClient::Finish()
{
    WriteLog( "Engine finish...\n" );


    Keyb::Finish();
    NetDisconnect();
    HexMngr.Finish();
    for( auto* anim : Animations )
        delete anim;
    Animations.clear();
    ResMngr.Finish();
    SprMngr.Finish();
    SndMngr.Finish();
    QuestMngr.Finish();
    MrFixit.Finish();
    Script::Finish();

    SAFEDELA( ComBuf );

    for( auto it = IntellectWords.begin(), end = IntellectWords.end(); it != end; ++it )
    {
        delete[] (*it).first;
        delete[] (*it).second;
    }
    IntellectWords.clear();
    for( auto it = IntellectSymbols.begin(), end = IntellectSymbols.end(); it != end; ++it )
    {
        delete[] (*it).first;
        delete[] (*it).second;
    }
    IntellectSymbols.clear();
    FileManager::EndOfWork();

    Active = false;
    WriteLog( "Engine finish complete.\n" );
}

int FOClient::MainLoop()
{
    if( LocalSession::enabled && LocalSession::state != LocalSession::State::Playing )
    {
        LocalSession::manualPause = false;
        Timer::SetGamePause( false );
    }
    if( LocalSession::enabled && WorldMenuFrame() )
        return 1;

    // Fixed FPS
    double start_loop = Timer::AccurateTick();

    // FPS counter
    static uint last_call = Timer::FastTick();
    static uint call_counter = 0;
    if( (Timer::FastTick() - last_call) >= 1000 )
    {
        GameOpt.FPS = call_counter;
        call_counter = 0;
        last_call = Timer::FastTick();
    }
    else
    {
        call_counter++;
    }

    //CHECK_MULTIPLY_WINDOWS0;

    // Network
    // Init Net
    if( InitNetReason != INIT_NET_REASON_NONE )
    {
        int reason = InitNetReason;
        InitNetReason = INIT_NET_REASON_NONE;

        // Wait screen
        ShowMainScreen( CLIENT_MAIN_SCREEN_WAIT );

        // Connect to server
        if( !InitNet() )
        {
            ShowMainScreen( CLIENT_MAIN_SCREEN_LOGIN );
            AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_CONN_FAIL ) );
            return 1;
        }

        // After connect things
        if( reason == INIT_NET_REASON_CACHE )
            Net_SendLogIn( NULL, NULL );
        else if( reason == INIT_NET_REASON_LOGIN )
            Net_SendLogIn( GameOpt.Name.c_str(), Password.c_str() );
        else if( reason == INIT_NET_REASON_REG )
            Net_SendCreatePlayer( RegNewCr );
		else {
			WriteLog("DC: After connect things");
			NetDisconnect();
		}
    }

    // Parse Net
    if( IsConnected )
        ParseSocket();

    // Exit in Login screen if net disconnect
    if( !IsConnected && !IsMainScreen( CLIENT_MAIN_SCREEN_LOGIN ) && !IsMainScreen( CLIENT_MAIN_SCREEN_REGISTRATION ) && !IsMainScreen( CLIENT_MAIN_SCREEN_CREDITS ) )
        ShowMainScreen( CLIENT_MAIN_SCREEN_LOGIN );

    // Input
    ConsoleProcess();
    IboxProcess();
    if( LocalSession::liveEditor && (!IsConnected || GetActiveScreen() != CLIENT_SCREEN_MENU || !LocalSession::CanEdit()) )
        LocalSession::liveEditor = false;
    if( !LocalSession::liveEditor && !LocalSession::confirmEnd )
    {
        ParseKeyboard();
        if( LocalSession::manualPause && GetActiveScreen() == CLIENT_SCREEN_NONE )
            MainWindow->MouseEvents.clear();
        else ParseMouse();
    }

    //CHECK_MULTIPLY_WINDOWS1;

    if( LocalSession::enabled )
    {
        const bool playing = IsConnected && Chosen &&
            (IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) || IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ));
        if( !playing || GetActiveScreen() != CLIENT_SCREEN_PIPBOY || PipMode != PIP__ALARM )
            LocalSession::CancelRest();
        Timer::SetGamePause( LocalSession::UpdatePause( playing, IsScreenPresent( CLIENT_SCREEN_MENU ),
            IsScreenPresent( CLIENT_SCREEN_DIALOG ) || IsScreenPresent( CLIENT_SCREEN_BARTER ) ||
            IsScreenPresent( CLIENT_SCREEN_DIALOGBOX ), IsScreenPresent( CLIENT_SCREEN_INVENTORY ), MainWindow->Focused ) );
    }

    // Process
    SoundProcess();
    AnimProcess();

    // Game time
    const uint full_second = GameOpt.FullSecond;
    Timer::ProcessGameTime();
    if( full_second != GameOpt.FullSecond )
        SetDayTime( false );

    if( IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ) )
    {
        CrittersProcess();
        WorldmapProcess();
        LMenuTryCreate();
    }
    else if( IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) && HexMngr.IsMapLoaded() )
    {
        int screen = GetActiveScreen();
        if( screen == CLIENT_SCREEN_NONE || screen == CLIENT_SCREEN_WM_TOWNVIEW || HexMngr.AutoScroll.Active )
        {
            if( HexMngr.Scroll() )
            {
                LMenuSet( LMENU_OFF );
                LookBordersPrepare();
            }
        }
        CrittersProcess();
        HexMngr.ProcessItems();
        HexMngr.ProcessRain();
        LMenuTryCreate();
    }
    else if( IsMainScreen( CLIENT_MAIN_SCREEN_CREDITS ) )
    {
        // CreditsDraw();
    }

    if( IsScreenPresent( CLIENT_SCREEN_ELEVATOR ) )
        ElevatorProcess();

    //CHECK_MULTIPLY_WINDOWS2;

    // Script loop
    static uint next_call = 0;
    if( Timer::FastTick() >= next_call )
    {
        uint wait_tick = 1000;
        if( Script::PrepareContext( ClientFunctions.Loop, _FUNC_, "Game" ) && Script::RunPrepared() )
            wait_tick = Script::GetReturnedUInt();
        next_call = Timer::FastTick() + wait_tick;
    }
    Script::ScriptGarbager();

    // Video
    if( IsVideoPlayed() )
    {
        RenderVideo();
        return 1;
    }

    if( LocalSession::liveEditor || LocalSession::confirmEnd )
    {
        WorldMenuFrame( true );
        return 1;
    }

    //CHECK_MULTIPLY_WINDOWS3;

    // Render
    if( !SprMngr.BeginScene( COLOR_XRGB( 0, 0, 0 ) ) )
        return 0;

    ProcessScreenEffectQuake();

    DrawIfaceLayer( 1 );

    if( GetMainScreen() == CLIENT_MAIN_SCREEN_GAME && HexMngr.IsMapLoaded() )
    {
        GameDraw();
    }

    DrawIfaceLayer( 2 );

    ConsoleDraw();
    MessBoxDraw();

    //CHECK_MULTIPLY_WINDOWS4;

    DrawIfaceLayer( 3 );

    LMenuDraw();
    CurDraw();

    DrawIfaceLayer( 4 );

    SprMngr.Flush();
    ProcessScreenEffectFading();

    //CHECK_MULTIPLY_WINDOWS5;

    SprMngr.EndScene();

    // Fixed FPS
    if( !GameOpt.VSync && GameOpt.FixedFPS )
    {
        if( GameOpt.FixedFPS > 0 )
        {
            static double balance = 0.0;
            double        elapsed = Timer::AccurateTick() - start_loop;
            double        need_elapsed = 1000.0 / (double)GameOpt.FixedFPS;
            if( need_elapsed > elapsed )
            {
                double sleep = need_elapsed - elapsed + balance;
                balance = fmod( sleep, 1.0 );
                Thread::Sleep( (uint)floor( sleep ) );
            }
        }
        else
        {
            Thread::Sleep( -GameOpt.FixedFPS );
        }
    }

    return 1;
}
