#pragma once

#include "SessionAccess.h"
#include "Controls.h"

static void CheckHostFrame( FOClient& client )
{
    using namespace LocalSession;
    static int step = 0;
    static bool login = false;
    MainWindow->Focused = true;
    auto key = []( int code, const char* text = "" ) {
        MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
        MainWindow->KeyboardEvents.push_back( code );
        MainWindow->KeyboardEventsText.push_back( text );
    };
    if( worlds.size() != 1 || worlds[0].id != "Fixture" )
    {
        GameOpt.Quit = true;
        return;
    }
    if( step < 6 )
    {
        switch( step++ )
        {
        case 0:
            if( SessionAccess::ParseGuest( "127.0.0.1" ) || SessionAccess::ParseGuest( "0.0.0.0" ) ||
                SessionAccess::ParseGuest( "172.32.1.1" ) || SessionAccess::ParseGuest( "10.0.0.256" ) ||
                SessionAccess::ParseGuest( "192.168.1.1 " ) || !SessionAccess::ParseGuest( "172.31.2.1" ) )
                GameOpt.Quit = true;
            key( FL_Down ); key( FL_Down ); key( FL_Enter );
            break;
        case 1: key( FL_F + 2 ); break;
        case 2: key( FL_Enter ); break;
        case 3:
            if( message.empty() ) GameOpt.Quit = true;
            for( char c : CommandLine->GetStr( "CheckHostWorld" ) )
            {
                char t[] = { c, 0 };
                key( c, t );
            }
            key( FL_Enter );
            break;
        case 4: key( FL_Escape ); break;
        case 5: key( FL_Enter ); break;
        }
        return;
    }
    if( step == 6 )
    {
        key( FL_Enter );
        ++step;
        return;
    }
    if( state == State::Playing && !client.WorldNeedsCache )
    {
        if( !login && (client.IsConnected || client.InitNetReason != INIT_NET_REASON_NONE ||
            !client.IsMainScreen( CLIENT_MAIN_SCREEN_LOGIN )) ) return;
        if( !login )
        {
            client.LogTryConnect();
            login = true;
        }
        if( !client.Chosen || !client.IsConnected ) return;
        if( step == 7 && !CanEdit() )
        {
            if( CommandLine->IsOption( "CheckHostControls" ) )
            {
                static int phase = 0;
                static const auto start = GetTickCount64();
                if( GetTickCount64() - start > 12000 ) { GameOpt.Quit = true; return; }
                if( !client.IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) || GetTickCount64() - start < 1000 ) return;
                if( client.GetActiveScreen() != (phase == 1 ? CLIENT_SCREEN_INVENTORY : CLIENT_SCREEN_NONE) ) return;
                if( phase < 2 )
                {
                    key( 'c' );
                    MainWindow->KeyboardEvents.push_back( FL_KEYUP );
                    MainWindow->KeyboardEvents.push_back( 'c' );
                    MainWindow->KeyboardEventsText.push_back( "" );
                    ++phase;
                    return;
                }
                WriteLog( "Hosted inventory binding passed.\n" );
            }
            WriteLog( "Hosted login passed.\n" );
            ++step;
        }
        if( step == 8 && GetFileAttributesA( "end-host.test" ) != INVALID_FILE_ATTRIBUTES )
        {
            static int prompt = 0;
            switch( prompt++ )
            {
            case 0:
                MainWindow->do_callback();
                if( !confirmEnd ) GameOpt.Quit = true;
                break;
            case 1:
                key( FL_Escape );
                break;
            case 2:
                if( confirmEnd || !client.IsConnected || !RequestHostExit() ) GameOpt.Quit = true;
                else WriteLog( "Host cancelled exit and stayed connected.\n" );
                break;
            case 3:
                key( 'y', "y" );
                ++step;
                break;
            }
        }
        if( step == 10 && CanEdit() )
        {
            WriteLog( "Private restart passed.\n" );
            ++step;
        }
        if( step == 11 && GetFileAttributesA( "end-private.test" ) != INVALID_FILE_ATTRIBUTES )
        {
            client.NetDisconnect();
            Stop();
            ++step;
        }
    }
    else if( state == State::Menu )
    {
        if( step == 9 && message.empty() )
        {
            login = false;
            key( FL_Enter );
            ++step;
        }
        else
        {
            if( step == 12 && message.empty() ) WriteLog( "Host test complete.\n" );
            GameOpt.Quit = true;
        }
    }
}

// The staged client boots with an empty cache. Log in after cache transfer.
static void CheckDuoTurnFrame( FOClient& client )
{
    static bool loggedIn = false, sawActor = false;
    static ULONGLONG started = 0;
    if( !loggedIn && !client.IsConnected && client.InitNetReason == INIT_NET_REASON_NONE &&
        client.IsMainScreen( CLIENT_MAIN_SCREEN_LOGIN ) )
    {
        loggedIn = true;
        client.LogTryConnect();
    }
    if( !client.Chosen || !client.IsTurnBased ) return;
    if( !sawActor && client.TurnBasedCurCritterId )
    {
        sawActor = true;
        WriteLog( "Duo actor %u duration %u\n", client.TurnBasedCurCritterId, client.turnClock.duration );
    }
    if( !client.IsTurnBasedMyTurn() ) return;
    if( !started )
    {
        started = GetTickCount64();
        WriteLog( "Duo owner %u duration %u\n", client.TurnBasedCurCritterId, client.turnClock.duration );
    }
    static bool captured = false;
    if( !captured && GetTickCount64() - started >= 1000 )
        captured = client.SaveScreenshot();
    if( GetTickCount64() - started >= 2500 )
        GameOpt.Quit = true;
}

