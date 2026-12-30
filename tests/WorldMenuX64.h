#pragma once

// Only run in a fresh, isolated installation.
static void CheckWorldMenuFrame( FOClient& client )
{
    using namespace LocalSession;
    static HWND window = fl_xid( MainWindow );
    static int cycle = 0, step = 0, frames = 0;
    if( CommandLine->IsOption( "CheckLocalLogin" ) )
    {
        if( !window || fl_xid( MainWindow ) != window || worlds.size() != 1 || worlds.front().id != "Fixture" )
        {
            GameOpt.Quit = true;
            return;
        }
        MainWindow->Focused = true;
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
    case 6: key( FL_Enter ); break;
    case 7: key( FL_F + 2 ); break;
    case 8: key( FL_BackSpace ); break;
    case 9: key( '5', "5" ); break;
    case 10: key( cycle ? FL_Escape : FL_Enter ); break;
    case 11: key( FL_Enter ); break;
    default: GameOpt.Quit = true;
    }
}
