#pragma once

#include <windows.h>
#include "SandboxSettings.h"

// One client and one local server. Interlocked state changes publish the
// payload before the peer reads it. No shared pointers or gameplay traffic.
namespace Sandbox
{
    enum Status : LONG { Waiting, Ready, Requested, Saved, Rejected, SaveWorldRequested, WorldSaved, WorldRejected, QuickRequested };
    struct Exchange
    {
        volatile LONG status;
        char slot[48];
        unsigned mode, seconds;
        unsigned requestedMode, requestedSeconds;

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
            auto name = prefix + L"-sandbox";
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
