#include "Core.h"

#include "FileSystem.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "Mapper.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "Text.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void FOMapper::ConsoleDraw()
{
    if( ConsoleEdit )
        SprMngr.DrawSprite(ConsolePic, IntX + ConsolePicX, (IntVisible ? IntY : MODE_HEIGHT) + ConsolePicY);

    if( ConsoleEdit )
    {
        char* buf = (char*)Str::FormatBuf("%s", ConsoleStr.c_str() );
        Str::Insert(& buf[ConsoleCur], Timer::FastTick() % 800 < 400 ? "!" : ".");
        SprMngr.DrawStr(Rect(IntX + ConsoleTextX, (IntVisible ? IntY : MODE_HEIGHT) + ConsoleTextY, MODE_WIDTH, MODE_HEIGHT), buf, FONT_FLAG_NOBREAK);
    }
}

void FOMapper::ConsoleKeyDown(uint8 dik, const char* dik_text)
{
    if( dik == DIK_RETURN || dik == DIK_NUMPADENTER )
    {
        if( ConsoleEdit )
        {
            if( ConsoleStr.empty() )
            {
                ConsoleEdit = false;
            }
            else
            {
                ConsoleHistory.push_back(ConsoleStr);
                for( uint i = 0; i < ConsoleHistory.size() - 1; i ++ )
                {
                    if( ConsoleHistory[i] == ConsoleHistory[ConsoleHistory.size() - 1] )
                    {
                        ConsoleHistory.erase( ConsoleHistory.begin() + i );
                        i = UINT_MAX;
                    }
                }
                ConsoleHistoryCur = (int)ConsoleHistory.size();

                bool process_command = true;
                if( MapperFunctions.ConsoleMessage && Script::PrepareContext( MapperFunctions.ConsoleMessage, _FUNC_, "Mapper" ) )
                {
                    ScriptString* sstr = new ScriptString( ConsoleStr );
                    Script::SetArgObject( sstr );
                    if( Script::RunPrepared() && Script::GetReturnedBool() )
                        process_command = false;
                    ConsoleStr = sstr->c_std_str();
                    sstr->Release();
                }

                AddMess( ConsoleStr.c_str() );
                if( process_command )
                    ParseCommand( ConsoleStr.c_str() );
                ConsoleStr = "";
                ConsoleCur = 0;
            }
        }
        else
        {
            ConsoleEdit = true;
            ConsoleStr = "";
            ConsoleCur = 0;
            ConsoleHistoryCur = (int)ConsoleHistory.size();
        }

        return;
    }

    switch( dik )
    {
        case DIK_UP:
            if( ConsoleHistoryCur - 1 < 0 )
                return;
            ConsoleHistoryCur--;
            ConsoleStr = ConsoleHistory[ConsoleHistoryCur];
            ConsoleCur = (int)ConsoleStr.length();
            return;
        case DIK_DOWN:
            if( ConsoleHistoryCur + 1 >= (int)ConsoleHistory.size() )
            {
                ConsoleHistoryCur = (int)ConsoleHistory.size();
                ConsoleStr = "";
                ConsoleCur = 0;
                return;
            }
            ConsoleHistoryCur++;
            ConsoleStr = ConsoleHistory[ConsoleHistoryCur];
            ConsoleCur = (int)ConsoleStr.length();
            return;
        default:
            Keyb::GetChar( dik, dik_text, ConsoleStr, &ConsoleCur, MAX_CHAT_MESSAGE, KIF_NO_SPEC_SYMBOLS );
            ConsoleLastKey = dik;
            ConsoleLastKeyText = dik_text;
            ConsoleKeyTick = Timer::FastTick();
            ConsoleAccelerate = 1;
            return;
    }
}

void FOMapper::ConsoleKeyUp( uint8 key [[maybe_unused]] )
{
    ConsoleLastKey = 0;
    ConsoleLastKeyText = "";
}

