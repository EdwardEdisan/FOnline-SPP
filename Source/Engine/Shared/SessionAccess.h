#pragma once

#include <atomic>
#include <string>

namespace SessionAccess
{
    // Host byte order. Zero means the game listener stays on loopback.
    inline unsigned guestAddress = 0;
    inline std::atomic_bool closing { false };
    inline constexpr char shutdownNotice[] = "The host is ending this session. The server will save and disconnect everyone in 5 seconds.";

    inline unsigned ParseGuest( const std::string& text )
    {
        unsigned address = 0;
        size_t i = 0;
        for( int part = 0; part < 4; ++part )
        {
            if( part && (i == text.size() || text[i++] != '.') ) return 0;
            const size_t first = i;
            unsigned value = 0;
            while( i < text.size() && text[i] >= '0' && text[i] <= '9' )
            {
                value = value * 10 + (text[i++] - '0');
                if( value > 255 || (i - first > 1 && text[first] == '0') ) return 0;
            }
            if( i == first ) return 0;
            address = (address << 8) | value;
        }
        if( i != text.size() ) return 0;
        if( (address >> 24) == 10 || (address >> 20) == 0xAC1 || (address >> 16) == 0xC0A8 )
            return address;
        return 0;
    }

    inline bool Allows( unsigned address )
    {
        return !closing && (address == 0x7F000001 || (guestAddress && address == guestAddress));
    }
}
