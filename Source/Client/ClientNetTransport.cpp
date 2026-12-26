#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "Log.h"
#include "MsgStr.h"
#include "NetProtocol.h"
#include "Network.h"
#include "Text.h"
#include "Thread.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void* zlib_alloc_( void* opaque [[maybe_unused]], unsigned int items, unsigned int size ) { return calloc( items, size ); }
void  zlib_free_( void* opaque [[maybe_unused]], void* address )                          { free( address ); }

bool FOClient::InitNet()
{
    WriteLog( "Network init...\n" );
    IsConnected = false;

    #ifdef FO_WINDOWS
    WSADATA wsa;
    if( WSAStartup( MAKEWORD( 2, 2 ), &wsa ) )
    {
        WriteLog( "WSAStartup error<%s>.\n", GetLastSocketError() );
        return false;
    }
    #endif

    {
        if( !FillSockAddr( SockAddr, GameOpt.Host.c_str(), GameOpt.Port ) )
            return false;
        if( GameOpt.ProxyType && !FillSockAddr( ProxyAddr, GameOpt.ProxyHost.c_str(), GameOpt.ProxyPort ) )
            return false;
    }

    if( !NetConnect() )
        return false;
    IsConnected = true;
    WriteLog( "Network init successful.\n" );
    return true;
}

bool FOClient::FillSockAddr( sockaddr_in& saddr, const char* host, uint port )
{
    if( port > UINT16_MAX )
    {
        WriteLogF( _FUNC_, " - Invalid port<%u>.\n", port );
        return false;
    }
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons( static_cast<uint16>( port ) );
    if( inet_pton( AF_INET, host, &saddr.sin_addr ) != 1 )
    {
        addrinfo hints = {};
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        addrinfo* addresses = NULL;
        if( getaddrinfo( host, NULL, &hints, &addresses ) != 0 )
        {
            WriteLogF( _FUNC_, " - Can't resolve remote host<%s>, error<%s>.", host, GetLastSocketError() );
            return false;
        }

        saddr.sin_addr = reinterpret_cast<sockaddr_in*>( addresses->ai_addr )->sin_addr;
        freeaddrinfo( addresses );
    }
    return true;
}

