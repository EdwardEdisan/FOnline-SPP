#include "Core.h"
#include "Client.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "Controls.h"
#include "LocalSession.h"
#include "SessionAccess.h"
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
    static std::vector<Slot> slots;
    enum class SlotAction { BrowseList, Restore, Replace, DeleteSlot, Name };
    static SlotAction actionSlot = SlotAction::BrowseList;
    static std::string title;
    static int slotIndex = 0;
    bool overwrite = false;
    static Sandbox::Rules draft, pending;
    static std::string seconds;
    static Sandbox::Autosave draftAuto;
    static std::string fields[3];
    static bool autoPage = false, transitions = true;
    static int field = 0;
    auto setAuto = [&]( const Sandbox::Autosave& policy ) {
        fields[0] = std::to_string( policy.interval );
        fields[1] = std::to_string( policy.autoKeep );
        fields[2] = std::to_string( policy.quickKeep );
        transitions = policy.transitions != 0;
        field = 0;
    };
    bool openRules = false;
    static bool home = true, settings = false;
    static bool controls = false, capture = false, resetting = false;
    static int binding = 0, firstBinding = 0;
    static uint8 pendingKey = 0;
    static std::string feedback;
    static std::vector<Controls::Action> actions;
    static bool joining = false, portFocus = false;
    static std::string host, number, lanGuest;
    static bool hosting = false, review = false;
    static int hostWorld = 0;
    bool openHost = false;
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
        slots.clear();
        actionSlot = SlotAction::BrowseList;
        wasLive = false;
        Keyb::Lost();
    }
    if( live && !confirmEnd && !wasLive )
    {
        wasLive = sandbox = true;
        if( !quickLoad.empty() )
        {
            slots = { { quickLoad, quickLoad, "Quick", "", 0 } };
            quickLoad.clear();
            slotIndex = 0;
            actionSlot = SlotAction::Restore;
        }
        autoPage = false;
        setAuto( CurrentAutosave() );
        pending = CurrentRules();
        seconds = std::to_string( pending.seconds );
    }
    if( !live && state == State::Playing )
    {
        if( !quickNotice.empty() )
        {
            AddMess( MSGBOX_GAME, quickNotice.c_str() );
            quickNotice.clear();
        }
        if( before == State::Starting )
        {
            Keyb::Lost();
            SetCurMode( CURSOR_DEFAULT );
            ShowMainScreen( CLIENT_MAIN_SCREEN_LOGIN );
            const bool reload = TakeReconnect();
            if( WorldNeedsCache )
                InitNetReason = INIT_NET_REASON_CACHE;
            else if( reload )
                LogTryConnect();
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
    bool loadSlots = false, nameSlot = false;
    const bool naming = actionSlot == SlotAction::Name;
    const bool reviewing = actionSlot != SlotAction::BrowseList && !naming;
    const bool browsing = !slots.empty() && !reviewing;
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

    const auto resume = std::find_if( worlds.begin(), worlds.end(), []( const World& world ) {
        return world.lastSave && world.problem.empty();
    } );
    const bool canResume = resume != worlds.end();
    if( !canResume && choice == 0 ) choice = 1;
    const int width = std::min( MODE_WIDTH - 40, 636 );
    const int rows = std::clamp( (MODE_HEIGHT - 280) / 42, 2, 8 );
    const int left = (MODE_WIDTH - width) / 2;
    const int top = (MODE_HEIGHT - rows * 42 - 230) / 2;
    const int list = top + 90, bottom = list + 42 * rows + 16;
    const int visible = std::max( 2, (bottom - list) / 36 );
    auto moveBinding = [&]( int delta ) {
        if( capture || resetting || pendingKey ) return;
        binding = std::clamp( binding + delta, 0, (int)actions.size() - 1 );
        feedback.clear();
    };
    auto commit = [&]( uint8 key ) {
        auto value = resetting ? Controls::Defaults() : Controls::Current();
        const auto& action = actions[binding];
        if( !resetting )
        {
            auto& row = value[action.layer];
            const auto old = Controls::Physical( value, action.layer, action.code );
            std::swap( row[old], row[key] );
        }
        feedback = Controls::Save( value ) ? (resetting ? "Defaults restored" : "Saved") : "Cannot save Client/Controls.cfg";
        resetting = capture = false;
        pendingKey = 0;
    };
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
        if( controls && events[i] == FL_MOUSEWHEEL ) moveBinding( events[i + 2] );
        else if( browsing && events[i] == FL_MOUSEWHEEL )
            slotIndex = std::clamp( slotIndex + events[i + 2], 0, (int)slots.size() - 1 );
        else if( slots.empty() && !home && !sandbox && events[i] == FL_MOUSEWHEEL && !editing && !confirming ) selected += events[i + 2];
    }
    MainWindow->MouseEvents.clear();
    for( size_t i = 0; !waiting && MainWindow->Focused && i + 1 < MainWindow->KeyboardEvents.size(); i += 2 )
    {
        if( MainWindow->KeyboardEvents[i] != FL_KEYDOWN ) continue;
        const uint8 key = Keyb::MapKey( MainWindow->KeyboardEvents[i + 1] );
        if( controls )
        {
            const bool confirm = key == DIK_RETURN || key == DIK_NUMPADENTER;
            if( key == DIK_ESCAPE )
            {
                if( !capture && !pendingKey && !resetting ) controls = false;
                pendingKey = 0;
                capture = resetting = false;
                feedback.clear();
            }
            else if( pendingKey || resetting )
            {
                if( confirm ) commit( pendingKey );
            }
            else if( capture )
            {
                const auto& action = actions[binding];
                if( !Controls::Allowed( action.layer, key ) )
                    feedback = "Reserved key. Choose another or press Esc.";
                else
                {
                    const auto target = Controls::Current()[action.layer][key];
                    auto other = std::find_if( actions.begin(), actions.end(), [&]( const Controls::Action& a ) {
                        return a.layer == action.layer && a.code == target;
                    } );
                    if( other == actions.end() || target == action.code ) commit( key );
                    else
                    {
                        pendingKey = key;
                        capture = false;
                        feedback = "Swap with " + other->title + "?  Enter / Esc";
                    }
                }
            }
            else if( confirm ) { capture = true; feedback.clear(); }
            else if( key == DIK_DELETE ) resetting = true;
            else if( key == DIK_UP || key == DIK_DOWN ) moveBinding( key == DIK_UP ? -1 : 1 );
            else if( key == DIK_PRIOR || key == DIK_NEXT ) moveBinding( key == DIK_PRIOR ? -visible : visible );
            continue;
        }
        if( key == DIK_ESCAPE ) back = true;
        else if( settings && home )
        {
            if( key == DIK_RETURN || key == DIK_NUMPADENTER || key == DIK_K ) enter = true;
        }
        else if( naming )
        {
            if( key == DIK_RETURN || key == DIK_NUMPADENTER ) enter = true;
            else Keyb::GetChar( key, MainWindow->KeyboardEventsText[i / 2].c_str(), title, nullptr, 32, KIF_NO_SPEC_SYMBOLS );
        }
        else if( !slots.empty() )
        {
            if( key == DIK_RETURN || key == DIK_NUMPADENTER ) enter = true;
            if( reviewing && key == DIK_Y ) accept = true;
            if( browsing && key == DIK_DELETE ) removeWorld = true;
            if( browsing && key == DIK_O ) overwrite = true;
            if( browsing && key == DIK_UP && slotIndex > 0 ) --slotIndex;
            if( browsing && key == DIK_DOWN && slotIndex + 1 < (int)slots.size() ) ++slotIndex;
        }
        else if( live && sandbox && key == DIK_S ) nameSlot = true;
        else if( key == DIK_L && ((live && sandbox) || (!home && !editing && !sandbox && !confirming && !hosting && !joining)) ) loadSlots = true;
        else if( confirmEnd ) accept |= key == DIK_Y;
        else if( hosting )
        {
            if( key == DIK_RETURN || key == DIK_NUMPADENTER ) enter = true;
            else if( !review )
            {
                if( key == DIK_UP ) --hostWorld;
                else if( key == DIK_DOWN ) ++hostWorld;
                else if( key == DIK_BACK && !lanGuest.empty() ) lanGuest.pop_back();
                else
                {
                    const std::string input = MainWindow->KeyboardEventsText[i / 2].c_str();
                    if( input.size() == 1 && input[0] > ' ' && lanGuest.size() < 16 ) lanGuest += input;
                }
                message.clear();
            }
        }
        else if( joining )
        {
            if( key == DIK_F2 ) openHost = true;
            else if( key == DIK_TAB || key == DIK_UP || key == DIK_DOWN ) portFocus = !portFocus;
            else if( key == DIK_RETURN || key == DIK_NUMPADENTER ) enter = true;
            else
            {
                auto& field = portFocus ? number : host;
                if( key == DIK_BACK )
                {
                    if( !field.empty() ) field.pop_back();
                }
                else
                {
                    const std::string input = MainWindow->KeyboardEventsText[i / 2].c_str();
                    if( input.size() == 1 && input[0] > ' ' && field.size() < (portFocus ? 6u : 129u) )
                        field += input;
                }
                message.clear();
            }
        }
        else if( sandbox )
        {
            if( key == DIK_RETURN ) enter = true;
            else if( key == DIK_TAB ) { autoPage = !autoPage; message.clear(); }
            else if( autoPage )
            {
                if( key == DIK_UP ) field = (field + 3) % 4;
                else if( key == DIK_DOWN ) field = (field + 1) % 4;
                else if( key == DIK_SPACE && field == 3 ) transitions = !transitions;
                else if( field < 3 )
                {
                    auto& value = fields[field];
                    const std::string digit = MainWindow->KeyboardEventsText[i / 2].c_str();
                    if( key == DIK_BACK && !value.empty() ) value.pop_back();
                    else if( digit.size() == 1 && digit[0] >= '0' && digit[0] <= '9' && value.size() < 6 )
                        value = value == "0" ? digit : value + digit;
                }
            }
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
    Label( left, top + 14, width, naming ? "SAVE WORLD" : !slots.empty() ? "WORLD SAVES" : confirmEnd ? "END HOSTED SESSION?" : hosting ? "MULTIPLAYER   /   HOST WORLD" : joining ? "MULTIPLAYER   /   JOIN SERVER" : sandbox ? "SANDBOX SETTINGS" : home ? "FONLINE" : "FONLINE   /   LOCAL WORLDS", gold, FONT_TYPE_BIG );
    auto button = [&]( int x, int w, const char* title ) {
        bool hover = over( x, bottom, w, 38 );
        Fill( x, bottom, w, 38, hover ? 0xFF47664E : 0xFF293F34 );
        Label( x + 14, bottom + 4, w - 20, title, hover ? gold : green, FONT_TYPE_FAT );
        return click && hover;
    };
    const int right = left + width - 134;
    if( confirmEnd )
    {
        Label( left, list, width, "Everyone will be disconnected in 5 seconds.", green );
        Label( left, list + 36, width, "The server will save this world before closing.", green );
        if( button( left, 146, "Stay" ) || back )
        {
            confirmEnd = false;
            Keyb::Lost();
        }
        else if( button( right - 42, 176, "End session" ) || accept )
        {
            Keyb::Lost();
            Stop();
        }
    }
    else if( naming )
    {
        Label( left, list, width, "Save name (optional)", gold );
        Fill( left, list + 42, width, 38, 0xFF26392E );
        Label( left + 12, list + 45, width - 24, title + "_", green );
        if( button( left, 120, "Back" ) || back ) actionSlot = SlotAction::BrowseList;
        else if( button( right, 134, "Save" ) || enter )
        {
            RequestWorldSave( false, title );
            actionSlot = SlotAction::BrowseList;
        }
    }
    else if( reviewing )
    {
        const auto& slot = slots[slotIndex];
        const bool restore = actionSlot == SlotAction::Restore;
        const bool replace = actionSlot == SlotAction::Replace;
        Label( left, list, width, slot.title, gold );
        Label( left, list + 38, width, restore ? "Restore this world and all characters?" :
               replace ? "Replace this save with the current world?" : "Move this save to the archive?", green );
        Label( left, list + 76, width, restore ? "The current world will be archived." : "The previous slot will remain in slot-archive.", faint );
        if( button( left, 120, "Back" ) || back ) actionSlot = SlotAction::BrowseList;
        else if( button( right, 134, "Confirm (Y)" ) || accept )
        {
            if( restore )
            {
                if( live ) { if( RequestLoad( slot.id ) ) sandbox = false; }
                else { active = worlds[selected].id; LoadFromMenu( worlds[selected], slot.id ); }
            }
            else if( replace ) RequestWorldSave( false, slot.title, slot.id );
            else RequestDelete( slot.id );
            slots.clear();
            actionSlot = SlotAction::BrowseList;
        }
    }
    else if( browsing )
    {
        static int first = 0;
        first = std::clamp( first, std::max( 0, slotIndex - rows + 1 ), slotIndex );
        for( int i = first; i < (int)slots.size() && i < first + rows; ++i )
        {
            const int y = list + (i - first) * 42;
            if( click && over( left, y, width, 40 ) ) slotIndex = i;
            Fill( left, y, width, 40, i == slotIndex ? 0xFF304A39 : 0xFF192720 );
            Label( left + 10, y + 5, 83, slots[i].type, gold );
            Label( left + 96, y + 5, width - 292, slots[i].title, green );
            Label( left + width - 192, y + 5, 190, slots[i].date, faint );
        }
        const bool manual = live && slots[slotIndex].type == "Manual";
        if( button( left, 92, "Back" ) || back ) slots.clear();
        else if( button( right - 106, 46, "<" ) ) slotIndex = std::max( 0, slotIndex - 1 );
        else if( button( right - 54, 46, ">" ) ) slotIndex = std::min( (int)slots.size() - 1, slotIndex + 1 );
        else if( manual && (button( left + 100, 132, "Overwrite" ) || overwrite) ) actionSlot = SlotAction::Replace;
        else if( manual && (button( left + 240, 104, "Delete" ) || removeWorld) ) actionSlot = SlotAction::DeleteSlot;
        else if( button( right, 134, "Load" ) || enter ) actionSlot = SlotAction::Restore;
    }
    else if( sandbox )
    {
        const bool switchPage = over( right - 80, top + 12, 214, 38 );
        Fill( right - 80, top + 12, 214, 38, switchPage ? 0xFF47664E : 0xFF293F34 );
        Label( right - 68, top + 16, 198, autoPage ? "Combat   [Tab]" : "Autosave   [Tab]", gold );
        if( click && switchPage ) { autoPage = !autoPage; message.clear(); }
        if( autoPage )
        {
            const char* titles[] = { "Interval in seconds (0 = off)", "Autosaves to keep (0 = all)",
                                     "Quicksaves to keep (0 = all)", "Save on location change" };
            const int stride = std::min( 42, (bottom - list) / 4 );
            for( int i = 0; i < 4; ++i )
            {
                const int y = list + i * stride;
                if( click && over( left, y, width, stride ) )
                {
                    field = i;
                    if( i == 3 ) transitions = !transitions;
                }
                Label( left, y, width - 182, titles[i], field == i ? gold : green );
                Fill( right - 40, y, 174, stride - 3, field == i ? 0xFF47664E : 0xFF26392E );
                Label( right - 30, y, 160, i == 3 ? std::string( transitions ? "On" : "Off" ) :
                       fields[i] + (field == i ? "_" : ""), green );
            }
        }
        else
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
        }
        if( button( left, 116, live ? "Back" : "Cancel" ) || back )
        {
            sandbox = false;
            if( live ) liveEditor = false;
            message.clear();
        }
        else if( button( left + 125, 151, "Defaults" ) )
        {
            if( autoPage ) setAuto( {} );
            else { pending = {}; seconds = "0"; }
            message.clear();
        }
        else if( live && (button( left + 284, 80, "Save" ) || nameSlot) )
        {
            title.clear();
            message.clear();
            actionSlot = SlotAction::Name;
        }
        else if( live && (button( left + 372, 90, "Load" ) || loadSlots) )
        {
            slotIndex = 0;
            slots = Browse();
        }
        else if( button( right, 134, "Apply" ) || enter )
        {
            if( autoPage )
            {
                Sandbox::Autosave value;
                value.transitions = transitions;
                if( !Sandbox::ParseSeconds( fields[0], value.interval ) || value.interval > 86400 )
                    message = "Enter an interval from 0 to 86400 seconds.";
                else if( !Sandbox::ParseSeconds( fields[1], value.autoKeep ) ||
                         !Sandbox::ParseSeconds( fields[2], value.quickKeep ) || !value.Valid() )
                    message = "Enter slot limits from 0 to 100.";
                else if( live ) RequestAutosave( value );
                else if( editing || SaveRules( worlds[selected], draft, &value ) )
                {
                    draftAuto = value;
                    sandbox = false;
                    message.clear();
                }
            }
            else if( !Sandbox::ParseSeconds( seconds, pending.seconds ) )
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
    else if( hosting )
    {
        const int last = (int)worlds.size() - 1;
        hostWorld = std::clamp( hostWorld, 0, std::max( last, 0 ) );
        if( !review && click )
        {
            if( over( left, list, 44, 38 ) && hostWorld > 0 ) --hostWorld;
            if( over( left + width - 44, list, 44, 38 ) && hostWorld < last ) ++hostWorld;
        }
        Fill( left, list, width, 38, 0xFF192720 );
        if( !review && hostWorld > 0 ) Label( left + 14, list + 4, 30, "<", gold );
        if( !review && hostWorld < last ) Label( left + width - 30, list + 4, 30, ">", gold );
        Label( left + 48, list + 4, width - 96, last < 0 ? "Create a world first" : worlds[hostWorld].name, green );
        Fill( left, list + 44, width, 38, 0xFF304A39 );
        Label( left + 12, list + 48, width - 24, "Guest IPv4: " + lanGuest + (review ? "" : "_") +
            "      LAN port: " + std::to_string( port ), green );
        if( button( left, 116, "Back" ) || back )
        {
            if( review ) review = false;
            else { hosting = false; joining = true; }
            message.clear();
        }
        else if( button( right, 134, review ? "Host" : "Review" ) || enter )
        {
            if( last < 0 || worlds[hostWorld].id.empty() ) message = "Choose a named world.";
            else if( !worlds[hostWorld].problem.empty() ) message = worlds[hostWorld].problem;
            else if( !SessionAccess::ParseGuest( lanGuest ) ) message = "Enter the guest's private LAN IPv4 address.";
            else if( !review ) { review = true; message.clear(); }
            else
            {
                active = worlds[hostWorld].id;
                Start( worlds[hostWorld], lanGuest );
                if( state == State::Starting )
                {
                    hosting = review = home = false;
                    lanGuest.clear();
                }
            }
        }
    }
    else if( joining )
    {
        auto field = [&]( int y, bool isPort, const char* title, const std::string& value ) {
            if( click && over( left, y, width, 38 ) ) portFocus = isPort;
            const bool focus = portFocus == isPort;
            Fill( left, y, width, 38, focus ? 0xFF304A39 : 0xFF192720 );
            Label( left + 12, y + 4, 118, title, focus ? gold : faint );
            const size_t count = (width - 165) / 12;
            const auto tail = value.size() > count ? value.substr( value.size() - count ) : value;
            Label( left + 132, y + 4, width - 145, tail + (focus ? "_" : ""), green );
        };
        field( list, false, "Host or IPv4", host );
        field( list + 46, true, "Port", number );
        if( button( left, 116, "Back" ) || back )
        {
            joining = false;
            message.clear();
        }
        else if( button( left + 125, 156, "Host World" ) || openHost )
        {
            joining = false;
            hosting = true;
            hostWorld = 0;
            lanGuest.clear();
            message.clear();
        }
        else if( button( right, 134, "Join" ) || enter ) Join( host, number );
    }
    else if( home && settings && controls )
    {
        const auto& layout = Controls::Current();
        const bool modal = pendingKey || resetting || capture;
        firstBinding = std::clamp( firstBinding, std::max( 0, binding - visible + 1 ), binding );
        Label( left, list - 36, width - 245, "CONTROLS     " + std::to_string( binding + 1 ) + " / " + std::to_string( actions.size() ), gold );
        Label( left + width - 240, list - 36, 114, "Default", faint );
        Label( left + width - 122, list - 36, 120, "Assigned", green );
        for( int row = 0; row < visible && firstBinding + row < (int)actions.size(); ++row )
        {
            const int i = firstBinding + row, y = list + row * 36;
            const bool hover = !modal && over( left, y, width, 33 );
            const auto& a = actions[i];
            const auto key = Controls::Physical( layout, a.layer, a.code );
            Fill( left, y, width, 33, binding == i ? 0xFF365943 : hover ? 0xFF293F34 : 0xFF192720 );
            Label( left + 12, y, width - 260, a.title, binding == i ? gold : green );
            Label( left + width - 240, y, 114, Controls::Name( a.layer, a.code ), faint );
            Label( left + width - 122, y, 120, capture && binding == i ? "..." :
                Controls::Name( a.layer, pendingKey && binding == i ? pendingKey : key ), key != a.code || binding == i ? gold : green );
            if( hover && click ) { binding = i; capture = true; feedback.clear(); }
        }
        if( button( left, 108, modal ? "Cancel" : "Back" ) )
        {
            if( !modal ) controls = false;
            capture = resetting = false;
            pendingKey = 0;
            feedback.clear();
        }
        else if( pendingKey || resetting )
        {
            if( button( right, 134, resetting ? "Restore" : "Swap" ) ) commit( pendingKey );
        }
        else if( !capture )
        {
            if( button( left + 120, 76, "Prev" ) ) moveBinding( -visible );
            if( button( left + 206, 76, "Next" ) ) moveBinding( visible );
            if( button( right, 134, "Defaults" ) ) resetting = true;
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
        auto pauseOption = [&]( int y, const char* label, bool value, bool inventory ) {
            Label( left, y, width - 140, label, green );
            const bool hover = over( right, y, 134, 32 );
            Fill( right, y, 134, 32, hover ? 0xFF47664E : 0xFF293F34 );
            Label( right + 14, y, 110, value ? "On" : "Off", gold );
            if( click && hover ) TogglePauseOption( inventory );
        };
        pauseOption( list + 88, "Pause in inventory", pauseInventory, true );
        pauseOption( list + 124, "Pause when unfocused", pauseFocus, false );
        if( sound != SndMngr.GetSoundVolume() ) SndMngr.SetSoundVolume( sound );
        if( music != SndMngr.GetMusicVolume() ) SndMngr.SetMusicVolume( music );
        if( button( left, 126, "Back" ) || back ) settings = false;
        else if( button( right - 40, 174, "Controls  [K]" ) || enter )
        {
            actions = Controls::Actions();
            Controls::Current();
            feedback = Controls::invalid ? "Invalid Controls.cfg. Using defaults." : "";
            binding = firstBinding = pendingKey = 0;
            capture = resetting = false;
            controls = true;
        }
    }
    else if( home )
    {
        const char* labels[] = { "Continue", "New Game", "Load Game", "Multiplayer", "Settings", "Exit" };
        int action = create ? 1 : enter ? choice : -1;
        const int spacing = std::min( 48, (bottom + 38 - list) / 6 );
        for( int i = 0; i < 6; ++i )
        {
            const int y = list + i * spacing;
            const bool available = i != 0 || canResume;
            const bool hover = over( left, y, width, spacing - 3 );
            Fill( left, y, width, spacing - 3, hover || choice == i ? 0xFF304A39 : 0xFF192720 );
            Label( left + 14, y, 190, labels[i], available ? green : faint, FONT_TYPE_FAT );
            if( i == 0 && canResume ) Label( left + 204, y, width - 215, resume->name, gold );
            if( i == 3 ) Label( left + 204, y, width - 215, "Join Server / Host World", faint );
            if( click && hover && available ) action = i;
        }
        if( action == 0 && canResume )
        {
            selected = static_cast<int>( resume - worlds.begin() );
            offset = 0;
            active = resume->id;
            home = false;
            Start( *resume );
        }
        if( action == 1 || action == 2 )
        {
            home = false;
            editing = action == 1;
            draft = {};
            draftAuto = {};
            name.clear();
            message.clear();
        }
        if( action == 3 )
        {
            joining = true;
            portFocus = false;
            if( number.empty() ) number = "4000";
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
                const auto id = Create( name, draft, draftAuto );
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
        if( button( left, 145, "New world" ) || create )
        {
            editing = true;
            draft = {};
            draftAuto = {};
            name.clear();
            message.clear();
        }
        if( button( left + 150, 90, "Back" ) || back )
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
        if( !home && !editing && !confirming && !worlds.empty() && !worlds[selected].id.empty() &&
            (button( left + 245, 92, "Slots" ) || loadSlots) )
        {
            slotIndex = 0;
            slots = Browse( &worlds[selected] );
        }
        else if( !home && !editing && !confirming && !worlds.empty() && (button( right, 134, "Play" ) || enter) )
        {
            active = worlds[selected].id;
            Start( worlds[selected] );
        }
    }
    if( openRules && !back && !enter && !home && !confirming && state == State::Menu &&
        (editing || (!worlds.empty() && !worlds[selected].id.empty() && ReadRules( worlds[selected], draft, &draftAuto ))) )
    {
        autoPage = false;
        setAuto( draftAuto );
        pending = draft;
        seconds = std::to_string( pending.seconds );
        sandbox = true;
        message.clear();
    }
    std::string hint = message;
    if( confirmEnd ) hint = "Esc   Stay      Y   End session";
    if( naming ) hint = "Leave blank for an automatic name.";
    if( !slots.empty() ) hint = reviewing ? "Y   Confirm      Esc   Back" :
        std::to_string( slotIndex + 1 ) + " / " + std::to_string( slots.size() ) + "    Up / Down   Select     Enter   Review";
    if( sandbox && autoPage && hint.empty() ) hint = "Up / Down   Select     Space   Toggle     Apply saves this page";
    if( live && hint.empty() ) hint = "S   Save     L   Load     In game: " + Controls::Shortcut( DIK_F5 ) + " / " + Controls::Shortcut( DIK_F9 );
    if( sandbox && hint.empty() ) hint = "Turn limits apply to multiplayer only.";
    if( hosting && hint.empty() ) hint = review ? "Allow this guest IP until exit. Leaving ends play for everyone." : "Up / Down   World      Type guest IP      Enter   Review";
    if( joining && hint.empty() ) hint = "Tab   Switch field      Enter   Join      F2   Host      Esc   Back";
    if( home && hint.empty() ) hint = settings ? "Pause options apply to private worlds." : "Up / Down   Select      Enter   Open";
    if( confirming ) hint = "Moves the whole folder to .deleted- in Server/Worlds.";
    if( hint.empty() && !editing && !worlds.empty() )
        hint = worlds[selected].problem.empty() ? "Up / Down   Select      Enter   Play      N   New world" : worlds[selected].problem;
    if( controls )
    {
        hint = resetting ? "Restore all default keys?  Enter / Esc" : feedback;
        if( hint.empty() && capture )
            hint = actions[binding].layer == Controls::Plain ? "Press a new key     Esc   Cancel" :
                std::string( "Press a new key for " ) + Controls::Prefix( actions[binding].layer ) + "...     Esc   Cancel";
        if( hint.empty() ) hint = "Up / Down   Select     Enter   Change     Delete   Defaults";
    }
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
