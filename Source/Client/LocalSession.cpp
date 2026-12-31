#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <winrt/Windows.Data.Json.h>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <regex>
#include "LocalSession.h"
#include "LiveSandbox.h"
#include "SessionAccess.h"

namespace LocalSession
{
    namespace fs = std::filesystem;
    using namespace winrt::Windows::Data::Json;
    using namespace std;

    bool enabled = false;
    bool confirmEnd = false;
    static bool hosted = false;

    bool RequestHostExit()
    {
        if( !hosted || state != State::Playing ) return false;
        confirmEnd = true;
        return true;
    }
    State state = State::Menu;
    vector<World> worlds;
    string message, quickLoad, quickNotice;
    static bool savingQuick = false;
    int port;
    static fs::path server;
    static winrt::handle process, ready, stop;
    static ULONGLONG started;

    static string Guid()
    {
        GUID id;
        winrt::check_hresult( CoCreateGuid( &id ) );
        char text[33];
        unsigned index = 0;
        for( auto byte : reinterpret_cast<const unsigned char(&)[16]>( id ) )
        {
            constexpr char digits[] = "0123456789abcdef";
            text[index++] = digits[byte >> 4];
            text[index++] = digits[byte & 15];
        }
        return string( text, 32 );
    }

    bool guest = false, checkJoin = false;
    static winrt::handle guestProcess;

    int JoinPort( const string& host, const string& number )
    {
        if( host.empty() || host.size() > 128 || host.back() == '.' || number.empty() ||
            number.size() > 5 || number.find_first_not_of( "0123456789" ) != string::npos )
            return 0;
        const bool numeric = host.find_first_not_of( "0123456789." ) == string::npos;
        static const regex label( "[a-zA-Z0-9]([a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?" );
        size_t start = 0;
        int parts = 0;
        while( start < host.size() )
        {
            const auto end = host.find( '.', start );
            const auto part = host.substr( start, end - start );
            if( !regex_match( part, label ) || (numeric && (part.size() > 3 ||
                (part.size() > 1 && part.front() == '0') || stoi( part ) > 255)) )
                return 0;
            ++parts;
            if( end == string::npos ) break;
            start = end + 1;
        }
        const int value = stoi( number );
        return value <= 65535 && (!numeric || parts == 4) ? value : 0;
    }

    bool Join( const string& host, const string& number )
    {
        const int target = JoinPort( host, number );
        if( !target || !enabled || process || guestProcess || state != State::Menu )
        {
            message = "Enter a host name or IPv4 address and port 1-65535.";
            return false;
        }
        wchar_t exe[32768];
        const auto len = GetModuleFileNameW( nullptr, exe, 32768 );
        wstring args = L"FOnline.exe --JoinHost " + wstring( host.begin(), host.end() ) +
            L" --JoinPort " + to_wstring( target ) + L" --SkipIntro";
        if( checkJoin && host == "127.0.0.1" )
            args += L" --CheckJoinGuest";
        STARTUPINFOW si { sizeof(si) };
        PROCESS_INFORMATION pi {};
        if( !len || len >= 32768 || !CreateProcessW( exe, args.data(), nullptr, nullptr, FALSE,
            0, nullptr, server.parent_path().c_str(), &si, &pi ) )
        {
            message = "Could not start the multiplayer client.";
            return false;
        }
        CloseHandle( pi.hThread );
        guestProcess.attach( pi.hProcess );
        message.clear();
        return true;
    }

    bool GuestRunning()
    {
        if( !guestProcess ) return false;
        if( WaitForSingleObject( guestProcess.get(), 0 ) == WAIT_TIMEOUT ) return true;
        DWORD code = 1;
        if( !GetExitCodeProcess( guestProcess.get(), &code ) || code )
            message = "Multiplayer client stopped. Check the client log.";
        guestProcess.close();
        return false;
    }