bool FOClient::NetConnect()
{
    WriteLog( "Connecting to server<%s:%d>.\n", GameOpt.Host.c_str(), GameOpt.Port );

    Bin.SetEncryptKey( 0 );
    Bout.SetEncryptKey( 0 );

    #ifdef FO_WINDOWS
    if( (Sock = WSASocketW( AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, 0 ) ) == INVALID_SOCKET )
    #else
    if( (Sock = socket( AF_INET, SOCK_STREAM, 0 ) ) == INVALID_SOCKET )
    #endif
    {
        WriteLog( "Create socket error<%s>.\n", GetLastSocketError() );
        return false;
    }

    // Nagle
    #ifdef FO_WINDOWS
    if( GameOpt.DisableTcpNagle )
    {
        int optval = 1;
        if( setsockopt( Sock, IPPROTO_TCP, TCP_NODELAY, (char*)&optval, sizeof(optval) ) )
            WriteLog( "Can't set TCP_NODELAY (disable Nagle) to socket, error<%s>.\n", WSAGetLastError() );
    }
    #endif

    // Direct connect
    if( !GameOpt.ProxyType )
    {
        if( connect( Sock, (sockaddr*)&SockAddr, sizeof(sockaddr_in) ) )
        {
            WriteLog( "Can't connect to game server, error<%s>.\n", GetLastSocketError() );
            return false;
        }
    }
    // Proxy connect
    else
    {
        if( connect( Sock, (sockaddr*)&ProxyAddr, sizeof(sockaddr_in) ) )
        {
            WriteLog( "Can't connect to proxy server, error<%s>.\n", GetLastSocketError() );
            return false;
        }

// ==========================================
        #define SEND_RECV                                      \
            do {                                               \
                if( !NetOutput() )                             \
                {                                              \
                    WriteLog( "Net output error.\n" );         \
                    return false;                              \
                }                                              \
                uint tick = Timer::FastTick();                 \
                while( true )                                  \
                {                                              \
                    int receive = NetInput( false );           \
                    if( receive > 0 )                          \
                        break;                                 \
                    if( receive < 0 )                          \
                    {                                          \
                        WriteLog( "Net input error.\n" );      \
                        return false;                          \
                    }                                          \
                    if( Timer::FastTick() - tick > 10000 )     \
                    {                                          \
                        WriteLog( "Proxy answer timeout.\n" ); \
                        return false;                          \
                    }                                          \
                    Thread::Sleep( 1 );                        \
                }                                              \
            }                                                  \
            while( 0 )
// ==========================================

        uint8 b1, b2;
        Bin.Reset();
        Bout.Reset();
        // Authentication
        if( GameOpt.ProxyType == PROXY_SOCKS4 )
        {
            // Connect
            Bout << uint8( 4 );           // Socks version
            Bout << uint8( 1 );           // Connect command
            Bout << uint16( SockAddr.sin_port );
            Bout << uint( SockAddr.sin_addr.s_addr );
            Bout << uint8( 0 );
            SEND_RECV;
            Bin >> b1;             // Null byte
            Bin >> b2;             // Answer code
            if( b2 != 0x5A )
            {
                switch( b2 )
                {
                    case 0x5B:
                        WriteLog( "Proxy connection error, request rejected or failed.\n" );
                        break;
                    case 0x5C:
                        WriteLog( "Proxy connection error, request failed because client is not running identd (or not reachable from the server).\n" );
                        break;
                    case 0x5D:
                        WriteLog( "Proxy connection error, request failed because client's identd could not confirm the user ID string in the request.\n" );
                        break;
                    default:
                        WriteLog( "Proxy connection error, Unknown error<%u>.\n", b2 );
                        break;
                }
                return false;
            }
        }
        else if( GameOpt.ProxyType == PROXY_SOCKS5 )
        {
            Bout << uint8( 5 );                                                                // Socks version
            Bout << uint8( 1 );                                                                // Count methods
            Bout << uint8( 2 );                                                                // Method
            SEND_RECV;
            Bin >> b1;                                                                         // Socks version
            Bin >> b2;                                                                         // Method
            if( b2 == 2 )                                                                      // User/Password
            {
                Bout << uint8( 1 );                                                            // Subnegotiation version
                Bout << uint8( GameOpt.ProxyUser.length() );                                   // Name length
                Bout.Push( GameOpt.ProxyUser.c_str(), (uint)GameOpt.ProxyUser.length() );      // Name
                Bout << uint8( GameOpt.ProxyPass.length() );                                   // Pass length
                Bout.Push( GameOpt.ProxyPass.c_str(), (uint)GameOpt.ProxyPass.length() );      // Pass
                SEND_RECV;
                Bin >> b1;                                                                     // Subnegotiation version
                Bin >> b2;                                                                     // Status
                if( b2 != 0 )
                {
                    WriteLog( "Invalid proxy user or password.\n" );
                    return false;
                }
            }
            else if( b2 != 0 )         // Other authorization
            {
                WriteLog( "Socks server connect fail.\n" );
                return false;
            }
            // Connect
            Bout << uint8( 5 );           // Socks version
            Bout << uint8( 1 );           // Connect command
            Bout << uint8( 0 );           // Reserved
            Bout << uint8( 1 );           // IP v4 address
            Bout << uint( SockAddr.sin_addr.s_addr );
            Bout << uint16( SockAddr.sin_port );
            SEND_RECV;
            Bin >> b1;             // Socks version
            Bin >> b2;             // Answer code
            if( b2 != 0 )
            {
                switch( b2 )
                {
                    case 1:
                        WriteLog( "Proxy connection error, SOCKS-server error.\n" );
                        break;
                    case 2:
                        WriteLog( "Proxy connection error, connections fail by proxy rules.\n" );
                        break;
                    case 3:
                        WriteLog( "Proxy connection error, network is not aviable.\n" );
                        break;
                    case 4:
                        WriteLog( "Proxy connection error, host is not aviable.\n" );
                        break;
                    case 5:
                        WriteLog( "Proxy connection error, connection denied.\n" );
                        break;
                    case 6:
                        WriteLog( "Proxy connection error, TTL expired.\n" );
                        break;
                    case 7:
                        WriteLog( "Proxy connection error, command not supported.\n" );
                        break;
                    case 8:
                        WriteLog( "Proxy connection error, address type not supported.\n" );
                        break;
                    default:
                        WriteLog( "Proxy connection error, unknown error<%u>.\n", b2 );
                        break;
                }
                return false;
            }
        }
        else if( GameOpt.ProxyType == PROXY_HTTP )
        {
            char* buf = (char*)Str::FormatBuf( "CONNECT %s:%d HTTP/1.0\r\n\r\n", FormatIPv4( SockAddr.sin_addr ), GameOpt.Port );
            Bout.Push( buf, Str::Length( buf ) );
            SEND_RECV;
            buf = Bin.GetCurData();
            /*if(strstr(buf," 407 "))
               {
                    char* buf=(char*)Str::FormatBuf("CONNECT %s:%d HTTP/1.0\r\nProxy-authorization: basic \r\n\r\n",FormatIPv4(SockAddr.sin_addr),OptPort);
                    Bout.Push(buf,strlen(buf));
                    SEND_RECV;
                    buf=Bin.GetCurData();
               }*/
            if( !Str::Substring( buf, " 200 " ) )
            {
                WriteLog( "Proxy connection error, receive message<%s>.\n", buf );
                return false;
            }
        }
        else
        {
            WriteLog( "Unknown proxy type<%u>.\n", GameOpt.ProxyType );
            return false;
        }

        Bin.Reset();
        Bout.Reset();
    }

    WriteLog( "Connecting successful.\n" );

    ZStream.zalloc = zlib_alloc_;
    ZStream.zfree = zlib_free_;
    ZStream.opaque = NULL;
    if( inflateInit( &ZStream ) != Z_OK )
    {
        WriteLog( "ZStream InflateInit error.\n" );
        return false;
    }
    ZStreamOk = true;

    return true;
}

