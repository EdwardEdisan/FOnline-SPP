#pragma once
#include "BufferManager.h"
#include "NetProtocol.h"
#include <cstring>

// Exercise the actual server operators without opening sockets or loading a world.
static bool CheckBuffersX64()
{
    constexpr unsigned char expected[] = {
        0x34, 0x12, 0x78, 0x56, 0x34, 0x12, 0xfe, 0xff, 0xfd, 0xff, 0xff, 0xff, 1
    };
    for( uint offset = 0; offset < 8; ++offset )
    {
        BufferManager buf( 0 );
        char padding[8] = {};
        buf.Push( padding, offset );
        buf << uint16( 0x1234 ) << 0x12345678u << short( -2 ) << -3 << true;
        if( buf.IsError() || buf.GetEndPos() != offset + sizeof(expected) ||
            std::memcmp( buf.GetData() + offset, expected, sizeof(expected) ) != 0 )
            return false;
        buf.Pop( padding, offset );
        uint16 a = 0;
        uint b = 0;
        short c = 0;
        int d = 0;
        bool e = false;
        buf >> a >> b >> c >> d >> e;
        if( buf.IsError() || !buf.IsEmpty() || a != 0x1234 || b != 0x12345678u || c != -2 || d != -3 || !e )
            return false;

        char src[16] = {}, dest[16] = {}, mask[16] = {};
        for( uint i = 0; i < 8; ++i )
        {
            src[offset + i] = static_cast<char>( 32 + i );
            mask[offset + i] = 15;
        }
        buf.Push( src + offset, mask + offset, 8 );
        buf.Pop( dest + offset, 8 );
        for( int i = 0; i < 8; ++i )
            if( dest[offset + i] != i )
                return false;
        buf << 0x11223344u;
        buf.Push( src + offset, 8 );
        buf.Cut( 4 );
        buf.Pop( dest + offset, 8 );
        if( std::memcmp( src + offset, dest + offset, 8 ) != 0 )
            return false;
        if( buf.IsError() || !buf.IsEmpty() || buf.IsHaveSize( UINT_MAX ) )
            return false;
    }

    BufferManager packet;
    packet << uint8( 0 ) << uint( NETMSG_SEND_TEXT ) << 12u;
    packet.MoveReadPos( 1 );
    if( packet.NeedProcess() )
        return false;
    packet << 1u;
    if( !packet.NeedProcess() )
        return false;
    uint msg = 0;
    packet >> msg;
    packet.SkipMsg( msg );
    if( !packet.IsEmpty() || packet.IsError() )
        return false;

    BufferManager limit;
    limit << 1u;
    return !limit.GrowBuf( UINT_MAX ) && limit.IsError() && limit.GetEndPos() == sizeof(uint);
}