    bool Prepare()
    {
        try { winrt::init_apartment( winrt::apartment_type::single_threaded ); }
        catch( const winrt::hresult_error& ) { return false; }
        server = fs::absolute( L"Server" );
        if( !SetCurrentDirectoryW( L"Client" ) )
            return false;
        port = GetPrivateProfileIntW( L"Server", L"Port", 4000, (server / L"Server.cfg").c_str() );
        enabled = true;
        Refresh();
        return true;
    }

    static World Read( const fs::path& root, const string& id )
    {
        World world { id, id.empty() ? "Original world" : id, "New", "" };
        const auto metadata = root / "world.json";
        if( !id.empty() && fs::exists( metadata ) )
        {
            try
            {
                ifstream file( metadata, ios::binary );
                string data( (istreambuf_iterator<char>( file )), {} );
                auto info = JsonObject::Parse( winrt::to_hstring( data ) );
                auto name = winrt::to_string( info.GetNamedString( L"Name" ) );
                if( info.GetNamedNumber( L"Schema" ) != 1 || winrt::to_string( info.GetNamedString( L"Id" ) ) != id || name.empty() )
                    world.problem = "Check the world name, ID and schema.";
                else
                    world.name = name;
            }
            catch( const winrt::hresult_error& ) { world.problem = "Cannot read world.json."; }
        }
        auto save = root / "save";
        auto last = fs::file_time_type::min();
        static const regex filename( "world[0-9]{4}[.]fo", regex::icase );
        if( fs::is_directory( save ) )
            for( auto& entry : fs::directory_iterator( save ) )
                if( entry.is_regular_file() && regex_match( entry.path().filename().string(), filename ) )
                    last = max( last, entry.last_write_time() );
        if( last != fs::file_time_type::min() )
        {
            auto ticks = last.time_since_epoch().count();
            world.lastSave = ticks;
            FILETIME ft { DWORD( ticks ), DWORD( ticks >> 32 ) }, local {};
            SYSTEMTIME t {};
            FileTimeToLocalFileTime( &ft, &local );
            FileTimeToSystemTime( &local, &t );
            char date[32];
            sprintf_s( date, "%04u-%02u-%02u  %02u:%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute );
            world.saved = date;
        }
        if( fs::exists( save / "publishing" ) || (world.saved == "New" && fs::exists( root / "save-backups" )) )
            world.problem = "Recovery required. See Restore-World.ps1.";
        return world;
    }

    void Refresh()
    {
        worlds.clear();
        try
        {
            if( fs::exists( server / "save" ) || fs::exists( server / "save-backups" ) )
                worlds.push_back( Read( server, "" ) );
            static const wregex valid( L"[A-Za-z0-9][A-Za-z0-9_-]{0,47}" );
            if( fs::is_directory( server / "Worlds" ) )
                for( auto& entry : fs::directory_iterator( server / "Worlds" ) )
                    if( entry.is_directory() && !(GetFileAttributesW( entry.path().c_str() ) & FILE_ATTRIBUTE_REPARSE_POINT) &&
                        regex_match( entry.path().filename().wstring(), valid ) )
                        worlds.push_back( Read( entry.path(), entry.path().filename().string() ) );
            sort( worlds.begin(), worlds.end(), []( const World& a, const World& b ) {
                return a.lastSave == b.lastSave ? a.id < b.id : a.lastSave > b.lastSave;
            } );
        }
        catch( const exception& ) { message = "Cannot read the worlds directory."; }
    }

    static Sandbox::Channel channel;
    bool liveEditor = false;

    bool CanEdit()
    {
        return state == State::Playing && channel.data && channel.data->State() != Sandbox::Waiting;
    }

    bool Applying()
    {
        if( !CanEdit() ) return false;
        const auto status = channel.data->State();
        return status == Sandbox::Requested || status == Sandbox::SaveWorldRequested || status == Sandbox::QuickRequested;
    }

    void RequestWorldSave( bool quick )
    {
        if( !CanEdit() || channel.data->State() != Sandbox::Ready ) return;
        message = "Creating world slot...";
        savingQuick = quick;
        channel.data->Publish( quick ? Sandbox::QuickRequested : Sandbox::SaveWorldRequested );
    }

    Sandbox::Rules CurrentRules()
    {
        return { channel.data->mode != 0, channel.data->seconds };
    }

    void RequestRules( const Sandbox::Rules& rules )
    {
        if( !CanEdit() || channel.data->State() != Sandbox::Ready ) return;
        channel.data->requestedMode = rules.turnBased ? 1 : 0;
        channel.data->requestedSeconds = rules.seconds;
        message = "Saving settings...";
        channel.data->Publish( Sandbox::Requested );
    }

    bool ReadRules( const World& world, Sandbox::Rules& rules )
    {
        if( world.id.empty() || !Sandbox::Load( server / "Worlds" / world.id, rules ) )
        {
            message = "Cannot read sandbox.cfg. Check the file and schema.";
            return false;
        }
        return true;
    }

    bool SaveRules( const World& world, const Sandbox::Rules& rules )
    {
        if( world.id.empty() || state != State::Menu ) return false;
        const auto root = server / "Worlds" / world.id;
        HANDLE handle = CreateFileW( (server / "server.lock").c_str(), GENERIC_WRITE, 0, nullptr,
                                     OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_DELETE_ON_CLOSE, nullptr );
        if( handle == INVALID_HANDLE_VALUE )
        {
            message = "Close the running server before editing.";
            return false;
        }
        winrt::handle lock( handle );
        Sandbox::Rules previous;
        if( (GetFileAttributesW( root.c_str() ) & FILE_ATTRIBUTE_REPARSE_POINT) ||
            !ReadRules( world, previous ) || !Sandbox::Save( root, rules ) )
        {
            message = "Cannot save sandbox.cfg. Check the world directory.";
            return false;
        }
        return true;
    }

    string Create( const string& name, const Sandbox::Rules& rules )
    {
        try
        {
            const auto id = Guid();
            const auto temp = server / "Worlds" / ("." + id);
            SYSTEMTIME t;
            GetSystemTime( &t );
            wchar_t utc[40];
            swprintf_s( utc, L"%04u-%02u-%02uT%02u:%02u:%02uZ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond );
            JsonObject info;
            info.SetNamedValue( L"Id", JsonValue::CreateStringValue( winrt::to_hstring( id ) ) );
            info.SetNamedValue( L"Name", JsonValue::CreateStringValue( winrt::to_hstring( name ) ) );
            info.SetNamedValue( L"CreatedUtc", JsonValue::CreateStringValue( utc ) );
            info.SetNamedValue( L"Schema", JsonValue::CreateNumberValue( 1 ) );
            if( !fs::create_directories( temp ) )
                return {};
            ofstream out;
            out.exceptions( ios::badbit | ios::failbit );
            out.open( temp / "world.json", ios::binary );
            out << winrt::to_string( info.Stringify() );
            out.close();
            if( !Sandbox::Save( temp, rules ) ) { message = "Cannot save sandbox.cfg."; return {}; }
            fs::rename( temp, server / "Worlds" / id );
            return id;
        }
        catch( ... ) { message = "Could not create world. Check disk space and permissions."; return {}; }
    }

    void Archive( const World& world )
    {
        if( state != State::Menu || world.id.empty() )
            return;
        const auto root = server / "Worlds" / world.id;
        winrt::handle lock( CreateFileW( (server / "server.lock").c_str(), GENERIC_WRITE, 0, nullptr,
                                        OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr ) );
        if( lock.get() == INVALID_HANDLE_VALUE || !lock )
        {
            lock.detach();
            message = "Cannot lock server directory. Close the server first.";
            return;
        }
        try
        {
            const auto attrs = GetFileAttributesW( root.c_str() );
            if( attrs == INVALID_FILE_ATTRIBUTES || !(attrs & FILE_ATTRIBUTE_DIRECTORY) ||
                (attrs & FILE_ATTRIBUTE_REPARSE_POINT) || Read( root, world.id ).name != world.name )
            {
                message = "World changed. Check the world list.";
                return;
            }
            fs::rename( root, root.parent_path() / (".deleted-" + world.id + "-" + Guid()) );
            message = "World moved to .deleted- folder in Server/Worlds.";
        }
        catch( ... ) { message = "Could not move world. Check directory permissions."; }
    }

    static World currentWorld;
    static string pendingSlot;
    static bool reconnect = false;

    bool TakeReconnect()
    {
        const bool result = reconnect;
        reconnect = false;
        return result;
    }

    vector<string> Slots()
    {
        vector<string> names;
        if( !CanEdit() || hosted || currentWorld.id.empty() || Applying() ) return names;
        const auto root = server / "Worlds" / currentWorld.id;
        try
        {
            if( fs::exists( root / "hosted" ) )
            {
                message = "Rollback is disabled for hosted worlds.";
                return names;
            }
            static const wregex valid( L"[A-Za-z0-9][A-Za-z0-9_-]{0,47}" );
            if( fs::exists( root / "slots" ) )
                for( const auto& entry : fs::directory_iterator( root / "slots" ) )
                    if( entry.is_directory() && regex_match( entry.path().filename().wstring(), valid ) &&
                        fs::is_regular_file( entry.path() / "sha256" ) )
                        names.push_back( entry.path().filename().string() );
            sort( names.rbegin(), names.rend() );
            message = names.empty() ? "No world slots available." : "";
        }
        catch( const std::exception& )
        {
            message = "Cannot read world slots.";
            names.clear();
        }
        return names;
    }

    bool RequestLoad( const string& slot )
    {
        const auto names = Slots();
        if( find( names.begin(), names.end(), slot ) == names.end() ) return false;
        pendingSlot = slot;
        liveEditor = false;
        Stop();
        message = "Saving current world before restore...";
        return true;
    }

    static bool Restore()
    {
        wstring args = L"Server.exe --WorldId " + wstring( currentWorld.id.begin(), currentWorld.id.end() ) +
                       L" --LoadSlot " + wstring( pendingSlot.begin(), pendingSlot.end() );
        STARTUPINFOW si { sizeof(si) };
        PROCESS_INFORMATION pi {};
        if( !CreateProcessW( (server / "Server.exe").c_str(), args.data(), nullptr, nullptr, FALSE,
                             CREATE_NO_WINDOW, nullptr, server.c_str(), &si, &pi ) ) return false;
        CloseHandle( pi.hThread );
        process.attach( pi.hProcess );
        state = State::Restoring;
        message = "Restoring " + pendingSlot + "...";
        return true;
    }

    void Start( const World& world, const std::string& lanGuest )
    {
        if( state != State::Menu || !world.problem.empty() )
            return;
        const bool hosting = !lanGuest.empty();
        if( hosting && (world.id.empty() || !SessionAccess::ParseGuest( lanGuest )) )
        {
            message = "Select a named world and enter a private LAN IPv4 address.";
            return;
        }
        message = "Cannot start local server. Check the installation.";
        std::error_code error;
        if( !world.id.empty() && !fs::is_directory( server / "Worlds" / world.id, error ) )
            return;
        const auto key = winrt::to_hstring( Guid() );
        const wstring prefix = L"Local\\SPP-" + wstring( key );
        channel.Close();
        if( !hosting && !world.id.empty() && !channel.Open( prefix, true ) ) return;
        ready.close();
        stop.close();
        ready.attach( CreateEventW( nullptr, TRUE, FALSE, (prefix + L"-ready").c_str() ) );
        stop.attach( CreateEventW( nullptr, TRUE, FALSE, (prefix + L"-stop").c_str() ) );
        if( !ready || !stop )
            return;
        wstring args = L"Server.exe --LocalSession " + wstring( key ) + L" --SessionOwner " +
            to_wstring( GetCurrentProcessId() ) + L" --SessionPort " + to_wstring( port );
        if( !world.id.empty() )
            args += L" --WorldId " + wstring( world.id.begin(), world.id.end() );
        if( hosting )
            args += L" --LanGuest " + wstring( lanGuest.begin(), lanGuest.end() );
        STARTUPINFOW si { sizeof(si) };
        PROCESS_INFORMATION pi {};
        if( !CreateProcessW( (server / "Server.exe").c_str(), args.data(), nullptr, nullptr, FALSE,
                             CREATE_NO_WINDOW, nullptr, server.c_str(), &si, &pi ) )
            return;
        CloseHandle( pi.hThread );
        process.attach( pi.hProcess );
        started = GetTickCount64();
        currentWorld = world;
        hosted = hosting;
        state = State::Starting;
        message = "Starting world...";
    }

    void Stop()
    {
        if( process && state != State::Saving && state != State::Restoring )
        {
            confirmEnd = false;
            SetEvent( stop.get() );
            state = State::Saving;
            message = hosted ? "Ending the session and saving the world..." : "Saving world...";
        }
    }

    void Poll()
    {
        if( !process ) return;
        if( WaitForSingleObject( process.get(), 0 ) == WAIT_OBJECT_0 )
        {
            DWORD code = 1;
            GetExitCodeProcess( process.get(), &code );
            const auto finished = state;
            if( code == 2 ) message = "Check Server.cfg or close the other local server.";
            else if( code || state != State::Saving ) message = "Server stopped. Check Server/FOnlineServer.log.";
            else if( hosted || message == "Saving world..." ) message.clear();
            hosted = confirmEnd = false;
            liveEditor = false;
            quickLoad.clear();
            quickNotice.clear();
            savingQuick = false;
            channel.Close();
            process.close();
            ready.close();
            stop.close();
            state = State::Menu;
            if( !pendingSlot.empty() )
            {
                if( !code && finished == State::Saving && Restore() ) return;
                pendingSlot.clear();
                if( !code && finished == State::Restoring )
                {
                    Start( currentWorld );
                    reconnect = state == State::Starting;
                    if( reconnect ) return;
                }
                else message = "Restore failed. Check the slot and server log.";
            }
            reconnect = false;
            Refresh();
        }
        else if( CanEdit() )
        {
            const auto result = channel.data->State();
            if( result == Sandbox::WorldSaved || result == Sandbox::WorldRejected )
            {
                message = result == Sandbox::WorldSaved ? std::string( "World saved: " ) + channel.data->slot :
                    "World slot failed. Check the server log.";
                if( savingQuick ) quickNotice = message;
                savingQuick = false;
                channel.data->Publish( Sandbox::Ready );
            }
            else if( result == Sandbox::Saved || result == Sandbox::Rejected )
            {
                message = result == Sandbox::Saved ? "Saved. Mode applies from the next fight on eligible maps." : "Save failed. Check sandbox.cfg and permissions.";
                channel.data->Publish( Sandbox::Ready );
            }
        }
        else if( state == State::Starting )
        {
            if( WaitForSingleObject( ready.get(), 0 ) == WAIT_OBJECT_0 )
            {
                state = State::Playing;
                message.clear();
            }
            else if( GetTickCount64() - started > 300000 )
            {
                Stop();
                message = "Startup timed out. Check the server log.";
            }
        }
    }

    void Finish()
    {
        pendingSlot.clear();
        reconnect = false;
        if( process )
        {
            Stop();
            WaitForSingleObject( process.get(), INFINITE );
            Poll();
        }
        if( enabled ) winrt::uninit_apartment();
    }
}