void FOClient::NetDisconnect()
{
    WriteLog( "Disconnect.\n" );

    if( ZStreamOk )
        inflateEnd( &ZStream );
    ZStreamOk = false;
    if( Sock != INVALID_SOCKET )
        closesocket( Sock );
    Sock = INVALID_SOCKET;
    IsConnected = false;

    WriteLog( "Traffic: send<%u>, receive<%u>, whole<%u>, receive real<%u>.\n",
              BytesSend, BytesReceive, BytesReceive + BytesSend, BytesRealReceive );

    SetCurMode( CURSOR_DEFAULT );
    HexMngr.UnloadMap();
    ClearCritters();
    QuestMngr.Finish();
    Bin.Reset();
    Bout.Reset();
    Bin.SetEncryptKey( 0 );
    Bout.SetEncryptKey( 0 );
    WriteLog( "Disconnect success.\n" );
}

void FOClient::ParseSocket()
{
    if( Sock == INVALID_SOCKET )
        return;

    if( NetInput( true ) < 0 )
    {
        IsConnected = false;
    }
    else
    {
        NetProcess();

        if( GameOpt.HelpInfo && Bout.IsEmpty() && !PingTick && GameOpt.PingPeriod && Timer::FastTick() >= PingCallTick )
        {
            Net_SendPing( PING_PING );
            PingTick = Timer::FastTick();
        }

        NetOutput();
    }

	if (!IsConnected) {
		WriteLog("DC: FOClient::ParseSocket()");
		NetDisconnect();
	}
}

static int SelectNfds( SOCKET socket )
{
    #ifdef FO_WINDOWS
    (void)socket;
    return 0; // Winsock ignores nfds. SOCKET is pointer-sized.
    #else
    return socket + 1;
    #endif
}

bool FOClient::NetOutput()
{
    if( Bout.IsEmpty() )
        return true;

    timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 0;
    FD_ZERO( &SockSet );
    FD_ZERO( &SockSetErr );
    FD_SET( Sock, &SockSet );
    FD_SET( Sock, &SockSetErr );
    if( select( SelectNfds( Sock ), NULL, &SockSet, &SockSetErr, &tv ) == SOCKET_ERROR )
        WriteLogF( _FUNC_, " - Select error<%s>.\n", GetLastSocketError() );
    if( FD_ISSET( Sock, &SockSetErr ) )
        WriteLogF( _FUNC_, " - Socket error.\n" );
    if( !FD_ISSET( Sock, &SockSet ) )
        return true;

    int tosend = Bout.GetEndPos();
    int sendpos = 0;
    while( sendpos < tosend )
    {
        #ifdef FO_WINDOWS
        DWORD  len;
        WSABUF buf;
        buf.buf = Bout.GetData() + sendpos;
        buf.len = tosend - sendpos;
        if( WSASend( Sock, &buf, 1, &len, 0, NULL, NULL ) == SOCKET_ERROR || len == 0 )
        #else
        int len = send( Sock, Bout.GetData() + sendpos, tosend - sendpos, 0 );
        if( len <= 0 )
        #endif
        {
            WriteLogF( _FUNC_, " - Socket error while send to server, error<%s>.\n", GetLastSocketError() );
            IsConnected = false;
            return false;
        }
        sendpos += len;
        BytesSend += len;
    }

    Bout.Reset();
    return true;
}