static void CheckGuestFrame( FOClient& client )
{
    static bool sent = false;
    if( client.WorldNeedsCache && !client.IsConnected && client.InitNetReason == INIT_NET_REASON_NONE &&
        client.IsMainScreen( CLIENT_MAIN_SCREEN_LOGIN ) )
    {
        WriteLog( "Guest connection failed before cache transfer.\n" );
        client.TryExit();
        return;
    }
    if( !sent && !client.WorldNeedsCache && !client.IsConnected && client.IsMainScreen( CLIENT_MAIN_SCREEN_LOGIN ) )
    {
        WriteLog( "Guest cache ready.\n" );
        char name[128] {}, password[128] {};
        const auto n = GetEnvironmentVariableA( "SPP_JOIN_TEST_NAME", name, sizeof(name) );
        const auto k = GetEnvironmentVariableA( "SPP_JOIN_TEST_PASSWORD", password, sizeof(password) );
        if( !n || !k || n >= sizeof(name) || k >= sizeof(password) || GameOpt.Host.c_std_str() != "127.0.0.1" )
        {
            client.TryExit();
            return;
        }
        sent = true;
        GameOpt.Name = name;
        client.Password = password;
        client.LogTryConnect();
    }
    if( sent && client.Chosen && client.IsConnected )
    {
        WriteLog( "Guest authenticated.\n" );
        client.NetDisconnect();
        GameOpt.Quit = true;
    }
}

static void CheckObserverFrame( FOClient& client )
{
    static bool sent = false, entered = false;
    if( !sent && !client.IsConnected && client.InitNetReason == INIT_NET_REASON_NONE &&
        client.IsMainScreen( CLIENT_MAIN_SCREEN_LOGIN ) )
    {
        sent = true;
        client.LogTryConnect();
    }
    if( !entered && client.Chosen && client.IsConnected )
    {
        entered = true;
        WriteLog( "Observer authenticated.\n" );
    }
    if( entered && !client.IsConnected ) GameOpt.Quit = true;
}

static void CheckWorldMenuFrame( FOClient& client );

static void CheckJoinFrame( FOClient& client )
{
    using namespace LocalSession;
    static int step = 0;
    checkJoin = true;
    MainWindow->Focused = true;
    auto key = []( int code, const char* text = "" ) {
        MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
        MainWindow->KeyboardEvents.push_back( code );
        MainWindow->KeyboardEventsText.push_back( text );
    };
    switch( step++ )
    {
    case 0:
        if( JoinPort( "../bad", "4000" ) || JoinPort( "a..b", "1" ) || JoinPort( "256.0.1.1", "4" ) ||
            JoinPort( "localhost", "0" ) || JoinPort( "host", "65536" ) || JoinPort( "host", "-1" ) ||
            JoinPort( "game-1.example.org", "65535" ) != 65535 )
        {
            GameOpt.Quit = true;
            return;
        }
        key( FL_Down );
        key( FL_Down );
        key( FL_Enter );
        break;
    case 1:
        key( FL_Enter );
        break;
    case 2:
        if( message.empty() ) { GameOpt.Quit = true; return; }
        for( char c : std::string( "127.0.0.1" ) ) { char t[] = { c, 0 }; key( c, t ); }
        key( FL_Tab );
        for( int i = 0; i < 4; ++i ) key( FL_BackSpace );
        if( CommandLine->IsOption( "CheckJoinPort" ) )
        {
            for( char c : std::to_string( port ) ) { char t[] = { c, 0 }; key( c, t ); }
            key( FL_Enter );
            break;
        }
        ++step;
        [[fallthrough]];
    case 3:
        if( CommandLine->IsOption( "CheckJoinPort" ) )
            for( int i = 0; i < 5; ++i ) key( FL_BackSpace );
        for( char c : std::to_string( CommandLine->GetInt( "CheckJoinPort", port ) ) ) { char t[] = { c, 0 }; key( c, t ); }
        key( FL_Enter );
        break;
    case 4:
        key( FL_Escape );
        break;
    case 5:
        if( state != State::Menu || !message.empty() || GameOpt.Port != port || guest )
        {
            GameOpt.Quit = true;
            return;
        }
        WriteLog( "Join menu returned.\n" );
        if( !CommandLine->IsOption( "CheckLocalLogin" ) ) GameOpt.Quit = true;
        else { key( FL_Up ); key( FL_Up ); }
        break;
    default:
        CheckWorldMenuFrame( client );
    }
}