void FOMapper::ConsoleProcess()
{
    if( !ConsoleLastKey )
        return;

    if( (int)(Timer::FastTick() - ConsoleKeyTick) >= CONSOLE_KEY_TICK - ConsoleAccelerate )
    {
        ConsoleKeyTick = Timer::FastTick();

        ConsoleAccelerate = CONSOLE_MAX_ACCELERATE;
//		if((ConsoleAccelerate*=4)>=CONSOLE_MAX_ACCELERATE) ConsoleAccelerate=CONSOLE_MAX_ACCELERATE;

        Keyb::GetChar( ConsoleLastKey, ConsoleLastKeyText.c_str(), ConsoleStr, &ConsoleCur, MAX_CHAT_MESSAGE, KIF_NO_SPEC_SYMBOLS );
    }
}

void FOMapper::ParseCommand( const char* cmd )
{
    if( !cmd || !*cmd )
        return;

    // Load map
    if( *cmd == '~' )
    {
        cmd++;
        char map_name[MAX_FOTEXT];
        Str::CopyWord( map_name, cmd, ' ', false );
        if( !map_name[0] )
        {
            AddMess( "Error parse map name." );
            return;
        }

        ProtoMap* pmap = new ProtoMap();
        FileManager::SetDataPath( GameOpt.ServerPath.c_str() );
        if( !pmap->Init( 0xFFFF, map_name, PATH_SERVER_MAPS ) )
        {
            AddMess( "File not found or truncated." );
            FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );
            return;
        }
        FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );

        SelectClear();
        if( !HexMngr.SetProtoMap( *pmap ) )
        {
            AddMess( "Load map fail." );
            return;
        }

        HexMngr.FindSetCenter( pmap->Header.WorkHexX, pmap->Header.WorkHexY );
        CurProtoMap = pmap;
        LoadedProtoMaps.push_back( pmap );

        AddMess( "Load map complete." );
    }
    // Save map
    else if( *cmd == '^' )
    {
        cmd++;

        char map_name[MAX_FOTEXT];
        Str::CopyWord( map_name, cmd, ' ', false );
        if( !map_name[0] )
        {
            AddMess( "Error parse map name." );
            return;
        }

        if( !CurProtoMap )
        {
            AddMess( "Map not loaded." );
            return;
        }

        SelectClear();
        HexMngr.RefreshMap();
        FileManager::SetDataPath( GameOpt.ServerPath.c_str() );
        if( CurProtoMap->Save( map_name, PATH_SERVER_MAPS ) )
            AddMess( "Save map success." );
        else
            AddMess( "Save map fail, see log." );
        FileManager::SetDataPath( (GameOpt.ClientPath.c_std_str() + GameOpt.DataPath.c_std_str() ).c_str() );
    }
    // Run script
    else if( *cmd == '#' )
    {
        cmd++;
        char func_name[MAX_FOTEXT];
        char str[MAX_FOTEXT] = { 0 };
        if( sscanf( cmd, "%s", func_name ) != 1 || !strlen( func_name ) )
        {
            AddMess( "Function name not typed." );
            return;
        }
        Str::Copy( str, cmd + strlen( func_name ) );
        while( str[0] == ' ' )
            Str::CopyBack( str );

        // Reparse module
        int bind_id;
        if( Str::Substring( func_name, "@" ) )
            bind_id = Script::Bind( func_name, "string %s(string)", true );
        else
            bind_id = Script::Bind( "mapper_main", func_name, "string %s(string)", true );

        if( bind_id > 0 && Script::PrepareContext( bind_id, _FUNC_, "Mapper" ) )
        {
            ScriptString* sstr = new ScriptString( str );
            Script::SetArgObject( sstr );
            if( Script::RunPrepared() )
            {
                ScriptString* sstr_ = (ScriptString*)Script::GetReturnedObject();
                AddMessFormat( Str::FormatBuf( "Result: %s", sstr_->c_str() ) );
            }
            else
            {
                AddMess( "Script execution fail." );
            }
            sstr->Release();
        }
        else
        {
            AddMess( "Function not found." );
            return;
        }
    }
    // Critter animations
    else if( *cmd == '@' )
    {
        AddMess( "Playing critter animations." );

        if( !CurProtoMap )
        {
            AddMess( "Map not loaded." );
            return;
        }

        cmd++;
        IntVec anims;
        Str::ParseLine( cmd, ' ', anims, atoi );
        if( anims.empty() )
            return;

        if( SelectedObj.size() )
        {
            for( uint i = 0; i < SelectedObj.size(); i++ )
            {
                SelMapObj& sobj = SelectedObj[i];
                if( sobj.MapNpc )
                {
                    sobj.MapNpc->ClearAnim();
                    for( uint j = 0; j < anims.size() / 2; j++ )
                        sobj.MapNpc->Animate( anims[j * 2], anims[j * 2 + 1], NULL );
                }
            }
        }
        else
        {
            CritMap& crits = HexMngr.GetCritters();
            for( auto it = crits.begin(); it != crits.end(); ++it )
            {
                CritterCl* cr = (*it).second;
                cr->ClearAnim();
                for( uint j = 0; j < anims.size() / 2; j++ )
                    cr->Animate( anims[j * 2], anims[j * 2 + 1], NULL );
            }
        }
    }
    // Other
    else if( *cmd == '*' )
    {
        char cmd_[MAX_FOTEXT];
        if( sscanf( cmd + 1, "%s", cmd_ ) != 1 )
            return;

        if( Str::CompareCase( cmd_, "new" ) )
        {
            ProtoMap* pmap = new ProtoMap();
            pmap->GenNew();

            if( !HexMngr.SetProtoMap( *pmap ) )
            {
                AddMess( "Create map fail, see log." );
                return;
            }

            AddMess( "Create map success." );
            HexMngr.FindSetCenter( 150, 150 );

            CurProtoMap = pmap;
            LoadedProtoMaps.push_back( pmap );
        }
        else if( Str::CompareCase( cmd_, "unload" ) )
        {
            AddMess( "Unload map." );

            auto it = std::find( LoadedProtoMaps.begin(), LoadedProtoMaps.end(), CurProtoMap );
            if( it == LoadedProtoMaps.end() )
                return;

            LoadedProtoMaps.erase( it );
            SelectedObj.clear();
            CurProtoMap->Clear();
            SAFEREL( CurProtoMap );

            if( LoadedProtoMaps.empty() )
            {
                HexMngr.UnloadMap();
                return;
            }

            CurProtoMap = LoadedProtoMaps[0];
            if( HexMngr.SetProtoMap( *CurProtoMap ) )
            {
                HexMngr.FindSetCenter( CurProtoMap->Header.WorkHexX, CurProtoMap->Header.WorkHexY );
                return;
            }
        }
        else if( Str::CompareCase( cmd_, "scripts" ) )
        {
            FinishScriptSystem();
            InitScriptSystem();
            RunStartScript();
            AddMess( "Scripts reloaded." );
        }
        else if( !CurProtoMap )
            return;

        if( Str::CompareCase( cmd_, "dupl" ) )
        {
            AddMess( "Find duplicates." );

            for( uint16 hx = 0; hx < HexMngr.GetMaxHexX(); hx++ )
            {
                for( uint16 hy = 0; hy < HexMngr.GetMaxHexY(); hy++ )
                {
                    Field&    f = HexMngr.GetField( hx, hy );
                    UInt16Vec pids;
                    for( auto it = f.Items.begin(), end = f.Items.end(); it != end; ++it )
                        pids.push_back( (*it)->GetProtoId() );
                    std::sort( pids.begin(), pids.end() );
                    for( uint i = 0, j = (uint)pids.size(), same = 0; i < j; i++ )
                    {
                        if( i < j - 1 && pids[i] == pids[i + 1] )
                            same++;
                        else
                        {
                            if( same )
                                AddMessFormat( "%d duplicates of %d on %d:%d.", same, pids[i], hx, hy );
                            same = 0;
                        }
                    }
                }
            }
        }
        else if( Str::CompareCase( cmd_, "scroll" ) )
        {
            AddMess( "Find alone scroll blockers." );

            for( uint16 hx = 0; hx < HexMngr.GetMaxHexX(); hx++ )
            {
                for( uint16 hy = 0; hy < HexMngr.GetMaxHexY(); hy++ )
                {
                    if( !HexMngr.GetField( hx, hy ).ScrollBlock )
                        continue;
                    uint16 hx_ = hx, hy_ = hy;
                    int    count = 0;
                    MoveHexByDir( hx_, hy_, 4, HexMngr.GetMaxHexX(), HexMngr.GetMaxHexY() );
                    for( uint8 i = 0; i < 5; i++ )
                    {
                        if( HexMngr.GetField( hx_, hy_ ).ScrollBlock )
                            count++;
                        MoveHexByDir( hx_, hy_, i, HexMngr.GetMaxHexX(), HexMngr.GetMaxHexY() );
                    }
                    if( count < 2 )
                        AddMessFormat( "Alone scroll blocker on %03d:%03d.", hx, hy );
                }
            }
        }
        else if( Str::CompareCase( cmd_, "pidpos" ) )
        {
            AddMess( "Find pid positions." );

            cmd += Str::Length( "*pidpos" );
            uint pid;
            if( sscanf( cmd, "%u", &pid ) != 1 )
            {
                AddMess( "Invalid args." );
                return;
            }

            uint count = 1;
            for( auto it = CurProtoMap->MObjects.begin(), end = CurProtoMap->MObjects.end(); it != end; ++it )
            {
                MapObject* mobj = *it;
                if( mobj->ProtoId == pid )
                {
                    AddMessFormat( "%04u) %03d:%03d %s", count, mobj->MapX, mobj->MapY, mobj->ContainerUID ? "in container" : "" );
                    count++;
                }
            }
        }
        else if( Str::CompareCase( cmd_, "size" ) )
        {
            AddMess( "Resize map." );

            cmd += Str::Length( "*size" );
            int maxhx, maxhy;
            if( sscanf( cmd, "%d%d", &maxhx, &maxhy ) != 2 )
            {
                AddMess( "Invalid args." );
                return;
            }

            SelectClear();
            HexMngr.UnloadMap();
            uint16 old_maxhx = CurProtoMap->Header.MaxHexX;
            uint16 old_maxhy = CurProtoMap->Header.MaxHexY;
            maxhx = CLAMP( maxhx, MAXHEX_MIN, MAXHEX_MAX );
            maxhy = CLAMP( maxhy, MAXHEX_MIN, MAXHEX_MAX );
            if( CurProtoMap->Header.WorkHexX >= maxhx )
                CurProtoMap->Header.WorkHexX = maxhx - 1;
            if( CurProtoMap->Header.WorkHexY >= maxhy )
                CurProtoMap->Header.WorkHexY = maxhy - 1;
            CurProtoMap->Header.MaxHexX = static_cast<uint16>( maxhx );
            CurProtoMap->Header.MaxHexY = static_cast<uint16>( maxhy );

            // Delete truncated map objects
            if( maxhx < old_maxhx || maxhy < old_maxhy )
            {
                for( auto it = CurProtoMap->MObjects.begin(); it != CurProtoMap->MObjects.end();)
                {
                    MapObject* mobj = *it;
                    if( mobj->MapX >= maxhx || mobj->MapY >= maxhy )
                    {
                        SAFEREL( mobj );
                        it = CurProtoMap->MObjects.erase( it );
                    }
                    else
                        ++it;
                }
            }

            // Resize tiles
            ProtoMap::TileVecVec tiles_field = CurProtoMap->TilesField;
            ProtoMap::TileVecVec roofs_field = CurProtoMap->RoofsField;
            CurProtoMap->TilesField.clear();
            CurProtoMap->TilesField.resize( maxhx * maxhy );
            CurProtoMap->RoofsField.clear();
            CurProtoMap->RoofsField.resize( maxhx * maxhy );
            for( int hy = 0; hy < min( (uint16)maxhy, old_maxhy ); hy++ )
            {
                for( int hx = 0; hx < min( (uint16)maxhx, old_maxhx ); hx++ )
                {
                    for( int r = 0; r <= 1; r++ )
                    {
                        ProtoMap::TileVecVec& field_from = (!r ? tiles_field : roofs_field);
                        ProtoMap::TileVecVec& field_to = (!r ? CurProtoMap->TilesField : CurProtoMap->RoofsField);
                        ProtoMap::TileVec&    tiles_from = field_from[hy * old_maxhx + hx];
                        ProtoMap::TileVec&    tiles_to = field_to[hy * maxhx + hx];
                        tiles_to = tiles_from;
                    }
                }
            }

            HexMngr.SetProtoMap( *CurProtoMap );
            HexMngr.FindSetCenter( CurProtoMap->Header.WorkHexX, CurProtoMap->Header.WorkHexY );
        }
        else if( Str::CompareCase( cmd_, "hex" ) )
        {
            AddMess( "Show hex objects." );

            cmd += Str::Length( "*hex" );
            int hx, hy;
            if( sscanf( cmd, "%d%d", &hx, &hy ) != 2 )
            {
                AddMess( "Invalid args." );
                return;
            }

            // Show all objects in this hex
            uint count = 1;
            for( auto it = CurProtoMap->MObjects.begin(); it != CurProtoMap->MObjects.end(); ++it )
            {
                MapObject* mobj = *it;
                if( mobj->MapX == hx && mobj->MapY == hy )
                {
                    AddMessFormat( "%04u) pid %03d %s", count, mobj->ProtoId, mobj->ContainerUID ? "in container" : "" );
                    count++;
                }
            }
        }
    }
    else
    {
        AddMess( "Unknown command." );
    }
}

