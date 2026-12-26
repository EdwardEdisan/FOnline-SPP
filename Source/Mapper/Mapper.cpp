#include "Core.h"

#include "CommandLine.h"
#include "ConfigFile.h"
#include "ConstantsManager.h"
#include "CritterManager.h"
#include "CritterType.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "GraphicLoader.h"
#include "Ini.h"
#include "ItemManager.h"
#include "Keyboard.h"
#include "Log.h"
#include "Mapper.h"
#include "MapperABI64.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "Text.h"
#include "Thread.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void _PreRestore()
{
    FOMapper::Self->HexMngr.PreRestore();
}

void _PostRestore()
{
    FOMapper::Self->HexMngr.PostRestore();
    FOMapper::Self->ChangeGameTime();
}

FOMapper::IfaceAnim::IfaceAnim( AnyFrames* frm, int res_type ) : Frames( frm ), Flags( 0 ), CurSpr( 0 ), LastTick( Timer::FastTick() ), ResType( res_type )
{}

bool      FOMapper::SpritesCanDraw = false;
FOMapper* FOMapper::Self = NULL;
FOMapper::FOMapper()
{
    Self = this;
    DrawCrExtInfo = 0;
    IsMapperStarted = false;
    Animations.resize( 10000 );
}

bool FOMapper::Init()
{
    WriteLog( "Mapper initialization...\n" );

    // Check the sizes of base types
    #include "StaticAssert.h"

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

    // Options
    GameOpt.ScrollCheck = false;

    // File manager
    FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );
    FileManager::InitDataFiles( GameOpt.ClientPath.c_str() );
    FileManager::InitDataFiles( ".\\" );

    // Cache
    FileManager::CreateDirectoryTree( FileManager::GetFullPath( "", PATH_CACHE ) );
    char cache_name[MAX_FOPATH];
    Str::Format( cache_name, "%s.%u", GameOpt.Host.c_str(), GameOpt.Port );
    FileManager::SetCacheName( cache_name );

    // Sprite manager
    SpriteMngrParams params;
    params.PreRestoreFunc = &_PreRestore;
    params.PostRestoreFunc = &_PostRestore;
    if( !SprMngr.Init( params ) )
        return false;

    // Fonts
    if( !SprMngr.LoadFontFO( FONT_FO, "OldDefault" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_NUM, "Numbers" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_BIG_NUM, "BigNumbers" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_SAND_NUM, "SandNumbers" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_SPECIAL, "Special" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_DEFAULT, "Default" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_THIN, "Thin" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_FAT, "Fat" ) )
        return false;
    if( !SprMngr.LoadFontFO( FONT_BIG, "Big" ) )
        return false;
    SprMngr.SetDefaultFont( FONT_DEFAULT, COLOR_TEXT );

    // Names
    ConstantsManager::Initialize( PATH_DATA );
    FileManager::SetDataPath( GameOpt.ServerPath.c_str() );
    ConstantsManager::Initialize( PATH_SERVER_DATA );
    FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );

    // Resource manager
    ResMngr.Refresh();

    if( SprMngr.BeginScene( COLOR_XRGB( 100, 100, 100 ) ) )
        SprMngr.EndScene();

    int res = InitIface();
    if( res != 0 )
    {
        WriteLog( "Error<%d>.\n", res );
        return false;
    }

    // Script system
    InitScriptSystem();

    // Server path
    FileManager::SetDataPath( GameOpt.ServerPath.c_str() );

    // Language Packs
    string lang_name;
    if( !ConfigFile->IsSectionKeyEmpty( SECTION_SERVER, "Languages" ) )
        lang_name = ConfigFile->GetStrVec( SECTION_SERVER, "Languages" ).front();
    else
        lang_name = ConfigFile->GetStr( SECTION_SERVER, "Language_0", DEFAULT_LANGUAGE );

    transform( lang_name.begin(), lang_name.end(), lang_name.begin(), []( unsigned char ch ) { return static_cast<char>( ::tolower( ch ) ); } );

    if( lang_name.size() != 4 )
        lang_name = DEFAULT_LANGUAGE;

    if( !CurLang.Init( lang_name.c_str(), PATH_SERVER_TEXTS ) )
        return false;

    MsgText = &CurLang.Msg[TEXTMSG_TEXT];
    MsgDlg = &CurLang.Msg[TEXTMSG_DLG];
    MsgItem = &CurLang.Msg[TEXTMSG_ITEM];
    MsgGame = &CurLang.Msg[TEXTMSG_GAME];
    MsgGM = &CurLang.Msg[TEXTMSG_GM];
    MsgCombat = &CurLang.Msg[TEXTMSG_COMBAT];
    MsgQuest = &CurLang.Msg[TEXTMSG_QUEST];
    MsgHolo = &CurLang.Msg[TEXTMSG_HOLO];
    MsgCraft = &CurLang.Msg[TEXTMSG_CRAFT];

    // Critter types
    CritType::InitFromFile( NULL );

    // Item manager
    if( !ItemMngr.Init() )
        return false;
    if( !ItemMngr.LoadProtos() )
        return false;

    // Fill default critter parameters
    for( int i = 0; i < MAPOBJ_CRITTER_PARAMS; i++ )
        DefaultCritterParam[i] = -1;
    DefaultCritterParam[0] = ST_DIALOG_ID;
    DefaultCritterParam[1] = ST_AI_ID;
    DefaultCritterParam[2] = ST_BAG_ID;
    DefaultCritterParam[3] = ST_TEAM_ID;
    DefaultCritterParam[4] = ST_NPC_ROLE;
    DefaultCritterParam[5] = ST_REPLICATION_TIME;

    // Critters Manager
    if( !CrMngr.Init() )
        return false;
    if( !CrMngr.LoadProtos() )
        return false;

    // Initialize tabs
    CritData* cr_protos = CrMngr.GetAllProtos();
    for( int i = 1; i < MAX_PROTO_CRITTERS; i++ )
    {
        CritData* data = &cr_protos[i];
        if( data->ProtoId )
        {
            data->BaseType = data->Params[ST_BASE_CRTYPE];
            Tabs[INT_MODE_CRIT][DEFAULT_SUB_TAB].NpcProtos.push_back( data );
            Tabs[INT_MODE_CRIT][CrMngr.ProtosCollectionName[i]].NpcProtos.push_back( data );
        }
    }

    ProtoItemVec item_protos;
    ItemMngr.GetCopyAllProtos( item_protos );
    for( const ProtoItem& proto : item_protos )
    {
        Tabs[INT_MODE_ITEM][DEFAULT_SUB_TAB].ItemProtos.push_back( proto );
        Tabs[INT_MODE_ITEM][proto.CollectionName].ItemProtos.push_back( proto );
    }

    for( int i = 0; i < TAB_COUNT; i++ )
    {
        if( Tabs[i].empty() )
            Tabs[i][DEFAULT_SUB_TAB].Scroll = 0;
        TabsActive[i] = &(*Tabs[i].begin() ).second;
    }

    TabsTiles[INT_MODE_TILE].TileDirs.push_back( FileManager::GetPath( PATH_ART_TILES ) );
    TabsTiles[INT_MODE_TILE].TileSubDirs.push_back( true );

    // Initialize tabs scroll and names
    memzero( TabsScroll, sizeof(TabsScroll) );
    for( int i = INT_MODE_CUSTOM0; i <= INT_MODE_CUSTOM9; i++ )
        TabsName[i] = "-";
    TabsName[INT_MODE_ITEM] = "Item";
    TabsName[INT_MODE_TILE] = "Tile";
    TabsName[INT_MODE_CRIT] = "Crit";
    TabsName[INT_MODE_FAST] = "Fast";
    TabsName[INT_MODE_IGNORE] = "Ign";
    TabsName[INT_MODE_INCONT] = "Inv";
    TabsName[INT_MODE_MESS] = "Msg";
    TabsName[INT_MODE_LIST] = "Maps";

    // Restore to client path
    FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );

    // Hex manager
    if( !HexMngr.Init() )
        return false;
    HexMngr.ReloadSprites();
    HexMngr.SwitchShowTrack();
    DayTime = 432720;
    ChangeGameTime();
    AnyId = 0x7FFFFFFF;

    string map_name = CommandLine->GetStr( "Map" );
    if( !map_name.empty() )
    {
        FileManager::SetDataPath( GameOpt.ServerPath.c_str() );

        ProtoMap* pmap = new ProtoMap();
        bool      initialized = pmap->Init( 0xFFFF, map_name.c_str(), PATH_SERVER_MAPS );

        FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );

        if( initialized && HexMngr.SetProtoMap( *pmap ) )
        {
            int hexX = CommandLine->GetInt( "HexX", -1 );
            int hexY = CommandLine->GetInt( "HexY", -1 );

            if( hexX < 0 || hexX >= pmap->Header.MaxHexX )
                hexX = pmap->Header.WorkHexX;
            if( hexY < 0 || hexY >= pmap->Header.MaxHexY )
                hexY = pmap->Header.WorkHexY;

            HexMngr.FindSetCenter( hexX, hexY );
            CurProtoMap = pmap;
            LoadedProtoMaps.push_back( pmap );
            WriteLog( "Loaded map<%s> (%u x %u).\n", map_name.c_str(), (uint)pmap->Header.MaxHexX, (uint)pmap->Header.MaxHexY );
        }
        else
        {
            WriteLog( "Unable to load map<%s>.\n", map_name.c_str() );
            pmap->Release();
        }
    }

    // Start script
    RunStartScript();

    // Refresh resources after start script executed
    ResMngr.Refresh();
    for( int tab = 0; tab < TAB_COUNT; tab++ )
        RefreshTiles( tab );
    RefreshCurProtos();

    IsMapperStarted = true;
    WriteLog( "Mapper initialization complete.\n" );
    return true;
}

