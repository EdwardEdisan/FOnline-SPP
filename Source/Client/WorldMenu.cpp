#include "Core.h"
#include "Client.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "LocalSession.h"
#include "Log.h"
#include "Text.h"
#include "SoundManager.h"
#include "Thread.h"
#include "Window.h"
#include "FL/Fl.H"

namespace
{
    void Fill( int x, int y, int width, int height, uint color )
    {
        PointVec points { PrepPoint( x, y, color ), PrepPoint( x + width, y, color ),
                          PrepPoint( x + width, y + height, color ), PrepPoint( x, y + height, color ) };
        SprMngr.DrawPoints( points, DRAW_PRIMITIVE_TRIANGLEFAN );
    }

    void Label( int x, int y, int width, const std::string& text, uint color, int font = FONT_TYPE_DEFAULT )
    {
        SprMngr.DrawStr( Rect( x, y, x + width, y + 30 ), text.c_str(), FONT_FLAG_CENTERY | FONT_FLAG_NOBREAK, color, font );
    }
}

bool FOClient::WorldMenuFrame( bool live )
{
    using namespace LocalSession;
    static bool sandbox = false;
    static Sandbox::Rules draft, pending;
    static std::string seconds;
    bool openRules = false;
    static bool home = true, settings = false;
    static int choice = 1;
    static int selected = 0, offset = 0;
    static bool editing = false, confirming = false;
    static std::string name, active;
    const State before = state;
    if( !live ) Poll();
    static bool wasLive = false;
    if( wasLive && !liveEditor )
    {
        sandbox = false;
        wasLive = false;
        Keyb::Lost();
    }
    if( live && !wasLive )
    {
        wasLive = sandbox = true;
        pending = CurrentRules();
        seconds = std::to_string( pending.seconds );
    }
    if( !live && state == State::Playing )
    {
        if( before == State::Starting )
        {
            Keyb::Lost();
            SetCurMode( CURSOR_DEFAULT );
            ShowMainScreen( CLIENT_MAIN_SCREEN_LOGIN );
            if( WorldNeedsCache )
                InitNetReason = INIT_NET_REASON_CACHE;
            WriteLog( "Local world ready <%s>.\n", active.c_str() );
        }
        return false;
    }
    if( !live )
    {
        if( before == State::Playing || IsConnected )
            NetDisconnect();
        InitNetReason = INIT_NET_REASON_NONE;
    }
    const bool waiting = live && Applying();
    const auto selectId = [&]( const std::string& id ) {
        selected = 0;
        for( size_t i = 0; i < worlds.size(); ++i )
            if( worlds[i].id == id ) selected = (int)i;
    };
    if( state == State::Menu && before != State::Menu )
    {
        selectId( active );
        WriteLog( "Returned to world menu. %s\n", message.c_str() );
    }

    const bool canResume = !worlds.empty() && worlds.front().lastSave && worlds.front().problem.empty();
    if( !canResume && choice == 0 ) choice = 1;
    const int width = std::min( MODE_WIDTH - 40, 636 );
    const int rows = std::clamp( (MODE_HEIGHT - 280) / 42, 2, 8 );
    const int left = (MODE_WIDTH - width) / 2;
    const int top = (MODE_HEIGHT - rows * 42 - 230) / 2;
    const int list = top + 90, bottom = list + 42 * rows + 16;
    MainWindow->ReadMouse();
    const int mx = GameOpt.MouseX, my = GameOpt.MouseY;
    auto over = [&]( int x, int y, int w, int h ) {
        return MainWindow->Focused && mx >= x && mx < x + w && my >= y && my < y + h;
    };
    bool click = false, enter = false, back = false, create = false, removeWorld = false, accept = false;
    for( size_t i = 0; !waiting && MainWindow->Focused && i + 2 < MainWindow->MouseEvents.size(); i += 3 )
    {
        const auto& events = MainWindow->MouseEvents;
        if( events[i] == FL_PUSH && events[i + 1] == FL_LEFT_MOUSE ) click = true;
        if( !home && !sandbox && events[i] == FL_MOUSEWHEEL && !editing && !confirming ) selected += events[i + 2];
    }
    MainWindow->MouseEvents.clear();
    for( size_t i = 0; !waiting && MainWindow->Focused && i + 1 < MainWindow->KeyboardEvents.size(); i += 2 )
    {
        if( MainWindow->KeyboardEvents[i] != FL_KEYDOWN ) continue;
        const uint8 key = Keyb::MapKey( MainWindow->KeyboardEvents[i + 1] );
        if( key == DIK_ESCAPE ) back = true;
        else if( sandbox )
        {
            if( key == DIK_RETURN ) enter = true;
            else if( key == DIK_SPACE ) pending.turnBased = !pending.turnBased;
            else if( key == DIK_BACK && !seconds.empty() ) seconds.pop_back();
            else
            {
                const std::string digit = MainWindow->KeyboardEventsText[i / 2].c_str();
                if( digit.size() == 1 && digit[0] >= '0' && digit[0] <= '9' && seconds.size() < 10 )
                    seconds = seconds == "0" ? digit : seconds + digit;
            }
        }
        else if( key == DIK_F2 && !home && !confirming ) openRules = true;
        else if( home && key == DIK_UP ) choice = std::max( canResume ? 0 : 1, choice - 1 );
        else if( home && key == DIK_DOWN ) choice = std::min( 5, choice + 1 );
        else if( confirming ) accept |= key == DIK_Y;
        else if( key == DIK_DELETE && !editing ) removeWorld = true;
        else if( key == DIK_RETURN || key == DIK_NUMPADENTER ) enter = true;
        else if( editing )
            Keyb::GetChar( key, MainWindow->KeyboardEventsText[i / 2].c_str(), name, nullptr, 64, KIF_NO_SPEC_SYMBOLS );
        else if( key == DIK_UP ) --selected;
        else if( key == DIK_DOWN ) ++selected;
        else if( key == DIK_N ) create = true;
    }
    MainWindow->KeyboardEvents.clear();
    MainWindow->KeyboardEventsText.clear();
    selected = std::clamp( selected, 0, std::max( 0, (int)worlds.size() - 1 ) );
    offset = std::clamp( offset, std::max( 0, selected - rows + 1 ), selected );

    if( !SprMngr.BeginScene( 0xFF101815 ) ) return true;
    const uint green = 0xFFA8E0AC, gold = 0xFFE5BF75, faint = 0xFF8BA89A;
    Fill( left, top, width, 2, gold );
    Label( left, top + 14, width, sandbox ? "SANDBOX SETTINGS" : home ? "FONLINE" : "FONLINE   /   LOCAL WORLDS", gold, FONT_TYPE_BIG );
    auto button = [&]( int x, int w, const char* title ) {
        bool hover = over( x, bottom, w, 38 );
        Fill( x, bottom, w, 38, hover ? 0xFF47664E : 0xFF293F34 );
        Label( x + 14, bottom + 4, w - 20, title, hover ? gold : green, FONT_TYPE_FAT );
        return click && hover;
    };
    const int right = left + width - 134;
    if( sandbox )
    {
        Label( left, list, 140, "COMBAT", gold );
        const int x = left + 130;
        Label( x, list, 210, Sandbox::modeLabel, green );
        Label( x, list + 42, 210, Sandbox::limitLabel, green );
        Fill( right - 40, list, 174, 34, 0xFF304A39 );
        if( click && over( right - 40, list, 174, 34 ) ) pending.turnBased = !pending.turnBased;
        Label( right - 30, list, 160, pending.turnBased ? "Turn-based" : "Real-time", gold );
        Fill( right - 40, list + 42, 174, 34, 0xFF26392E );
        Label( right - 30, list + 42, 160, seconds + "_ sec", green );
        Label( left, list + 78, width, "Type seconds. 0 = unlimited. Solo turns are always unlimited.", faint );
        if( live && bottom - list >= 150 )
        {
            const auto current = CurrentRules();
            std::string saved = current.turnBased ? "Turn-based" : "Real-time";
            saved += current.seconds ? " / " + std::to_string( current.seconds ) + " sec" : " / unlimited";
            Label( left, list + 117, width, "Saved: " + saved, faint );
        }
        if( button( left, 116, live ? "Back" : "Cancel" ) || back )
        {
            sandbox = false;
            if( live ) liveEditor = false;
            message.clear();
        }
        else if( button( left + 125, 151, "Defaults" ) )
        {
            pending = {};
            seconds = "0";
            message.clear();
        }
        else if( button( right, 134, "Apply" ) || enter )
        {
            if( !Sandbox::ParseSeconds( seconds, pending.seconds ) )
                message = "Enter 0 to 4294967 seconds.";
            else if( live ) RequestRules( pending );
            else if( editing || SaveRules( worlds[selected], pending ) )
            {
                draft = pending;
                sandbox = false;
                message.clear();
            }
        }
    }
    else if( home && settings )
    {
        auto volume = [&]( int y, const char* title, int value ) {
            Label( left, y, width - 220, title, green );
            Label( right - 45, y, 70, std::to_string( value ) + "%", gold );
            for( int direction : { -1, 1 } )
            {
                int x = direction < 0 ? right - 110 : right + 62;
                bool hover = over( x, y, 55, 32 );
                Fill( x, y, 55, 32, hover ? 0xFF47664E : 0xFF293F34 );
                Label( x + 20, y, 32, direction < 0 ? "-" : "+", green );
                if( hover && click ) value = std::clamp( value + direction * 5, 0, 100 );
            }
            return value;
        };
        int sound = volume( list, "Sound effects", SndMngr.GetSoundVolume() );
        int music = volume( list + 46, "Music", SndMngr.GetMusicVolume() );
        if( sound != SndMngr.GetSoundVolume() ) SndMngr.SetSoundVolume( sound );
        if( music != SndMngr.GetMusicVolume() ) SndMngr.SetMusicVolume( music );
        if( button( left, 126, "Back" ) || back ) settings = false;
    }
    else if( home )
    {
        const char* labels[] = { "Continue", "New Game", "Load Game", "Multiplayer", "Settings", "Exit" };
        int action = create ? 1 : enter ? choice : -1;
        const int spacing = std::min( 48, (bottom + 38 - list) / 6 );
        for( int i = 0; i < 6; ++i )
        {
            const int y = list + i * spacing;
            const bool available = (i != 0 || canResume) && i != 3;
            const bool hover = over( left, y, width, spacing - 3 );
            Fill( left, y, width, spacing - 3, hover || choice == i ? 0xFF304A39 : 0xFF192720 );
            Label( left + 14, y, 190, labels[i], available ? green : faint, FONT_TYPE_FAT );
            if( i == 0 && canResume ) Label( left + 204, y, width - 215, worlds.front().name, gold );
            if( i == 3 ) Label( left + 204, y, width - 215, "Coming later", faint );
            if( click && hover && available ) action = i;
        }
        if( action == 0 && canResume )
        {
            selected = offset = 0;
            active = worlds.front().id;
            home = false;
            Start( worlds.front() );
        }
        if( action == 1 || action == 2 )
        {
            home = false;
            editing = action == 1;
            draft = {};
            name.clear();
            message.clear();
        }
        if( action == 4 ) settings = true;
        if( action == 5 ) GameOpt.Quit = true;
    }
    else if( state == State::Starting )
    {
        if( button( left, 126, "Cancel" ) || back ) Stop();
    }
    else if( state == State::Menu && confirming )
    {
        Label( left, list, width, "Delete world and all its characters?", gold );
        Label( left, list + 33, width, worlds[selected].name, green );
        Label( left, list + 65, width, worlds[selected].id, faint );
        if( button( left, 126, "Cancel" ) || back )
            confirming = false;
        else if( button( right, 134, "Delete (Y)" ) || accept )
        {
            confirming = false;
            Archive( worlds[selected] );
            Refresh();
            selected = offset = 0;
        }
    }
    else if( state == State::Menu && editing )
    {
        Label( left, list, width, "New world name", faint );
        Fill( left, list + 38, width, 42, 0xFF26392E );
        Label( left + 12, list + 44, width - 24, name + "_", green );
        if( button( left + 138, 156, "Sandbox" ) ) openRules = true;
        if( button( left, 126, "Cancel" ) || back )
        {
            editing = false;
            openRules = false;
            message.clear();
        }
        else if( button( right, 134, "Create" ) || enter )
        {
            if( name.find_first_not_of( " " ) == std::string::npos )
                message = "Enter a world name.";
            else
            {
                const auto id = Create( name, draft );
                if( !id.empty() )
                {
                    message.clear();
                    Refresh();
                    selectId( id );
                    editing = false;
                }
            }
        }
    }
    else if( state == State::Menu )
    {
        if( !worlds.empty() && !worlds[selected].id.empty() && over( right - 55, top + 13, 189, 33 ) && click )
            openRules = true;
        if( !worlds.empty() && !worlds[selected].id.empty() )
        {
            Fill( right - 55, top + 13, 189, 33, 0xFF304A39 );
            Label( right - 43, top + 14, 174, "Sandbox  [F2]", gold );
        }
        Label( left + 12, list - 33, 240, "WORLD", faint );
        Label( left + width - 180, list - 33, 175, "LAST SAVED", faint );
        if( worlds.empty() )
            Label( left + 12, list + 12, width - 24, "Create your first world to begin.", green );
        for( int i = offset; i < (int)worlds.size() && i < offset + rows; ++i )
        {
            const int y = list + (i - offset) * 42;
            const bool hover = over( left, y, width, 40 );
            if( click && hover ) { selected = i; message.clear(); }
            Fill( left, y, width, 40, selected == i ? 0xFF304A39 : hover ? 0xFF283E32 : 0xFF192720 );
            if( selected == i ) Fill( left, y, 3, 40, gold );
            Label( left + 12, y + 5, width - 205, worlds[i].name, green );
            Label( left + width - 180, y + 5, 175, worlds[i].saved, faint );
        }
        if( button( left, 152, "New world" ) || create )
        {
            editing = true;
            draft = {};
            name.clear();
            message.clear();
        }
        if( button( left + 164, 96, "Back" ) || back )
        {
            home = true;
            choice = canResume ? 0 : 1;
            message.clear();
        }
        if( !home && !worlds.empty() && !worlds[selected].id.empty() && !editing &&
            (button( right - 118, 108, "Delete" ) || removeWorld) )
        {
            confirming = true;
            message.clear();
        }
        if( !home && !editing && !confirming && !worlds.empty() && (button( right, 134, "Play" ) || enter) )
        {
            active = worlds[selected].id;
            Start( worlds[selected] );
        }
    }
    if( openRules && !back && !enter && !home && !confirming && state == State::Menu &&
        (editing || (!worlds.empty() && !worlds[selected].id.empty() && ReadRules( worlds[selected], draft ))) )
    {
        pending = draft;
        seconds = std::to_string( pending.seconds );
        sandbox = true;
        message.clear();
    }
    std::string hint = message;
    if( live && hint.empty() ) hint = "Mode changes after combat. Current turn stays unchanged.";
    if( sandbox && hint.empty() ) hint = "Turn limits apply to multiplayer only.";
    if( home && hint.empty() ) hint = settings ? "Audio changes apply to this session." : "Up / Down   Select      Enter   Open";
    if( confirming ) hint = "Moves the whole folder to .deleted- in Server/Worlds.";
    if( hint.empty() && !editing && !worlds.empty() )
        hint = worlds[selected].problem.empty() ? "Up / Down   Select      Enter   Play      N   New world" : worlds[selected].problem;
    Label( left, bottom + 50, width, hint, gold );
    if( MainWindow->Focused )
    {
        Fill( mx - 5, my, 11, 2, gold );
        Fill( mx, my - 5, 2, 11, gold );
    }
    SprMngr.Flush();
    SprMngr.EndScene();
    Thread::Sleep( 12 );
    return true;
}