void FOMapper::AddMess( const char* message_text )
{
    // Text
    char str[MAX_FOTEXT];
    Str::Format( str, "|%u %c |%u %s\n", COLOR_TEXT, 149, COLOR_TEXT, message_text );

    // Time
    DateTime dt;
    Timer::GetCurrentDateTime( dt );
    char     mess_time[64];
    Str::Format( mess_time, "%02d:%02d:%02d ", dt.Hour, dt.Minute, dt.Second );

    // Add
    MessBox.push_back( MessBoxMessage( 0, str, mess_time ) );

    // Generate mess box
    MessBoxScroll = 0;
    MessBoxGenerate();
}

void FOMapper::AddMessFormat( const char* message_text, ... )
{
    char    str[MAX_FOTEXT];
    va_list list;
    va_start( list, message_text );
    vsprintf( str, message_text, list );
    va_end( list );
    AddMess( str );
}

void FOMapper::MessBoxGenerate()
{
    MessBoxCurText = "";
    if( MessBox.empty() )
        return;

    Rect ir( IntWWork[0] + IntX, IntWWork[1] + IntY, IntWWork[2] + IntX, IntWWork[3] + IntY );
    int  max_lines = ir.H() / 10;
    if( ir.IsZero() )
        max_lines = 20;

    int cur_mess = (int)MessBox.size() - 1;
    for( int i = 0, j = 0; cur_mess >= 0; cur_mess-- )
    {
        MessBoxMessage& m = MessBox[cur_mess];
        // Scroll
        j++;
        if( j <= MessBoxScroll )
            continue;
        // Add to message box
        if( GameOpt.MsgboxInvert )
            MessBoxCurText += m.Mess;                      // Back
        else
            MessBoxCurText = m.Mess + MessBoxCurText;      // Front
        i++;
        if( i >= max_lines )
            break;
    }
}