// Only run in a fresh, isolated installation.
static void CheckWorldMenuFrame( FOClient& client )
{
    using namespace LocalSession;
    static HWND window = fl_xid( MainWindow );
    static int cycle = 0, step = 0, frames = 0;
    if( CommandLine->IsOption( "CheckLocalLogin" ) )
    {
        if( !window || fl_xid( MainWindow ) != window ||
            (!CommandLine->IsOption( "CheckContinue" ) && (worlds.size() != 1 || worlds.front().id != "Fixture")) )
        {
            GameOpt.Quit = true;
            return;
        }
        static bool testingFocus = false;
        if( !testingFocus ) MainWindow->Focused = true;
        if( state == State::Menu && step == 0 && CommandLine->IsOption( "CheckControls" ) )
        {
            static int index = 0;
            const bool reset = CommandLine->IsOption( "ResetControls" );
            auto key = []( int code ) {
                MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
                MainWindow->KeyboardEvents.push_back( code );
                MainWindow->KeyboardEventsText.push_back( "" );
            };
            auto check = []( bool ok ) {
                if( !ok ) { WriteLog( "Controls menu assertion failed.\n" ); GameOpt.Quit = true; }
            };
            switch( index++ )
            {
            case 0:
                check( Controls::Shortcut( DIK_I ) == (reset ? "C" : "I") );
                key( FL_Down ); key( FL_Down ); key( FL_Down ); key( FL_Enter ); return;
            case 1: key( 'k' ); return;
            case 2: key( reset ? FL_Delete : FL_Enter ); return;
            case 3: key( reset ? FL_Escape : 'c' ); return;
            case 4:
                check( Controls::Shortcut( DIK_I ) == (reset ? "C" : "I") );
                if( reset ) { key( FL_Delete ); key( FL_Enter ); }
                else { key( FL_Escape ); key( FL_Enter ); key( 'c' ); key( FL_Enter ); }
                return;
            case 5:
                check( Controls::Shortcut( DIK_I ) == (reset ? "I" : "C") && Controls::Shortcut( DIK_C ) == (reset ? "C" : "I") );
                if( !reset )
                {
                    for( int i = 0; i < 8; ++i ) key( FL_Down );
                    key( FL_Enter ); key( 'j' );
                }
                return;
            case 6:
                check( Controls::Shortcut( DIK_F5 ) == (reset ? "F5" : "J") && Controls::Current()[Controls::Shift][DIK_F5] == DIK_F5 );
                key( FL_Escape ); return;
            case 7: key( FL_Escape ); return;
            case 8: key( FL_Up ); key( FL_Up ); key( FL_Up ); return;
            }
        }
        if( state == State::Menu && step == 0 && CommandLine->IsOption( "CheckMenuLoad" ) )
        {
            static int index = 0;
            const int keys[] = { FL_Down, FL_Enter, 'l', FL_Enter, 'y' };
            MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
            MainWindow->KeyboardEvents.push_back( keys[index++] );
            MainWindow->KeyboardEventsText.push_back( "" );
            if( index == 5 ) ++step;
            return;
        }
        if( state == State::Menu && step == 0 )
        {
            MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
            MainWindow->KeyboardEvents.push_back( FL_Up );
            MainWindow->KeyboardEventsText.push_back( "" );
            MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
            MainWindow->KeyboardEvents.push_back( FL_Enter );
            MainWindow->KeyboardEventsText.push_back( "" );
            ++step;
        }
        else if( state == State::Playing && !client.WorldNeedsCache )
        {
            if( step == 1 && ++frames > 60 )
            {
                client.LogTryConnect();
                ++step;
                frames = 0;
            }
            if( step == 2 && client.Chosen && frames >= 60 && CommandLine->IsOption( "CheckControls" ) )
            {
                static int phase = 0;
                static const auto start = GetTickCount64();
                if( GetTickCount64() - start > 10000 ) { WriteLog( "Control test failed at %d.\n", phase ); GameOpt.Quit = true; return; }
                const bool reset = CommandLine->IsOption( "ResetControls" );
                const int screen = phase == 1 ? CLIENT_SCREEN_INVENTORY : phase == 3 ? CLIENT_SCREEN_CHARACTER : CLIENT_SCREEN_NONE;
                if( client.GetActiveScreen() != screen ) return;
                if( phase < 4 )
                {
                    const int code = ((phase < 2) == reset) ? 'i' : 'c';
                    for( int event : { FL_KEYDOWN, FL_KEYUP } )
                    {
                        MainWindow->KeyboardEvents.push_back( event );
                        MainWindow->KeyboardEvents.push_back( code );
                        MainWindow->KeyboardEventsText.push_back( "" );
                    }
                    ++phase;
                    return;
                }
                WriteLog( "Controls passed reset=%d.\n", int( reset ) );
                frames = 120;
            }
            if( step == 2 && client.Chosen && CommandLine->IsOption( "CheckCombatPause" ) )
            {
                static const auto start = GetTickCount64();
                static ULONGLONG hold = 0;
                static uint actor = 0, tick = 0;
                static bool resumed = false, sent = false;
                static uint candidate = 0;
                static ULONGLONG observed = 0;
                if( GetTickCount64() - start > 45000 )
                {
                    WriteLog( "Combat pause timeout actor=%u current=%u.\n", actor, client.TurnBasedCurCritterId );
                    GameOpt.Quit = true;
                    return;
                }
                if( !actor )
                {
                    if( !client.IsTurnBased || !client.TurnBasedCurCritterId ) { candidate = 0; return; }
                    if( client.TurnBasedCurCritterId == 1 )
                    {
                        if( !sent && client.IsTurnBasedMyTurn() )
                        {
                            client.Net_SendCombat( COMBAT_TB_END_TURN, 1 );
                            sent = true;
                        }
                        return;
                    }
                    sent = false;
                    // Skip actors that immediately yield without taking an action.
                    if( candidate != client.TurnBasedCurCritterId )
                    {
                        candidate = client.TurnBasedCurCritterId;
                        observed = GetTickCount64();
                        return;
                    }
                    if( GetTickCount64() - observed < 150 ) return;
                    actor = client.TurnBasedCurCritterId;
                    client.TryExit();
                    return;
                }
                if( !resumed )
                {
                    if( !Timer::IsGamePaused() ) return;
                    if( !hold ) { hold = GetTickCount64(); tick = Timer::GameTick(); }
                    if( client.TurnBasedCurCritterId != actor || Timer::GameTick() != tick )
                    {
                        WriteLog( "Pause mismatch actor=%u current=%u tick=%u current=%u.\n", actor, client.TurnBasedCurCritterId, tick, Timer::GameTick() );
                        GameOpt.Quit = true;
                        return;
                    }
                    if( GetTickCount64() - hold < 5000 ) return;
                    client.TryExit();
                    resumed = true;
                    return;
                }
                // Zero is the transition between actors, before the server ends the turn.
                if( Timer::IsGamePaused() || !client.IsTurnBased || !client.TurnBasedCurCritterId ||
                    client.TurnBasedCurCritterId == actor ) return;
                WriteLog( "Combat pause passed actor=%u.\n", actor );
                frames = 120;
            }
            if( step == 2 && client.Chosen && frames >= 60 && (CommandLine->IsOption( "CheckQuestTravel" ) || CommandLine->IsOption( "CheckEffects" )) )
            {
                static const auto start = GetTickCount64();
                static int origin = 0;
                if( GetTickCount64() - start > 35000 )
                {
                    WriteLog( "Quest travel timed out.\n" );
                    GameOpt.Quit = true;
                    return;
                }
                if( !client.IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ) || !client.WorldmapGroupCurX ) return;
                const int distance = CommandLine->IsOption( "CheckEffects" ) ? 65 : 40;
                if( !origin )
                {
                    origin = client.WorldmapGroupCurX;
                    client.Net_SendRuleGlobal( GM_CMD_SETMOVE, origin - distance, client.WorldmapGroupCurY );
                    return;
                }
                if( client.WorldmapGroupCurX != origin - distance || client.WorldmapGroupSpeed ) return;
                WriteLog( "Quest travel complete.\n" );
                frames = 120;
            }
            if( step == 2 && client.Chosen && frames >= 60 && CommandLine->IsOption( "CheckWorldRest" ) )
            {
                static ULONGLONG start = GetTickCount64();
                static int phase = 0;
                if( GetTickCount64() - start > 55000 )
                {
                    WriteLog( "World rest failed phase=%d state=%d time=%d.\n", phase, RestState(), RestElapsed() );
                    GameOpt.Quit = true;
                    return;
                }
                if( !client.IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ) || !client.WorldmapGroupCurX ) return;
                if( phase == 0 )
                {
                    client.ShowScreen( CLIENT_SCREEN_PIPBOY );
                    client.PipMode = PIP__ALARM;
                    RequestRest( Rest::Midnight );
                    ++phase;
                    return;
                }
                if( phase == 1 )
                {
                    if( RestState() != Rest::Complete || GameOpt.Hour != 0 || GameOpt.Minute != 0 ) return;
                    WriteLog( "Rest reached midnight.\n" );
                    RequestRest( Rest::Morning );
                    ++phase;
                    return;
                }
                if( phase == 2 )
                {
                    if( RestState() != Rest::Complete || GameOpt.Hour != 6 || GameOpt.Minute != 0 ) return;
                    WriteLog( "Rest reached morning.\n" );
                    client.Net_SendRuleGlobal( GM_CMD_SETMOVE, client.WorldmapGroupCurX - 100, client.WorldmapGroupCurY );
                    ++phase;
                    return;
                }
                if( phase == 3 )
                {
                    if( !client.WorldmapGroupSpeed ) return;
                    static uint lastMinute = 0, samples = 0;
                    const uint shown = client.TravelDisplaySecond();
                    if( shown + 60 < GameOpt.FullSecond && shown / 60 != lastMinute )
                    {
                        lastMinute = shown / 60;
                        ++samples;
                    }
                    if( samples < 3 ) return;
                    WriteLog( "Travel clock showed intermediate minutes.\n" );
                    RequestRest( Rest::OneHour );
                    ++phase;
                    return;
                }
                if( RestState() != Rest::Unsafe ) return;
                client.Net_SendRuleGlobal( GM_CMD_STOP, 0, 0 );
                client.ShowScreen( CLIENT_SCREEN_NONE );
                WriteLog( "World rest passed.\n" );
                frames = 120;
            }
            if( step == 2 && client.Chosen && frames >= 60 && CommandLine->IsOption( "RestTrial" ) )
            {
                static const ULONGLONG start = GetTickCount64();
                static int hp = 0;
                const auto ms = GetTickCount64() - start;
                if( ms < 3000 ) return;
                const bool blocked = CommandLine->IsOption( "Blocked" );
                const bool poison = CommandLine->IsOption( "Poison" );
                const bool companion = CommandLine->IsOption( "Companion" );
                const bool edge = CommandLine->IsOption( "PoisonEdge" );
                const bool partial = CommandLine->IsOption( "Partial" );
                const bool drug = CommandLine->IsOption( "Drug" );
                if( !hp )
                {
                    hp = client.Chosen->GetParam( ST_CURRENT_HP );
                    client.ShowScreen( CLIENT_SCREEN_PIPBOY );
                    client.PipMode = PIP__ALARM;
                    RequestRest( poison ? Rest::ThreeHours : partial ? Rest::TwoHours : drug ? Rest::SixHours : Rest::OneHour );
                    return;
                }
                const int delta = client.Chosen->GetParam( ST_CURRENT_HP ) - hp;
                const int elapsed = RestElapsed();
                static bool secondDoseInterval = false;
                if( drug && !secondDoseInterval && RestState() == Rest::Complete && elapsed == 21600 )
                {
                    secondDoseInterval = true;
                    RequestRest( Rest::SixHours );
                    return;
                }
                const bool passed = blocked ? RestState() == Rest::Unsafe && elapsed == 0 :
                    companion ? RestState() == Rest::Interrupted && elapsed > 0 && elapsed < 3600 && delta == 0 :
                    edge ? RestState() == Rest::Interrupted && elapsed > 0 && elapsed < 3600 && hp == 10 && delta == -4 :
                    // At level 11 the six ticks cost 4 + 3 + 2 + 2 + 1 + 1 HP.
                    poison ? RestState() == Rest::Complete && elapsed == 10800 && hp == 100 &&
                        !client.Chosen->GetParam( ST_POISONING_LEVEL ) && delta == client.Chosen->GetParam( ST_HEALING_RATE ) - 13 :
                    RestState() == Rest::Complete && (partial ? elapsed == 7200 && !delta :
                        drug ? elapsed == 21600 : elapsed == 3600 && delta == client.Chosen->GetParam( ST_HEALING_RATE ) && delta > 0);
                if( !passed && ms < 25000 ) return;
                client.ShowScreen( CLIENT_SCREEN_NONE );
                WriteLog( "Rest trial %s state=%d elapsed=%d hp=%d delta=%d.\n", passed ? "passed" : "failed", RestState(), elapsed, hp, delta );
                frames = 120;
            }
            if( step == 2 && client.Chosen && frames >= 60 && CommandLine->IsOption( "CheckRest" ) )
            {
                static int phase = 0, hp = 0;
                static ULONGLONG start = GetTickCount64();
                auto click = [&]( int option ) {
                    GameOpt.MouseX = client.PipX + client.PipWMonitor[0] + 20;
                    GameOpt.MouseY = client.PipY + client.PipWMonitor[1] + (option + 2) * (client.PipWMonitor.H() / (Rest::Count + 4)) + 3;
                    client.PipLMouseDown();
                };
                if( GetTickCount64() - start > 90000 )
                {
                    WriteLog( "Rest failed phase=%d state=%d elapsed=%d hp=%d.\n", phase, RestState(), RestElapsed(), client.Chosen->GetParam( ST_CURRENT_HP ) );
                    GameOpt.Quit = true;
                    return;
                }
                if( !phase )
                {
                    client.ShowScreen( CLIENT_SCREEN_PIPBOY );
                    GameOpt.MouseX = client.PipX + client.PipWTime[0] + 5;
                    GameOpt.MouseY = client.PipY + client.PipWTime[1] + 3;
                    client.PipLMouseDown();
                    if( client.PipMode != PIP__ALARM ) return;
                    hp = client.Chosen->GetParam( ST_CURRENT_HP );
                    click( Rest::OneHour );
                    ++phase;
                    return;
                }
                if( phase <= 3 )
                {
                    if( RestState() != Rest::Complete || RestElapsed() != 3600 ) return;
                    if( phase < 3 && client.Chosen->GetParam( ST_CURRENT_HP ) != hp ) return;
                    if( phase == 3 && client.Chosen->GetParam( ST_CURRENT_HP ) <= hp ) return;
                    click( phase == 3 ? Rest::SixHours : Rest::OneHour );
                    ++phase;
                    return;
                }
                if( phase == 4 )
                {
                    if( RestState() != Rest::Interrupted || RestElapsed() <= 0 || RestElapsed() >= 21600 ) return;
                    click( Rest::SixHours );
                    ++phase;
                    return;
                }
                if( phase == 5 )
                {
                    if( RestState() != Rest::Running ) return;
                    for( int event : { FL_KEYDOWN, FL_KEYUP } )
                    {
                        MainWindow->KeyboardEvents.push_back( event );
                        MainWindow->KeyboardEvents.push_back( FL_Escape );
                        MainWindow->KeyboardEventsText.push_back( "" );
                    }
                    ++phase;
                    return;
                }
                if( phase == 7 && (RestState() != Rest::Complete || client.Chosen->GetParam( ST_CURRENT_HP ) < client.Chosen->GetParam( ST_MAX_LIFE )) ) return;
                if( phase == 6 && RestState() != Rest::Interrupted ) return;
                if( phase == 6 )
                {
                    click( Rest::PartyHealed );
                    ++phase;
                    return;
                }
                client.ShowScreen( CLIENT_SCREEN_NONE );
                WriteLog( "Pip-Boy rest passed.\n" );
                frames = 120;
            }
            if( step == 2 && client.Chosen && frames >= 60 && CommandLine->IsOption( "CheckPauseEdges" ) )
            {
                static int phase = 0;
                static ULONGLONG start = GetTickCount64(), mark = 0;
                if( GetTickCount64() - start > 45000 )
                {
                    WriteLog( "Pause edges timeout phase=%d screen=%d.\n", phase, client.GetActiveScreen() );
                    GameOpt.Quit = true;
                    return;
                }
                if( Applying() || message == "Creating world slot..." ) return;
                switch( phase )
                {
                case 0:
                    if( client.GetActiveScreen() != CLIENT_SCREEN_DIALOG || !Timer::IsGamePaused() ) return;
                    WriteLog( "Dialogue paused.\n" );
                    RequestWorldSave();
                    mark = GetTickCount64();
                    ++phase;
                    return;
                case 1:
                    if( GetTickCount64() - mark < 5000 ) return;
                    if( !Timer::IsGamePaused() || message.find( "World saved:" ) != 0 ) { GameOpt.Quit = true; return; }
                    RequestWorldSave();
                    ++phase;
                    return;
                case 2:
                    if( message.find( "World saved:" ) != 0 ) { GameOpt.Quit = true; return; }
                    client.TryExit();
                    ++phase;
                    return;
                case 3:
                    if( Timer::IsGamePaused() || client.GetActiveScreen() != CLIENT_SCREEN_NONE ) return;
                    testingFocus = true;
                    MainWindow->handle( FL_UNFOCUS );
                    ++phase;
                    return;
                case 4:
                    if( !Timer::IsGamePaused() ) return;
                    MainWindow->handle( FL_FOCUS );
                    ++phase;
                    return;
                case 5:
                    if( Timer::IsGamePaused() ) return;
                    TogglePauseOption( false );
                    MainWindow->handle( FL_UNFOCUS );
                    mark = GetTickCount64();
                    ++phase;
                    return;
                case 6:
                    if( Timer::IsGamePaused() ) { GameOpt.Quit = true; return; }
                    if( GetTickCount64() - mark < 6000 ) return;
                    MainWindow->handle( FL_FOCUS );
                    testingFocus = false;
                    TogglePauseOption( false );
                    WriteLog( "Pause edges passed.\n" );
                    message.clear();
                    frames = 120;
                    break;
                }
            }
            if( step == 2 && client.Chosen && frames >= 60 && CommandLine->IsOption( "CheckPause" ) )
            {
                static int phase = 0;
                static ULONGLONG started = GetTickCount64(), hold = 0;
                static uint tick = 0;
                auto space = []() {
                    for( int event : { FL_KEYDOWN, FL_KEYUP } )
                    {
                        MainWindow->KeyboardEvents.push_back( event );
                        MainWindow->KeyboardEvents.push_back( ' ' );
                        MainWindow->KeyboardEventsText.push_back( "" );
                    }
                };
                if( GetTickCount64() - started > 135000 || !client.IsConnected )
                {
                    WriteLog( "Pause timeout phase=%d.\n", phase );
                    GameOpt.Quit = true;
                    return;
                }
                switch( phase )
                {
                case 0: space(); ++phase; return;
                case 1:
                    if( !Timer::IsGamePaused() || !manualPause ) return;
                    tick = Timer::GameTick();
                    hold = GetTickCount64();
                    client.TryExit();
                    ++phase;
                    return;
                case 2:
                    if( client.GetActiveScreen() != CLIENT_SCREEN_MENU ) return;
                    client.TryExit();
                    RequestWorldSave();
                    ++phase;
                    return;
                case 3:
                    if( Timer::GameTick() != tick || !Timer::IsGamePaused() )
                    {
                        WriteLog( "Client clock advanced during pause.\n" );
                        GameOpt.Quit = true;
                        return;
                    }
                    if( GetTickCount64() - hold < 94000 || message.find( "World saved:" ) != 0 ) return;
                    space();
                    ++phase;
                    return;
                case 4:
                    if( Timer::IsGamePaused() || Timer::GameTick() - tick < 10000 ) return;
                    client.TryExit();
                    ++phase;
                    return;
                case 5:
                    if( !Timer::IsGamePaused() || manualPause ) return;
                    client.TryExit();
                    ++phase;
                    return;
                case 6:
                    if( Timer::IsGamePaused() ) return;
                    TogglePauseOption( true );
                    client.ShowScreen( CLIENT_SCREEN_INVENTORY );
                    ++phase;
                    return;
                case 7:
                    if( !Timer::IsGamePaused() ) return;
                    client.ShowScreen( CLIENT_SCREEN_NONE );
                    ++phase;
                    return;
                case 8:
                    if( Timer::IsGamePaused() ) return;
                    TogglePauseOption( true );
                    WriteLog( "Private pause passed.\n" );
                    message.clear();
                    frames = 120;
                    break;
                }
            }
            if( step == 2 && client.Chosen && frames >= 60 && CommandLine->IsOption( "CheckAuto" ) )
            {
                static ULONGLONG started = GetTickCount64();
                static int phase = 0;
                auto press = []( int code, const char* text = "" ) {
                    MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
                    MainWindow->KeyboardEvents.push_back( code );
                    MainWindow->KeyboardEventsText.push_back( text );
                };
                if( Applying() || message == "Saving autosave settings..." ) return;
                switch( phase++ )
                {
                case 0: client.TryExit(); return;
                case 1:
                    GameOpt.MouseX = client.MoptOptions[0] + 2;
                    GameOpt.MouseY = client.MoptOptions[1] + 2;
                    client.MoptLMouseDown();
                    client.MoptLMouseUp();
                    return;
                case 2: press( FL_Tab ); return;
                case 3: press( '2', "2" ); press( FL_Down ); return;
                case 4: press( '2', "2" ); press( FL_Down ); return;
                case 5: press( '2', "2" ); press( FL_Enter ); return;
                case 6:
                    if( !(CurrentAutosave() == Sandbox::Autosave { 2, 2, 2, 1 }) ) { GameOpt.Quit = true; return; }
                    WriteLog( "Live autosave settings passed.\n" );
                    press( FL_Escape );
                    return;
                case 7: client.TryExit(); return;
                }
                static int saves = 0;
                if( Applying() || message == "Creating world slot..." ) return;
                if( saves < 4 )
                {
                    RequestWorldSave( saves++ != 0 );
                    return;
                }
                if( GetTickCount64() - started < 15000 ) return;
                frames = 120;
            }
            if( step == 2 && client.Chosen && frames >= 60 && CommandLine->IsOption( "CheckQuick" ) )
            {
                static int phase = -2;
                static bool expanded = client.IntAddMess;
                auto key = []( int code ) {
                    for( int event : { FL_KEYDOWN, FL_KEYUP } )
                    {
                        MainWindow->KeyboardEvents.push_back( event );
                        MainWindow->KeyboardEvents.push_back( code );
                        MainWindow->KeyboardEventsText.push_back( "" );
                    }
                };
                if( Applying() || message == "Creating world slot..." ) return;
                WriteLog( "Quick check %d: %s.\n", phase, message.c_str() );
                switch( phase++ )
                {
                case -2:
                case -1:
                    if( phase == 0 && client.IntAddMess == expanded ) { GameOpt.Quit = true; return; }
                    MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
                    MainWindow->KeyboardEvents.push_back( FL_Shift_L );
                    MainWindow->KeyboardEventsText.push_back( "" );
                    key( FL_F + 5 );
                    key( FL_F + 9 );
                    MainWindow->KeyboardEvents.push_back( FL_KEYUP );
                    MainWindow->KeyboardEvents.push_back( FL_Shift_L );
                    MainWindow->KeyboardEventsText.push_back( "" );
                    return;
                case 0:
                    if( client.IntAddMess != expanded || !Slots().empty() ) { GameOpt.Quit = true; return; }
                    key( FL_F + 9 );
                    return;
                case 1: key( FL_F + 5 ); return;
                case 2: key( FL_F + 5 ); return;
                case 3: key( FL_F + 9 ); return;
                case 4: key( 'y' ); step = 4; frames = 0; return;
                }
            }
            if( step == 2 && client.Chosen && frames >= 60 && CommandLine->IsOption( "CheckManualSave" ) )
            {
                static bool requested = false;
                if( !requested )
                {
                    RequestWorldSave();
                    requested = true;
                    return;
                }
                if( Applying() || message == "Creating world slot..." ) return;
                static int reloadPhase = 0;
                if( !reloadPhase && (message.find( "World saved: Manual-" ) != 0 || !client.IsConnected) )
                {
                    WriteLog( "Manual save failed: %s.\n", message.c_str() );
                    GameOpt.Quit = true;
                    return;
                }
                if( !reloadPhase ) WriteLog( "Manual save passed: %s.\n", message.c_str() );
                if( CommandLine->IsOption( "CheckReload" ) )
                {
                    if( message == "Removing slot..." ) return;
                    auto press = []( int key ) {
                        MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
                        MainWindow->KeyboardEvents.push_back( key );
                        MainWindow->KeyboardEventsText.push_back( "" );
                    };
                    switch( reloadPhase++ )
                    {
                    case 0: client.TryExit(); return;
                    case 1:
                        GameOpt.MouseX = client.MoptOptions[0] + 2;
                        GameOpt.MouseY = client.MoptOptions[1] + 2;
                        client.MoptLMouseDown();
                        client.MoptLMouseUp();
                        return;
                    case 2: press( 's' ); return;
                    case 3:
                        press( 'a' );
                        MainWindow->KeyboardEventsText.back() = "A";
                        return;
                    case 4: press( FL_Enter ); return;
                    case 5: press( 'l' ); return;
                    case 6: press( 'o' ); return;
                    case 7: press( FL_Escape ); return;
                    case 8: press( 'o' ); return;
                    case 9: press( 'y' ); return;
                    case 10: press( 'l' ); return;
                    case 11: press( FL_Delete ); return;
                    case 12: press( 'y' ); return;
                    case 13: press( 'l' ); return;
                    case 14: press( FL_Enter ); return;
                    case 15: press( FL_Escape ); return;
                    case 16: press( FL_Enter ); return;
                    case 17: press( 'y' ); step = 4; frames = 0; return;
                    }
                }
                message.clear();
                frames = 120;
            }
            if( step == 2 && CommandLine->IsOption( "CheckSoloTurn" ) )
            {
                static ULONGLONG start = 0;
                static bool sent = false;
                if( !start && client.IsTurnBasedMyTurn() )
                {
                    start = GetTickCount64();
                    WriteLog( "Solo turn started.\n" );
                }
                if( start && CommandLine->IsOption( "CheckLiveRules" ) )
                {
                    static int phase = 0;
                    auto press = []( int code, const char* text = "" ) {
                        MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
                        MainWindow->KeyboardEvents.push_back( code );
                        MainWindow->KeyboardEventsText.push_back( text );
                    };
                    switch( phase++ )
                    {
                    case 0: client.TryExit(); return;
                    case 1:
                        GameOpt.MouseX = client.MoptOptions[0] + 2;
                        GameOpt.MouseY = client.MoptOptions[1] + 2;
                        client.MoptLMouseDown();
                        client.MoptLMouseUp();
                        return;
                    case 2:
                        if( !liveEditor ) { WriteLog( "Sandbox menu failed.\n" ); GameOpt.Quit = true; return; }
                        press( ' ' );
                        return;
                    case 3: press( '5', "5" ); return;
                    case 4: press( FL_Enter ); return;
                    case 5:
                        if( Applying() || message == "Saving settings..." ) { --phase; return; }
                        if( !CanEdit() || CurrentRules().turnBased || CurrentRules().seconds != 35 || !client.IsTurnBasedMyTurn() )
                        {
                            WriteLog( "Sandbox apply failed %s.\n", message.c_str() );
                            GameOpt.Quit = true;
                            return;
                        }
                        WriteLog( "Live sandbox passed.\n" );
                        press( FL_Escape );
                        return;
                    case 6: client.TryExit(); return;
                    }
                }
                if( !start || GetTickCount64() - start < 32000 ) return;
                if( !sent )
                {
                    if( !client.IsTurnBasedMyTurn() || client.turnClock.duration != TurnClock::Unlimited )
                    {
                        GameOpt.Quit = true;
                        return;
                    }
                    client.Net_SendCombat( COMBAT_TB_END_TURN, 1 );
                    sent = true;
                    return;
                }
                if( client.IsTurnBasedMyTurn() ) return;
                if( CommandLine->IsOption( "CheckLiveRules" ) )
                {
                    static ULONGLONG ended = 0;
                    if( client.IsTurnBased ) return;
                    if( !ended ) ended = GetTickCount64();
                    if( GetTickCount64() - ended < 1500 ) return;
                }
                WriteLog( "Solo turn passed.\n" );
                frames = 120;
            }
            if( step == 4 && client.IsConnected && client.Chosen && ++frames > 60 )
            {
                WriteLog( "Reload reconnect passed.\n" );
                client.NetDisconnect();
                Stop();
                step = 3;
            }
            if( step == 2 && client.Chosen && ++frames > 120 )
            {
                client.NetDisconnect();
                Stop();
                ++step;
            }
        }
        else if( state == State::Menu && step > 0 )
        {
            if( step == 3 && message.empty() ) WriteLog( "Local login check passed.\n" );
            GameOpt.Quit = true;
        }
        return;
    }
    if( !window || fl_xid( MainWindow ) != window || (cycle == 0 && step == 0 && !worlds.empty()) )
    {
        GameOpt.Quit = true;
        return;
    }
    MainWindow->Focused = true;
    auto key = []( int code, const char* text = "" ) {
        MainWindow->KeyboardEvents.push_back( FL_KEYDOWN );
        MainWindow->KeyboardEvents.push_back( code );
        MainWindow->KeyboardEventsText.push_back( text );
    };
    if( state == State::Playing )
    {
        if( !client.WorldNeedsCache && ++frames > 60 )
        {
            client.TryExit();
            ++cycle;
            step = frames = 0;
        }
        return;
    }
    if( state != State::Menu ) return;
    if( cycle == 2 )
    {
        if( step++ == 0 ) key( FL_Escape );
        else if( step == 2 ) key( FL_Enter );
        else GameOpt.Quit = true;
        return;
    }
    if( cycle == 3 )
    {
        if( step++ == 0 && worlds.size() == 2 )
            key( (worlds.front().name == "A" || worlds.front().name == "a") ? FL_Up : FL_Down );
        else if( step == 2 )
            key( FL_Enter );
        else
            GameOpt.Quit = true;
        return;
    }
    if( cycle == 4 )
    {
        switch( step++ )
        {
        case 0: key( FL_Delete ); return;
        case 1: key( FL_Escape ); return;
        case 2: key( FL_Delete ); return;
        case 3: key( 'y' ); return;
        }
        if( worlds.size() == 1 && worlds.front().name == "B" )
            WriteLog( "World menu check passed.\n" );
        GameOpt.Quit = true;
        return;
    }
    switch( step++ )
    {
    case 0: key( 'n' ); break;
    case 1: key( cycle ? 'b' : 'a', cycle ? "B" : "A" ); break;
    case 2: key( FL_F + 2 ); break;
    case 3: key( '6', "6" ); break;
    case 4: key( '0', "0" ); break;
    case 5: key( cycle ? FL_Escape : FL_Enter ); break;
    case 6: key( FL_F + 2 ); break;
    case 7: key( FL_Tab ); break;
    case 8: key( FL_Down ); key( '4', "4" ); break;
    case 9: key( cycle ? FL_Escape : FL_Enter ); break;
    case 10: key( FL_Enter ); break;
    case 11: key( FL_F + 2 ); break;
    case 12: key( FL_BackSpace ); break;
    case 13: key( '5', "5" ); break;
    case 14: key( cycle ? FL_Escape : FL_Enter ); break;
    case 15: key( FL_F + 2 ); break;
    case 16: key( FL_Tab ); break;
    case 17: key( FL_Up ); key( ' ' ); break;
    case 18: key( cycle ? FL_Escape : FL_Enter ); break;
    case 19: key( FL_Enter ); break;
    default: GameOpt.Quit = true;
    }
}