int FOClient::NetInput( bool unpack )
{
    timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 0;
    FD_ZERO( &SockSet );
    FD_ZERO( &SockSetErr );
    FD_SET( Sock, &SockSet );
    FD_SET( Sock, &SockSetErr );
    if( select( SelectNfds( Sock ), &SockSet, NULL, &SockSetErr, &tv ) == SOCKET_ERROR )
        WriteLogF( _FUNC_, " - Select error<%s>.\n", GetLastSocketError() );
    if( FD_ISSET( Sock, &SockSetErr ) )
        WriteLogF( _FUNC_, " - Socket error.\n" );
    if( !FD_ISSET( Sock, &SockSet ) )
        return 0;

    #ifdef FO_WINDOWS
    DWORD  len;
    DWORD  flags = 0;
    WSABUF buf;
    buf.buf = ComBuf;
    buf.len = ComLen;
    if( WSARecv( Sock, &buf, 1, &len, &flags, NULL, NULL ) == SOCKET_ERROR )
    #else
    int len = recv( Sock, ComBuf, ComLen, 0 );
    if( len < 0 )
    #endif
    {
        WriteLogF( _FUNC_, " - Socket error while receive from server, error<%s>.\n", GetLastSocketError() );
        return -1;
    }
    if( len == 0 )
    {
        WriteLogF( _FUNC_, " - Socket is closed.\n" );
        return -2;
    }

    uint pos = len;
    while( pos == ComLen )
    {
        uint  newcomlen = (ComLen << 1);
        char* combuf = new char[newcomlen];
        memcpy( combuf, ComBuf, ComLen );
        SAFEDELA( ComBuf );
        ComBuf = combuf;
        ComLen = newcomlen;

        #ifdef FO_WINDOWS
        flags = 0;
        buf.buf = ComBuf + pos;
        buf.len = ComLen - pos;
        if( WSARecv( Sock, &buf, 1, &len, &flags, NULL, NULL ) == SOCKET_ERROR )
        #else
        int len = recv( Sock, ComBuf + pos, ComLen - pos, 0 );
        if( len < 0 )
        #endif
        {
            WriteLogF( _FUNC_, " - Socket error (2) while receive from server, error<%s>.\n", GetLastSocketError() );
            return -1;
        }
        if( len == 0 )
        {
            WriteLogF( _FUNC_, " - Socket is closed (2).\n" );
            return -2;
        }

        pos += len;
    }

    Bin.Refresh();
    uint old_pos = Bin.GetEndPos();     // Fix position

    if( unpack && !GameOpt.DisableZlibCompression )
    {
        ZStream.next_in = (uint8*)ComBuf;
        ZStream.avail_in = pos;
        ZStream.next_out = (uint8*)Bin.GetData() + Bin.GetEndPos();
        ZStream.avail_out = Bin.GetLen() - Bin.GetEndPos();

        if( inflate( &ZStream, Z_SYNC_FLUSH ) != Z_OK )
        {
            WriteLogF( _FUNC_, " - ZStream Inflate error.\n" );
            return -3;
        }

        Bin.SetEndPos( Bin.GetLen() - ZStream.avail_out );

        while( ZStream.avail_in )
        {
            if( !Bin.GrowBuf( 2048 ) )
                return -4;

            ZStream.next_out = (uint8*)Bin.GetData() + Bin.GetEndPos();
            ZStream.avail_out = Bin.GetLen() - Bin.GetEndPos();

            if( inflate( &ZStream, Z_SYNC_FLUSH ) != Z_OK )
            {
                WriteLogF( _FUNC_, " - ZStream Inflate continue error.\n" );
                return -4;
            }

            Bin.SetEndPos( Bin.GetLen() - ZStream.avail_out );
        }
    }
    else
    {
        Bin.Push( ComBuf, pos, true );
    }

    BytesReceive += pos;
    BytesRealReceive += Bin.GetEndPos() - old_pos;
    return Bin.GetEndPos() - old_pos;
}