void FOMapper::MessBoxDraw()
{
    if( !IntVisible )
        return;
    if( MessBoxCurText.empty() )
        return;

    uint flags = 0;
    if( !GameOpt.MsgboxInvert )
        flags |= FONT_FLAG_UPPER | FONT_FLAG_BOTTOM;

    SprMngr.DrawStr( Rect( IntWWork[0] + IntX, IntWWork[1] + IntY, IntWWork[2] + IntX, IntWWork[3] + IntY ), MessBoxCurText.c_str(), flags );
}

bool FOMapper::SaveLogFile()
{
    if( MessBox.empty() )
        return false;

    DateTime dt;
    Timer::GetCurrentDateTime( dt );
    char     log_path[MAX_FOPATH];
    Str::Format( log_path, DIR_SLASH_SD "mapper_messbox_%02d-%02d-%d_%02d-%02d-%02d.txt",
                 dt.Day, dt.Month, dt.Year, dt.Hour, dt.Minute, dt.Second );

    void* f = FileOpen( log_path, true );
    if( !f )
        return false;


    char   cur_mess[MAX_FOTEXT];
    string fmt_log;
    for( uint i = 0; i < MessBox.size(); ++i )
    {
        Str::Copy( cur_mess, MessBox[i].Mess.c_str() );
        Str::EraseWords( cur_mess, '|', ' ' );
        fmt_log += MessBox[i].Time + string( cur_mess );
    }

    FileWrite( f, fmt_log.c_str(), (uint)fmt_log.length() );
    FileClose( f );
    return true;
}
