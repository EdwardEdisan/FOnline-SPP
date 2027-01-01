#pragma once

#include <windows.h>
#include "SandboxSettings.h"
#include "RestOptions.h"

// One client and one local server. Interlocked state changes publish the
// payload before the peer reads it. No shared pointers or gameplay traffic.
namespace Sandbox
{
    enum Status : LONG { Waiting, Ready, Requested, Saved, Rejected, SaveWorldRequested, WorldSaved, WorldRejected, QuickRequested, AutoRequested, AutoSaved, AutoRejected, DeleteRequested, Deleted, DeleteRejected };
    struct Exchange
    {
        volatile LONG status;
        // Independent of slot and settings requests so saves can run while paused.
        volatile LONG pauseRequested, pauseApplied;
        char slot[49];
        char target[49], title[129];
        unsigned mode, seconds;
        unsigned requestedMode, requestedSeconds;
        Autosave policy, requestedPolicy;
        volatile LONG restState, restElapsed;
        int restOption;
        LONG RestState() { return InterlockedCompareExchange( &restState, 0, 0 ); }
        void RestStatus( Rest::State value ) { InterlockedExchange( &restState, value ); }

        LONG State() { return InterlockedCompareExchange( &status, Waiting, Waiting ); }
        void Publish( Status next ) { InterlockedExchange( &status, next ); }
    };

    class Channel
    {
        HANDLE handle = nullptr;
    public:
        Exchange* data = nullptr;
        Channel() = default;
        Channel( const Channel& ) = delete;
        Channel& operator=( const Channel& ) = delete;
        ~Channel() { Close(); }
        void Close()
        {
            if( data ) UnmapViewOfFile( data );
            if( handle ) CloseHandle( handle );
            data = nullptr;
            handle = nullptr;
        }
        bool Open( const std::wstring& prefix, bool create )
        {
            Close();
            auto name = prefix + L"-sandbox-v2";
            if( create )
            {
                handle = CreateFileMappingW( INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Exchange), name.c_str() );
                if( handle && GetLastError() == ERROR_ALREADY_EXISTS ) Close();
            }
            else
                handle = OpenFileMappingW( FILE_MAP_WRITE, FALSE, name.c_str() );
            if( handle ) data = static_cast<Exchange*>( MapViewOfFile( handle, FILE_MAP_WRITE, 0, 0, sizeof(Exchange) ) );
            return data != nullptr;
        }
    };

    inline Autosave ReadAutosave( const std::filesystem::path& root )
    {
        const auto path = std::filesystem::absolute( root / "autosave.ini" );
        auto read = [&]( const wchar_t* key, unsigned fallback, unsigned maximum ) {
            wchar_t value[32] {};
            const auto size = GetPrivateProfileStringW( L"Slots", key, L"", value, 32, path.c_str() );
            if( !size || size > 6 || wcsspn( value, L"0123456789" ) != size ) return fallback;
            const unsigned n = wcstoul( value, nullptr, 10 );
            return n <= maximum ? n : fallback;
        };
        return { read( L"IntervalSeconds", 600, 86400 ), read( L"AutoKeep", 3, 100 ),
                 read( L"QuickKeep", 3, 100 ), read( L"OnLocationChange", 1, 1 ) };
    }

    inline bool SaveAutosave( const std::filesystem::path& root, const Autosave& value )
    {
        if( !value.Valid() ) return false;
        const auto path = std::filesystem::absolute( root / "autosave.ini" );
        const auto temp = path.wstring() + L".tmp";
        // Preserve unrelated sections and publish all four settings together.
        if( !CopyFileW( path.c_str(), temp.c_str(), TRUE ) )
        {
            if( GetLastError() != ERROR_FILE_NOT_FOUND ) return false;
            HANDLE file = CreateFileW( temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr );
            if( file == INVALID_HANDLE_VALUE ) return false;
            CloseHandle( file );
        }
        auto write = [&]( const wchar_t* key, unsigned n ) {
            return WritePrivateProfileStringW( L"Slots", key, std::to_wstring( n ).c_str(), temp.c_str() );
        };
        if( write( L"IntervalSeconds", value.interval ) && write( L"AutoKeep", value.autoKeep ) &&
            write( L"QuickKeep", value.quickKeep ) && write( L"OnLocationChange", value.transitions ) &&
            MoveFileExW( temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH ) ) return true;
        DeleteFileW( temp.c_str() );
        return false;
    }

    inline bool Save( const std::filesystem::path& root, const Rules& rules )
    {
        const auto temp = root / L"sandbox.cfg.tmp";
        const auto config = root / L"sandbox.cfg";
        const auto bytes = Encode( rules );
        HANDLE file = CreateFileW( temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr );
        if( file == INVALID_HANDLE_VALUE ) return false;
        DWORD written = 0;
        const bool ok = WriteFile( file, bytes.data(), static_cast<DWORD>( bytes.size() ), &written, nullptr ) &&
                        written == bytes.size() && FlushFileBuffers( file );
        CloseHandle( file );
        if( ok && MoveFileExW( temp.c_str(), config.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH ) )
            return true;
        DeleteFileW( temp.c_str() );
        return false;
    }
}