void FOMapper::Finish()
{
    WriteLog( "Mapper finish...\n" );
    Keyb::Finish();
    HexMngr.Finish();
    for( auto* anim : Animations )
        delete anim;
    Animations.clear();
    ResMngr.Finish();
    SprMngr.Finish();
    CrMngr.Finish();
    FileManager::EndOfWork();
    FinishScriptSystem();
    WriteLog( "Mapper finish complete.\n" );
}

void FOMapper::ChangeGameTime()
{
    GameOpt.Minute = DayTime % 60;
    GameOpt.Hour = DayTime / 60 % 24;
    uint color = GetColorDay( HexMngr.GetMapDayTime(), HexMngr.GetMapDayColor(), HexMngr.GetMapTime(), NULL );
    SprMngr.SetSpritesColor( COLOR_GAME_RGB( (color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF ) );
    HexMngr.RefreshMap();
}

void FOMapper::MainLoop()
{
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

    // Script loop
    static uint next_call = 0;
    if( MapperFunctions.Loop && Timer::FastTick() >= next_call )
    {
        uint wait_tick = 60000;
        if( Script::PrepareContext( MapperFunctions.Loop, _FUNC_, "Mapper" ) && Script::RunPrepared() )
            wait_tick = Script::GetReturnedUInt();
        next_call = Timer::FastTick() + wait_tick;
    }
    Script::ScriptGarbager();

    // Input
    ConsoleProcess();
    ParseKeyboard();
    ParseMouse();

    // Process
    AnimProcess();

    if( HexMngr.IsMapLoaded() )
    {
        for( auto it = HexMngr.GetCritters().begin(), end = HexMngr.GetCritters().end(); it != end; ++it )
        {
            CritterCl* cr = (*it).second;
            cr->Process();

            //	if(cr->IsNeedReSet())
            //	{
            //		HexMngr.RemoveCrit(cr);
            //		HexMngr.SetCrit(cr);
            //		cr->ReSetOk();
            //	}

            if( cr->IsNeedMove() )
            {
                bool       err_move = ( (!cr->IsRunning && !CritType::IsCanWalk( cr->GetCrType() ) ) || (cr->IsRunning && !CritType::IsCanRun( cr->GetCrType() ) ) );
                uint16     old_hx = cr->GetHexX();
                uint16     old_hy = cr->GetHexY();
                MapObject* mobj = FindMapObject( old_hx, old_hy, MAP_OBJECT_CRITTER, cr->Flags, false );
                if( !err_move && mobj && HexMngr.TransitCritter( cr, cr->MoveSteps[0].first, cr->MoveSteps[0].second, true, false ) )
                {
                    cr->MoveSteps.erase( cr->MoveSteps.begin() );
                    mobj->MapX = cr->GetHexX();
                    mobj->MapY = cr->GetHexY();
                    mobj->Dir = cr->GetDir();

                    // Move inventory items
                    for( uint i = 0, j = (uint)CurProtoMap->MObjects.size(); i < j; i++ )
                    {
                        MapObject* mo = CurProtoMap->MObjects[i];
                        if( mo->ContainerUID && mo->ContainerUID == mobj->UID )
                        {
                            mo->MapX = mobj->MapX;
                            mo->MapY = mobj->MapY;
                        }
                    }
                }
                else
                {
                    cr->MoveSteps.clear();
                }

                HexMngr.RebuildLight();
            }
        }

        HexMngr.Scroll();
        HexMngr.ProcessItems();
        HexMngr.ProcessRain();
    }

    // Render
    if( !SprMngr.BeginScene( COLOR_XRGB( 100, 100, 100 ) ) )
    {
        Thread::Sleep( 100 );
        return;
    }

    DrawIfaceLayer( 0 );
    if( HexMngr.IsMapLoaded() )
    {
        HexMngr.DrawMap();

        // Texts on heads
        if( DrawCrExtInfo )
        {
            for( auto it = HexMngr.GetCritters().begin(), end = HexMngr.GetCritters().end(); it != end; ++it )
            {
                CritterCl* cr = (*it).second;
                if( cr->SprDrawValid )
                {
                    MapObject* mobj = FindMapObject( cr->GetHexX(), cr->GetHexY(), MAP_OBJECT_CRITTER, cr->Flags, false );
                    CritData*  pnpc = CrMngr.GetProto( mobj->ProtoId );
                    if( !mobj || !pnpc )
                        continue;
                    char str[512] = { 0 };

                    if( DrawCrExtInfo == 1 )
                        Str::Format( str, "|0xffaabbcc ProtoId...%u\n|0xffff1122 DialogId...%u\n|0xff4433ff BagId...%u\n|0xff55ff77 TeamId...%u\n", mobj->ProtoId, cr->Params[ST_DIALOG_ID], cr->Params[ST_BAG_ID], cr->Params[ST_TEAM_ID] );
                    else if( DrawCrExtInfo == 2 )
                        Str::Format( str, "|0xff11ff22 NpcRole...%u\n|0xffccaabb AiPacket...%u (%u)\n|0xffff00ff RespawnTime...%d\n", cr->Params[ST_NPC_ROLE], cr->Params[ST_AI_ID], pnpc->Params[ST_AI_ID], cr->Params[ST_REPLICATION_TIME] );
                    else if( DrawCrExtInfo == 3 )
                        Str::Format( str, "|0xff00ff00 ScriptName...%s\n|0xffff0000 FuncName...%s\n", mobj->ScriptName, mobj->FuncName );

                    cr->SetText( str, COLOR_TEXT_WHITE, 60000000 );
                    cr->DrawTextOnHead();
                }
            }
        }

        // Texts on map
        uint tick = Timer::FastTick();
        for( auto it = GameMapTexts.begin(); it != GameMapTexts.end();)
        {
            MapText& t = (*it);
            if( tick >= t.StartTick + t.Tick )
                it = GameMapTexts.erase( it );
            else
            {
                int    procent = Procent( t.Tick, tick - t.StartTick );
                Rect   r = t.Pos.Interpolate( t.EndPos, procent );
                Field& f = HexMngr.GetField( t.HexX, t.HexY );
                int    x = (int)( (f.ScrX + HEX_W / 2 + GameOpt.ScrOx) / GameOpt.SpritesZoom - 100.0f - (float)(t.Pos.L - r.L) );
                int    y = (int)( (f.ScrY + HEX_LINE_H / 2 - t.Pos.H() - (t.Pos.T - r.T) + GameOpt.ScrOy) / GameOpt.SpritesZoom - 70.0f );
                uint   color = t.Color;
                if( t.Fade )
                    color = (color ^ 0xFF000000) | ( (0xFF * (100 - procent) / 100) << 24 );
                SprMngr.DrawStr( Rect( x, y, x + 200, y + 70 ), t.Text.c_str(), FONT_FLAG_CENTERX | FONT_FLAG_BOTTOM | FONT_FLAG_BORDERED, color );
                it++;
            }
        }
    }

    // Iface
    DrawIfaceLayer( 1 );
    IntDraw();
    DrawIfaceLayer( 2 );
    ConsoleDraw();
    DrawIfaceLayer( 3 );
    ObjDraw();
    DrawIfaceLayer( 4 );
    CurDraw();
    DrawIfaceLayer( 5 );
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
}