static void CheckFieldFrame( FOClient& client )
{
    static bool attempted = false, online = false, moving = false, acted = false;
    static ULONGLONG firstTurn = 0;
    if( client.IsConnected && client.Chosen ) online = true;
    if( online && !client.IsConnected ) { GameOpt.Quit = true; return; }
    if( !attempted && !client.IsConnected && client.InitNetReason == INIT_NET_REASON_NONE &&
        client.IsMainScreen( CLIENT_MAIN_SCREEN_LOGIN ) )
    {
        attempted = true;
        client.LogTryConnect();
    }
    if( !client.Chosen ) return;
    if( client.IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ) )
    {
        if( CommandLine->IsOption( "CheckRoute" ) )
        {
            static int phase = 0, start = 0;
            static ULONGLONG after = 0;
            const int x = client.GmapGroupRealCurX, y = client.GmapGroupRealCurY;
            if( x <= 0 || GetTickCount64() < after ) return;
            if( phase == 0 )
            {
                start = x;
                client.Net_SendRuleGlobal( GM_CMD_SETMOVE, x - 5, y );
                ++phase;
            }
            else if( phase == 1 && x == start - 5 && client.WorldmapGroupCurX == x && !client.WorldmapGroupSpeed )
            {
                WriteLog( "Route arrived %d.\n", x );
                after = GetTickCount64() + 1500;
                ++phase;
            }
            else if( phase == 2 || (phase == 4 && !client.WorldmapGroupSpeed) )
            {
                start = x;
                client.Net_SendRuleGlobal( GM_CMD_SETMOVE, x - 150, y );
                ++phase;
            }
            else if( phase == 3 && x < start && client.WorldmapGroupSpeed )
            {
                client.Net_SendRuleGlobal( GM_CMD_STOP, 0, 0 );
                WriteLog( "Route stop requested %d.\n", x );
                ++phase;
                after = GetTickCount64() + 1500;
            }
            return;
        }
        if( CommandLine->IsOption( "CheckRouteReload" ) )
        {
            if( !moving && client.GmapGroupRealCurX > 0 && !client.WorldmapGroupSpeed )
            {
                WriteLog( "Route resumed at %d,%d.\n", client.WorldmapGroupCurX, client.WorldmapGroupCurY );
                client.Net_SendRuleGlobal( GM_CMD_SETMOVE, client.GmapGroupRealCurX - 150, client.GmapGroupRealCurY );
                moving = true;
            }
            return;
        }
        if( !moving && client.WorldmapGroupCurX > 0 )
        {
            const int x = client.WorldmapGroupCurX, y = client.WorldmapGroupCurY;
            client.Net_SendRuleGlobal( GM_CMD_SETMOVE, x > 500 ? x - 450 : x + 450, y );
            WriteLog( "Field travel from %d %d.\n", x, y );
            moving = true;
        }
        if( client.GetActiveScreen() == CLIENT_SCREEN_DIALOGBOX &&
            client.DlgboxType >= DIALOGBOX_ENCOUNTER_ANY && client.DlgboxType <= DIALOGBOX_ENCOUNTER_TB )
        {
            client.Net_SendRuleGlobal( GM_CMD_ANSWER, COMBAT_MODE_TURN_BASED );
            client.ShowScreen( CLIENT_SCREEN_NONE );
            WriteLog( "Field accepted encounter.\n" );
        }
    }
    if( !client.IsTurnBasedMyTurn() ) return;
    if( !firstTurn )
    {
        firstTurn = GetTickCount64();
        WriteLog( "Field player turn.\n" );
    }
    const unsigned delay = CommandLine->IsOption( "CheckRestoredTurn" ) ? 5000 : 1200;
    if( !acted && GetTickCount64() - firstTurn > delay )
    {
        client.Net_SendCombat( COMBAT_TB_END_TURN, 1 );
        acted = true;
    }
}
