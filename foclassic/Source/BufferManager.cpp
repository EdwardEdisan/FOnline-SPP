#include "Core.h"

#include "BufferManager.h"
#include "Debugger.h"
#include "NetProtocol.h"
#include "Log.h"
#include "Random.h"

#include <cstring>
#include <type_traits>

namespace
{
    // Packet fields may start at any byte offset. Preserve native byte order.
    template<typename T>
    T LoadField( const char* src )
    {
        static_assert( std::is_integral_v<T> );
        T value;
        std::memcpy( &value, src, sizeof(value) );
        return value;
    }

    template<typename T>
    void StoreField( char* dest, T value )
    {
        static_assert( std::is_integral_v<T> );
        std::memcpy( dest, &value, sizeof(value) );
    }
}

#define NET_BUFFER_SIZE    (2048)

BufferManager::BufferManager()
{
    MEMORY_PROCESS( MEMORY_NET_BUFFER, NET_BUFFER_SIZE + sizeof(BufferManager) );
    bufLen = NET_BUFFER_SIZE;
    bufEndPos = 0;
    bufReadPos = 0;
    bufData = new char[bufLen];
    encryptActive = false;
    isError = false;
}

BufferManager::BufferManager( uint alen )
{
    MEMORY_PROCESS( MEMORY_NET_BUFFER, alen + sizeof(BufferManager) );
    bufLen = alen;
    bufEndPos = 0;
    bufReadPos = 0;
    bufData = new char[bufLen];
    encryptActive = false;
    isError = false;
}

BufferManager::BufferManager( const BufferManager& r ) : BufferManager( r.bufLen )
{
    *this = r;
}

BufferManager& BufferManager::operator=( const BufferManager& r )
{
    if( this == &r )
        return *this;
    if( bufLen != r.bufLen )
    {
        char* replacement = new char[r.bufLen];
        SAFEDELA( bufData );
        bufData = replacement;
    }
    MEMORY_PROCESS( MEMORY_NET_BUFFER, -(int)bufLen );
    MEMORY_PROCESS( MEMORY_NET_BUFFER, r.bufLen );
    isError = r.isError;
    bufLen = r.bufLen;
    bufEndPos = r.bufEndPos;
    bufReadPos = r.bufReadPos;
    memcpy( bufData, r.bufData, bufLen );
    encryptActive = r.encryptActive;
    encryptKeyPos = r.encryptKeyPos;
    memcpy( encryptKeys, r.encryptKeys, sizeof(encryptKeys) );
    return *this;
}

BufferManager::~BufferManager()
{
    MEMORY_PROCESS( MEMORY_NET_BUFFER, -(int)(bufLen + sizeof(BufferManager) ) );
    SAFEDELA( bufData );
}

void BufferManager::SetEncryptKey( uint seed )
{
    if( !seed )
    {
        encryptActive = false;
        return;
    }

    Randomizer rnd( seed );
    for( int i = 0; i < CRYPT_KEYS_COUNT; i++ )
        encryptKeys[i] = (rnd.Random( 0x1000, 0xFFFF ) | rnd.Random( 0x1000, 0xFFFF ) );
    encryptKeyPos = 0;
    encryptActive = true;
}

void BufferManager::Lock()
{
    bufLocker.Lock();
}

void BufferManager::Unlock()
{
    bufLocker.Unlock();
}

void BufferManager::Refresh()
{
    if( isError )
        return;
    if( bufReadPos > bufEndPos )
    {
        isError = true;
        WriteLogF( _FUNC_, " - Error!\n" );
        return;
    }
    if( bufReadPos )
    {
        for( uint i = bufReadPos; i < bufEndPos; i++ )
            bufData[i - bufReadPos] = bufData[i];
        bufEndPos -= bufReadPos;
        bufReadPos = 0;
    }
}

void BufferManager::Reset()
{
    bufEndPos = 0;
    bufReadPos = 0;
    if( bufLen > NET_BUFFER_SIZE )
    {
        char* replacement = new char[NET_BUFFER_SIZE];
        MEMORY_PROCESS( MEMORY_NET_BUFFER, -(int)bufLen );
        MEMORY_PROCESS( MEMORY_NET_BUFFER, NET_BUFFER_SIZE );
        bufLen = NET_BUFFER_SIZE;
        SAFEDELA( bufData );
        bufData = replacement;
    }
}

void BufferManager::LockReset()
{
    Lock();
    Reset();
    Unlock();
}

bool BufferManager::GrowBuf( uint len )
{
    if( isError )
        return false;
    // Keep one spare byte and validate the sum before narrowing to the 32-bit cursor.
    const size_t required = static_cast<size_t>( bufEndPos ) + len + 1;
    if( required > UINT_MAX || bufEndPos > bufLen )
    {
        isError = true;
        return false;
    }
    if( required <= bufLen )
        return true;

    size_t capacity = bufLen ? bufLen : 1;
    while( capacity < required )
        capacity *= 2;
    const uint new_len = static_cast<uint>( MIN( capacity, UINT_MAX ) );
    char* new_buf = new char[new_len];
    memcpy( new_buf, bufData, bufEndPos );
    SAFEDELA( bufData );
    MEMORY_PROCESS( MEMORY_NET_BUFFER, new_len - bufLen );
    bufLen = new_len;
    bufData = new_buf;
    return true;
}

void BufferManager::Push( const char* buf, uint len, bool no_crypt /* = false */ )
{
    if( !len || !GrowBuf( len ) )
        return;
    CopyBuf( buf, bufData + bufEndPos, NULL, no_crypt ? 0 : EncryptKey( len ), len );
    bufEndPos += len;
}

void BufferManager::Push( const char* buf, const char* mask, uint len )
{
    if( !len || !mask || !GrowBuf( len ) )
        return;
    CopyBuf( buf, bufData + bufEndPos, mask, EncryptKey( len ), len );
    bufEndPos += len;
}

void BufferManager::Pop( char* buf, uint len )
{
    if( isError || !len )
        return;
    if( !IsHaveSize( len ) )
    {
        isError = true;
        WriteLogF( _FUNC_, " - Error!\n" );
        return;
    }
    CopyBuf( bufData + bufReadPos, buf, NULL, EncryptKey( len ), len );
    bufReadPos += len;
}

void BufferManager::Cut( uint len )
{
    if( isError || !len )
        return;
    if( !IsHaveSize( len ) )
    {
        isError = true;
        WriteLogF( _FUNC_, " - Error!\n" );
        return;
    }
    char* buf = bufData + bufReadPos;
    std::memmove( buf, buf + len, bufEndPos - bufReadPos - len );
    bufEndPos -= len;
}

void BufferManager::CopyBuf( const char* from, char* to, const char* mask, uint crypt_key, uint len )
{
    if( mask )
    {
        if( len % sizeof(size_t) )
            for( uint i = 0; i < len; i++, to++, from++, mask++ )
                *to = static_cast<char>( (*from & *mask) ^ crypt_key );
        else
            for( uint i = 0, j = sizeof(size_t); i < len; i += j, to += j, from += j, mask += j )
                StoreField<size_t>( to, (LoadField<size_t>( from ) & LoadField<size_t>( mask )) ^ crypt_key );
    }
    else
    {
        if( len % sizeof(size_t) )
            for( uint i = 0; i < len; i++, to++, from++ )
                *to = static_cast<char>( *from ^ crypt_key );
        else
            for( uint i = 0, j = sizeof(size_t); i < len; i += j, to += j, from += j )
                StoreField<size_t>( to, LoadField<size_t>( from ) ^ crypt_key );
    }
}

BufferManager& BufferManager::operator<<( uint i )
{
    if( !GrowBuf( 4 ) )
        return *this;
    StoreField<uint>( bufData + bufEndPos, i ^ EncryptKey( 4 ) );
    bufEndPos += 4;
    return *this;
}

BufferManager& BufferManager::operator>>( uint& i )
{
    if( isError )
        return *this;
    if( !IsHaveSize( 4 ) )
    {
        isError = true;
        WriteLogF( _FUNC_, " - Error!\n" );
        return *this;
    }
    i = LoadField<uint>( bufData + bufReadPos ) ^ EncryptKey( 4 );
    bufReadPos += 4;
    return *this;
}

BufferManager& BufferManager::operator<<( int i )
{
    if( !GrowBuf( 4 ) )
        return *this;
    StoreField<int>( bufData + bufEndPos, i ^ EncryptKey( 4 ) );
    bufEndPos += 4;
    return *this;
}

BufferManager& BufferManager::operator>>( int& i )
{
    if( isError )
        return *this;
    if( !IsHaveSize( 4 ) )
    {
        isError = true;
        WriteLogF( _FUNC_, " - Error!\n" );
        return *this;
    }
    i = LoadField<int>( bufData + bufReadPos ) ^ EncryptKey( 4 );
    bufReadPos += 4;
    return *this;
}

BufferManager& BufferManager::operator<<( uint16 i )
{
    if( !GrowBuf( 2 ) )
        return *this;
    StoreField<uint16>( bufData + bufEndPos, static_cast<uint16>( i ^ EncryptKey( 2 ) ) );
    bufEndPos += 2;
    return *this;
}

BufferManager& BufferManager::operator>>( uint16& i )
{
    if( isError )
        return *this;
    if( !IsHaveSize( 2 ) )
    {
        isError = true;
        WriteLogF( _FUNC_, " - Error!\n" );
        return *this;
    }
    i = static_cast<uint16>( LoadField<uint16>( bufData + bufReadPos ) ^ EncryptKey( 2 ) );
    bufReadPos += 2;
    return *this;
}

BufferManager& BufferManager::operator<<( short i )
{
    if( !GrowBuf( 2 ) )
        return *this;
    StoreField<short>( bufData + bufEndPos, static_cast<short>( i ^ EncryptKey( 2 ) ) );
    bufEndPos += 2;
    return *this;
}

BufferManager& BufferManager::operator>>( short& i )
{
    if( isError )
        return *this;
    if( !IsHaveSize( 2 ) )
    {
        isError = true;
        WriteLogF( _FUNC_, " - Error!\n" );
        return *this;
    }
    i = static_cast<short>( LoadField<short>( bufData + bufReadPos ) ^ EncryptKey( 2 ) );
    bufReadPos += 2;
    return *this;
}

BufferManager& BufferManager::operator<<( uint8 i )
{
    if( !GrowBuf( 1 ) )
        return *this;
    StoreField<uint8>( bufData + bufEndPos, static_cast<uint8>( i ^ EncryptKey( 1 ) ) );
    bufEndPos += 1;
    return *this;
}

BufferManager& BufferManager::operator>>( uint8& i )
{
    if( isError )
        return *this;
    if( !IsHaveSize( 1 ) )
    {
        isError = true;
        WriteLogF( _FUNC_, " - Error!\n" );
        return *this;
    }
    i = static_cast<uint8>( LoadField<uint8>( bufData + bufReadPos ) ^ EncryptKey( 1 ) );
    bufReadPos += 1;
    return *this;
}

BufferManager& BufferManager::operator<<( char i )
{
    if( !GrowBuf( 1 ) )
        return *this;
    StoreField<char>( bufData + bufEndPos, static_cast<char>( i ^ EncryptKey( 1 ) ) );
    bufEndPos += 1;
    return *this;
}

BufferManager& BufferManager::operator>>( char& i )
{
    if( isError )
        return *this;
    if( !IsHaveSize( 1 ) )
    {
        isError = true;
        WriteLogF( _FUNC_, " - Error!\n" );
        return *this;
    }
    i = static_cast<char>( LoadField<char>( bufData + bufReadPos ) ^ EncryptKey( 1 ) );
    bufReadPos += 1;
    return *this;
}

BufferManager& BufferManager::operator<<( bool i )
{
    if( !GrowBuf( 1 ) )
        return *this;
    StoreField<uint8>( bufData + bufEndPos, (i ? 1 : 0) ^ (EncryptKey( 1 ) & 0xFF) );
    bufEndPos += 1;
    return *this;
}

BufferManager& BufferManager::operator>>( bool& i )
{
    if( isError )
        return *this;
    if( !IsHaveSize( 1 ) )
    {
        isError = true;
        WriteLogF( _FUNC_, " - Error!\n" );
        return *this;
    }
    i = ( (LoadField<uint8>( bufData + bufReadPos ) ^ (EncryptKey( 1 ) & 0xFF) ) ? true : false );
    bufReadPos += 1;
    return *this;
}


#if defined (FOCLASSIC_CLIENT)
bool BufferManager::NeedProcessRaw()
{
    if( !IsHaveSize( sizeof(uint) ) )
        return false;
    uint msg = LoadField<uint>( bufData + bufReadPos );

    return msg == NETRAW_HEADER;
}
#endif

#if (defined (FOCLASSIC_SERVER) ) || (defined (FOCLASSIC_CLIENT) )
bool BufferManager::NeedProcess()
{
    if( !IsHaveSize( sizeof(uint) ) )
        return false;
    uint msg = LoadField<uint>( bufData + bufReadPos ) ^ EncryptKey( 0 );

    // Known size
    switch( msg )
    {
        case 0xFFFFFFFF:
            return true;                                                             // Ping
        case NETMSG_LOGIN:
            return IsHaveSize( NETMSG_LOGIN_SIZE );
        case NETMSG_LOGIN_SUCCESS:
            return IsHaveSize( NETMSG_LOGIN_SUCCESS_SIZE );
        case NETMSG_REGISTER_SUCCESS:
            return IsHaveSize( NETMSG_REGISTER_SUCCESS_SIZE );
        case NETMSG_PING:
            return IsHaveSize( NETMSG_PING_SIZE );
        case NETMSG_REMOVE_CRITTER:
            return IsHaveSize( NETMSG_REMOVE_CRITTER_SIZE );
        case NETMSG_MSG:
            return IsHaveSize( NETMSG_MSG_SIZE );
        case NETMSG_MAP_TEXT_MSG:
            return IsHaveSize( NETMSG_MAP_TEXT_MSG_SIZE );
        case NETMSG_DIR:
            return IsHaveSize( NETMSG_DIR_SIZE );
        case NETMSG_CRITTER_DIR:
            return IsHaveSize( NETMSG_CRITTER_DIR_SIZE );
        case NETMSG_SEND_MOVE_WALK:
            return IsHaveSize( NETMSG_SEND_MOVE_WALK_SIZE );
        case NETMSG_SEND_MOVE_RUN:
            return IsHaveSize( NETMSG_SEND_MOVE_RUN_SIZE );
        case NETMSG_CRITTER_MOVE:
            return IsHaveSize( NETMSG_CRITTER_MOVE_SIZE );
        case NETMSG_CRITTER_XY:
            return IsHaveSize( NETMSG_CRITTER_XY_SIZE );
        case NETMSG_ALL_PARAMS:
            return IsHaveSize( NETMSG_ALL_PARAMS_SIZE );
        case NETMSG_PARAM:
            return IsHaveSize( NETMSG_PARAM_SIZE );
        case NETMSG_CRITTER_PARAM:
            return IsHaveSize( NETMSG_CRITTER_PARAM_SIZE );
        case NETMSG_SEND_CRAFT:
            return IsHaveSize( NETMSG_SEND_CRAFT_SIZE );
        case NETMSG_CRAFT_RESULT:
            return IsHaveSize( NETMSG_CRAFT_RESULT_SIZE );
        case NETMSG_CLEAR_ITEMS:
            return IsHaveSize( NETMSG_CLEAR_ITEMS_SIZE );
        case NETMSG_ADD_ITEM:
            return IsHaveSize( NETMSG_ADD_ITEM_SIZE );
        case NETMSG_REMOVE_ITEM:
            return IsHaveSize( NETMSG_REMOVE_ITEM_SIZE );
        case NETMSG_SEND_SORT_VALUE_ITEM:
            return IsHaveSize( NETMSG_SEND_SORT_VALUE_ITEM_SIZE );
        case NETMSG_ADD_ITEM_ON_MAP:
            return IsHaveSize( NETMSG_ADD_ITEM_ON_MAP_SIZE );
        case NETMSG_CHANGE_ITEM_ON_MAP:
            return IsHaveSize( NETMSG_CHANGE_ITEM_ON_MAP_SIZE );
        case NETMSG_ERASE_ITEM_FROM_MAP:
            return IsHaveSize( NETMSG_ERASE_ITEM_FROM_MAP_SIZE );
        case NETMSG_ANIMATE_ITEM:
            return IsHaveSize( NETMSG_ANIMATE_ITEM_SIZE );
        case NETMSG_SEND_RATE_ITEM:
            return IsHaveSize( NETMSG_SEND_RATE_ITEM_SIZE );
        case NETMSG_SEND_CHANGE_ITEM:
            return IsHaveSize( NETMSG_SEND_CHANGE_ITEM_SIZE );
        case NETMSG_SEND_PICK_ITEM:
            return IsHaveSize( NETMSG_SEND_PICK_ITEM_SIZE );
        case NETMSG_SEND_ITEM_CONT:
            return IsHaveSize( NETMSG_SEND_ITEM_CONT_SIZE );
        case NETMSG_SEND_USE_ITEM:
            return IsHaveSize( NETMSG_SEND_USE_ITEM_SIZE );
        case NETMSG_SEND_USE_SKILL:
            return IsHaveSize( NETMSG_SEND_USE_SKILL_SIZE );
        case NETMSG_SEND_PICK_CRITTER:
            return IsHaveSize( NETMSG_SEND_PICK_CRITTER_SIZE );
        case NETMSG_SOME_ITEM:
            return IsHaveSize( NETMSG_SOME_ITEM_SIZE );
        case NETMSG_CRITTER_ACTION:
            return IsHaveSize( NETMSG_CRITTER_ACTION_SIZE );
        case NETMSG_CRITTER_KNOCKOUT:
            return IsHaveSize( NETMSG_CRITTER_KNOCKOUT_SIZE );
        case NETMSG_CRITTER_ITEM_DATA:
            return IsHaveSize( NETMSG_CRITTER_ITEM_DATA_SIZE );
        case NETMSG_CRITTER_ANIMATE:
            return IsHaveSize( NETMSG_CRITTER_ANIMATE_SIZE );
        case NETMSG_CRITTER_SET_ANIMS:
            return IsHaveSize( NETMSG_CRITTER_SET_ANIMS_SIZE );
        case NETMSG_EFFECT:
            return IsHaveSize( NETMSG_EFFECT_SIZE );
        case NETMSG_FLY_EFFECT:
            return IsHaveSize( NETMSG_FLY_EFFECT_SIZE );
        case NETMSG_PLAY_SOUND:
            return IsHaveSize( NETMSG_PLAY_SOUND_SIZE );
        case NETMSG_PLAY_SOUND_TYPE:
            return IsHaveSize( NETMSG_PLAY_SOUND_TYPE_SIZE );
        case NETMSG_SEND_KARMA_VOTING:
            return IsHaveSize( NETMSG_SEND_KARMA_VOTING_SIZE );
        case NETMSG_SEND_TALK_NPC:
            return IsHaveSize( NETMSG_SEND_TALK_NPC_SIZE );
        case NETMSG_SEND_SAY_NPC:
            return IsHaveSize( NETMSG_SEND_SAY_NPC_SIZE );
        case NETMSG_PLAYERS_BARTER:
            return IsHaveSize( NETMSG_PLAYERS_BARTER_SIZE );
        case NETMSG_PLAYERS_BARTER_SET_HIDE:
            return IsHaveSize( NETMSG_PLAYERS_BARTER_SET_HIDE_SIZE );
        case NETMSG_SEND_GET_INFO:
            return IsHaveSize( NETMSG_SEND_GET_TIME_SIZE );
        case NETMSG_GAME_INFO:
            return IsHaveSize( NETMSG_GAME_INFO_SIZE );
        case NETMSG_SEND_COMBAT:
            return IsHaveSize( NETMSG_SEND_COMBAT_SIZE );
        case NETMSG_LOADMAP:
            return IsHaveSize( NETMSG_LOADMAP_SIZE );
        case NETMSG_SEND_GIVE_MAP:
            return IsHaveSize( NETMSG_SEND_GIVE_MAP_SIZE );
        case NETMSG_SEND_LOAD_MAP_OK:
            return IsHaveSize( NETMSG_SEND_LOAD_MAP_OK_SIZE );
        case NETMSG_SHOW_SCREEN:
            return IsHaveSize( NETMSG_SHOW_SCREEN_SIZE );
        case NETMSG_SEND_SCREEN_ANSWER:
            return IsHaveSize( NETMSG_SEND_SCREEN_ANSWER_SIZE );
        case NETMSG_DROP_TIMERS:
            return IsHaveSize( NETMSG_DROP_TIMERS_SIZE );
        case NETMSG_SEND_REFRESH_ME:
            return IsHaveSize( NETMSG_SEND_REFRESH_ME_SIZE );
        case NETMSG_VIEW_MAP:
            return IsHaveSize( NETMSG_VIEW_MAP_SIZE );
        case NETMSG_SEND_GIVE_GLOBAL_INFO:
            return IsHaveSize( NETMSG_SEND_GIVE_GLOBAL_INFO_SIZE );
        case NETMSG_SEND_RULE_GLOBAL:
            return IsHaveSize( NETMSG_SEND_RULE_GLOBAL_SIZE );
        case NETMSG_FOLLOW:
            return IsHaveSize( NETMSG_FOLLOW_SIZE );
        case NETMSG_QUEST:
            return IsHaveSize( NETMSG_QUEST_SIZE );
        case NETMSG_SEND_GET_USER_HOLO_STR:
            return IsHaveSize( NETMSG_SEND_GET_USER_HOLO_STR_SIZE );
        case NETMSG_SEND_GET_SCORES:
            return IsHaveSize( NETMSG_SEND_GET_SCORES_SIZE );
        case NETMSG_SCORES:
            return IsHaveSize( NETMSG_SCORES_SIZE );
        default:
            break;
    }

    // Changeable size
    if( !IsHaveSize( sizeof(uint) + sizeof(uint) ) )
        return false;

    EncryptKey( sizeof(uint) );
    uint msg_len = LoadField<uint>( bufData + bufReadPos + sizeof(uint) ) ^ EncryptKey( -(int)sizeof(uint) );

    switch( msg )
    {
        case NETMSG_CHECK_UID0:
        case NETMSG_CHECK_UID1:
        case NETMSG_CHECK_UID2:
        case NETMSG_CHECK_UID3:
        case NETMSG_CHECK_UID4:
        case NETMSG_REGISTER:
        case NETMSG_SINGLEPLAYER_SAVE_LOAD:
        case NETMSG_ADD_PLAYER:
        case NETMSG_ADD_NPC:
        case NETMSG_CRITTER_LEXEMS:
        case NETMSG_ITEM_LEXEMS:
        case NETMSG_SEND_COMMAND:
        case NETMSG_SEND_TEXT:
        case NETMSG_CRITTER_TEXT:
        case NETMSG_MSG_LEX:
        case NETMSG_MAP_TEXT:
        case NETMSG_MAP_TEXT_MSG_LEX:
        case NETMSG_SEND_LEVELUP:
        case NETMSG_CRAFT_ASK:
        case NETMSG_CONTAINER_INFO:
        case NETMSG_CRITTER_MOVE_ITEM:
        case NETMSG_COMBAT_RESULTS:
        case NETMSG_TALK_NPC:
        case NETMSG_SEND_BARTER:
        case NETMSG_MAP:
        case NETMSG_RUN_CLIENT_SCRIPT:
        case NETMSG_SEND_RUN_SERVER_SCRIPT:
        case NETMSG_GLOBAL_INFO:
        case NETMSG_GLOBAL_ENTRANCES:
        case NETMSG_MSG_DATA:
        case NETMSG_ITEM_PROTOS:
        case NETMSG_QUESTS:
        case NETMSG_HOLO_INFO:
        case NETMSG_SEND_SET_USER_HOLO_STR:
        case NETMSG_USER_HOLO_STR:
        case NETMSG_AUTOMAPS_INFO:
            return msg_len >= 2 * sizeof(uint) && IsHaveSize( msg_len );
        default:
            // Unknown message
            # ifdef FOCLASSIC_CLIENT
            WriteLogF( _FUNC_, " - Unknown message<%u> in buffer, try find valid.\n", (msg >> 8) & 0xFF );
            SeekValidMsg();
            return NeedProcess();
            # else
            // WriteLogF(_FUNC_," - Unknown message<%u> in buffer, reset.\n",msg);
            Reset();
            return false;
            # endif
    }


}

void BufferManager::SkipMsg( uint msg )
{
    if( bufReadPos < sizeof(msg) )
    {
        isError = true;
        return;
    }
    bufReadPos -= sizeof(msg);
    EncryptKey( -(int)sizeof(msg) );

    // Known size
    uint size = 0;
    switch( msg )
    {
        case 0xFFFFFFFF:
            size = 16;
            break;
        case NETMSG_LOGIN:
            size = NETMSG_LOGIN_SIZE;
            break;
        case NETMSG_LOGIN_SUCCESS:
            size = NETMSG_LOGIN_SUCCESS_SIZE;
            break;
        case NETMSG_REGISTER_SUCCESS:
            size = NETMSG_REGISTER_SUCCESS_SIZE;
            break;
        case NETMSG_PING:
            size = NETMSG_PING_SIZE;
            break;
        case NETMSG_REMOVE_CRITTER:
            size = NETMSG_REMOVE_CRITTER_SIZE;
            break;
        case NETMSG_MSG:
            size = NETMSG_MSG_SIZE;
            break;
        case NETMSG_MAP_TEXT_MSG:
            size = NETMSG_MAP_TEXT_MSG_SIZE;
            break;
        case NETMSG_DIR:
            size = NETMSG_DIR_SIZE;
            break;
        case NETMSG_CRITTER_DIR:
            size = NETMSG_CRITTER_DIR_SIZE;
            break;
        case NETMSG_SEND_MOVE_WALK:
            size = NETMSG_SEND_MOVE_WALK_SIZE;
            break;
        case NETMSG_SEND_MOVE_RUN:
            size = NETMSG_SEND_MOVE_RUN_SIZE;
            break;
        case NETMSG_CRITTER_MOVE:
            size = NETMSG_CRITTER_MOVE_SIZE;
            break;
        case NETMSG_CRITTER_XY:
            size = NETMSG_CRITTER_XY_SIZE;
            break;
        case NETMSG_ALL_PARAMS:
            size = NETMSG_ALL_PARAMS_SIZE;
            break;
        case NETMSG_PARAM:
            size = NETMSG_PARAM_SIZE;
            break;
        case NETMSG_CRITTER_PARAM:
            size = NETMSG_CRITTER_PARAM_SIZE;
            break;
        case NETMSG_SEND_CRAFT:
            size = NETMSG_SEND_CRAFT_SIZE;
            break;
        case NETMSG_CRAFT_RESULT:
            size = NETMSG_CRAFT_RESULT_SIZE;
            break;
        case NETMSG_CLEAR_ITEMS:
            size = NETMSG_CLEAR_ITEMS_SIZE;
            break;
        case NETMSG_ADD_ITEM:
            size = NETMSG_ADD_ITEM_SIZE;
            break;
        case NETMSG_REMOVE_ITEM:
            size = NETMSG_REMOVE_ITEM_SIZE;
            break;
        case NETMSG_SEND_SORT_VALUE_ITEM:
            size = NETMSG_SEND_SORT_VALUE_ITEM_SIZE;
            break;
        case NETMSG_ADD_ITEM_ON_MAP:
            size = NETMSG_ADD_ITEM_ON_MAP_SIZE;
            break;
        case NETMSG_CHANGE_ITEM_ON_MAP:
            size = NETMSG_CHANGE_ITEM_ON_MAP_SIZE;
            break;
        case NETMSG_ERASE_ITEM_FROM_MAP:
            size = NETMSG_ERASE_ITEM_FROM_MAP_SIZE;
            break;
        case NETMSG_ANIMATE_ITEM:
            size = NETMSG_ANIMATE_ITEM_SIZE;
            break;
        case NETMSG_SEND_RATE_ITEM:
            size = NETMSG_SEND_RATE_ITEM_SIZE;
            break;
        case NETMSG_SEND_CHANGE_ITEM:
            size = NETMSG_SEND_CHANGE_ITEM_SIZE;
            break;
        case NETMSG_SEND_PICK_ITEM:
            size = NETMSG_SEND_PICK_ITEM_SIZE;
            break;
        case NETMSG_SEND_ITEM_CONT:
            size = NETMSG_SEND_ITEM_CONT_SIZE;
            break;
        case NETMSG_SEND_USE_ITEM:
            size = NETMSG_SEND_USE_ITEM_SIZE;
            break;
        case NETMSG_SEND_USE_SKILL:
            size = NETMSG_SEND_USE_SKILL_SIZE;
            break;
        case NETMSG_SEND_PICK_CRITTER:
            size = NETMSG_SEND_PICK_CRITTER_SIZE;
            break;
        case NETMSG_SOME_ITEM:
            size = NETMSG_SOME_ITEM_SIZE;
            break;
        case NETMSG_CRITTER_ACTION:
            size = NETMSG_CRITTER_ACTION_SIZE;
            break;
        case NETMSG_CRITTER_KNOCKOUT:
            size = NETMSG_CRITTER_KNOCKOUT_SIZE;
            break;
        case NETMSG_CRITTER_ITEM_DATA:
            size = NETMSG_CRITTER_ITEM_DATA_SIZE;
            break;
        case NETMSG_CRITTER_ANIMATE:
            size = NETMSG_CRITTER_ANIMATE_SIZE;
            break;
        case NETMSG_CRITTER_SET_ANIMS:
            size = NETMSG_CRITTER_SET_ANIMS_SIZE;
            break;
        case NETMSG_EFFECT:
            size = NETMSG_EFFECT_SIZE;
            break;
        case NETMSG_FLY_EFFECT:
            size = NETMSG_FLY_EFFECT_SIZE;
            break;
        case NETMSG_PLAY_SOUND:
            size = NETMSG_PLAY_SOUND_SIZE;
            break;
        case NETMSG_PLAY_SOUND_TYPE:
            size = NETMSG_PLAY_SOUND_TYPE_SIZE;
            break;
        case NETMSG_SEND_KARMA_VOTING:
            size = NETMSG_SEND_KARMA_VOTING_SIZE;
            break;
        case NETMSG_SEND_TALK_NPC:
            size = NETMSG_SEND_TALK_NPC_SIZE;
            break;
        case NETMSG_SEND_SAY_NPC:
            size = NETMSG_SEND_SAY_NPC_SIZE;
            break;
        case NETMSG_PLAYERS_BARTER:
            size = NETMSG_PLAYERS_BARTER_SIZE;
            break;
        case NETMSG_PLAYERS_BARTER_SET_HIDE:
            size = NETMSG_PLAYERS_BARTER_SET_HIDE_SIZE;
            break;
        case NETMSG_SEND_GET_INFO:
            size = NETMSG_SEND_GET_TIME_SIZE;
            break;
        case NETMSG_GAME_INFO:
            size = NETMSG_GAME_INFO_SIZE;
            break;
        case NETMSG_SEND_COMBAT:
            size = NETMSG_SEND_COMBAT_SIZE;
            break;
        case NETMSG_LOADMAP:
            size = NETMSG_LOADMAP_SIZE;
            break;
        case NETMSG_SEND_GIVE_MAP:
            size = NETMSG_SEND_GIVE_MAP_SIZE;
            break;
        case NETMSG_SEND_LOAD_MAP_OK:
            size = NETMSG_SEND_LOAD_MAP_OK_SIZE;
            break;
        case NETMSG_SHOW_SCREEN:
            size = NETMSG_SHOW_SCREEN_SIZE;
            break;
        case NETMSG_SEND_SCREEN_ANSWER:
            size = NETMSG_SEND_SCREEN_ANSWER_SIZE;
            break;
        case NETMSG_DROP_TIMERS:
            size = NETMSG_DROP_TIMERS_SIZE;
            break;
        case NETMSG_SEND_REFRESH_ME:
            size = NETMSG_SEND_REFRESH_ME_SIZE;
            break;
        case NETMSG_VIEW_MAP:
            size = NETMSG_VIEW_MAP_SIZE;
            break;
        case NETMSG_SEND_GIVE_GLOBAL_INFO:
            size = NETMSG_SEND_GIVE_GLOBAL_INFO_SIZE;
            break;
        case NETMSG_SEND_RULE_GLOBAL:
            size = NETMSG_SEND_RULE_GLOBAL_SIZE;
            break;
        case NETMSG_FOLLOW:
            size = NETMSG_FOLLOW_SIZE;
            break;
        case NETMSG_QUEST:
            size = NETMSG_QUEST_SIZE;
            break;
        case NETMSG_SEND_GET_USER_HOLO_STR:
            size = NETMSG_SEND_GET_USER_HOLO_STR_SIZE;
            break;
        case NETMSG_SEND_GET_SCORES:
            size = NETMSG_SEND_GET_SCORES_SIZE;
            break;
        case NETMSG_SCORES:
            size = NETMSG_SCORES_SIZE;
            break;

        case NETMSG_CHECK_UID0:
        case NETMSG_CHECK_UID1:
        case NETMSG_CHECK_UID2:
        case NETMSG_CHECK_UID3:
        case NETMSG_CHECK_UID4:
        case NETMSG_REGISTER:
        case NETMSG_SINGLEPLAYER_SAVE_LOAD:
        case NETMSG_ADD_PLAYER:
        case NETMSG_ADD_NPC:
        case NETMSG_CRITTER_LEXEMS:
        case NETMSG_ITEM_LEXEMS:
        case NETMSG_SEND_COMMAND:
        case NETMSG_SEND_TEXT:
        case NETMSG_CRITTER_TEXT:
        case NETMSG_MSG_LEX:
        case NETMSG_MAP_TEXT:
        case NETMSG_MAP_TEXT_MSG_LEX:
        case NETMSG_SEND_LEVELUP:
        case NETMSG_CRAFT_ASK:
        case NETMSG_CONTAINER_INFO:
        case NETMSG_CRITTER_MOVE_ITEM:
        case NETMSG_COMBAT_RESULTS:
        case NETMSG_TALK_NPC:
        case NETMSG_SEND_BARTER:
        case NETMSG_MAP:
        case NETMSG_RUN_CLIENT_SCRIPT:
        case NETMSG_SEND_RUN_SERVER_SCRIPT:
        case NETMSG_GLOBAL_INFO:
        case NETMSG_GLOBAL_ENTRANCES:
        case NETMSG_MSG_DATA:
        case NETMSG_ITEM_PROTOS:
        case NETMSG_QUESTS:
        case NETMSG_HOLO_INFO:
        case NETMSG_SEND_SET_USER_HOLO_STR:
        case NETMSG_USER_HOLO_STR:
        case NETMSG_AUTOMAPS_INFO:
        {
            // Changeable size
            if( !IsHaveSize( 2 * sizeof(msg) ) )
            {
                isError = true;
                return;
            }
            EncryptKey( sizeof(msg) );
            uint msg_len = LoadField<uint>( bufData + bufReadPos + sizeof(msg) ) ^ EncryptKey( -(int)sizeof(msg) );
            size = msg_len;
            break;
        }
        default:
            Reset();
            return;
    }

    if( size < sizeof(msg) || !IsHaveSize( size ) )
    {
        isError = true;
        return;
    }
    bufReadPos += size;
    EncryptKey( size );
}

void BufferManager::SeekValidMsg()
{
    while( true )
    {
        if( !IsHaveSize( sizeof(uint) ) )
        {
            Reset();
            return;
        }

        uint msg = LoadField<uint>( bufData + bufReadPos ) ^ EncryptKey( 0 );
        if( IsValidMsg( msg ) )
            return;

        bufReadPos++;
        EncryptKey( 1 );
    }
}

bool BufferManager::IsValidMsg( uint msg )
{
    switch( msg )
    {
        case 0xFFFFFFFF:
        case NETMSG_CHECK_UID0:
        case NETMSG_CHECK_UID1:
        case NETMSG_CHECK_UID2:
        case NETMSG_CHECK_UID3:
        case NETMSG_CHECK_UID4:
        case NETMSG_LOGIN:
        case NETMSG_LOGIN_SUCCESS:
        case NETMSG_REGISTER:
        case NETMSG_SINGLEPLAYER_SAVE_LOAD:
        case NETMSG_REGISTER_SUCCESS:
        case NETMSG_PING:
        case NETMSG_ADD_PLAYER:
        case NETMSG_ADD_NPC:
        case NETMSG_REMOVE_CRITTER:
        case NETMSG_MSG:
        case NETMSG_MAP_TEXT_MSG:
        case NETMSG_DIR:
        case NETMSG_CRITTER_DIR:
        case NETMSG_SEND_MOVE_WALK:
        case NETMSG_SEND_MOVE_RUN:
        case NETMSG_CRITTER_MOVE:
        case NETMSG_CRITTER_XY:
        case NETMSG_ALL_PARAMS:
        case NETMSG_PARAM:
        case NETMSG_CRITTER_PARAM:
        case NETMSG_SEND_CRAFT:
        case NETMSG_CRAFT_RESULT:
        case NETMSG_CLEAR_ITEMS:
        case NETMSG_ADD_ITEM:
        case NETMSG_REMOVE_ITEM:
        case NETMSG_SEND_SORT_VALUE_ITEM:
        case NETMSG_ADD_ITEM_ON_MAP:
        case NETMSG_CHANGE_ITEM_ON_MAP:
        case NETMSG_ERASE_ITEM_FROM_MAP:
        case NETMSG_ANIMATE_ITEM:
        case NETMSG_SEND_RATE_ITEM:
        case NETMSG_SEND_CHANGE_ITEM:
        case NETMSG_SEND_PICK_ITEM:
        case NETMSG_SEND_ITEM_CONT:
        case NETMSG_SEND_USE_ITEM:
        case NETMSG_SEND_USE_SKILL:
        case NETMSG_SEND_PICK_CRITTER:
        case NETMSG_SOME_ITEM:
        case NETMSG_CRITTER_ACTION:
        case NETMSG_CRITTER_KNOCKOUT:
        case NETMSG_CRITTER_ITEM_DATA:
        case NETMSG_CRITTER_MOVE_ITEM:
        case NETMSG_CRITTER_ANIMATE:
        case NETMSG_CRITTER_SET_ANIMS:
        case NETMSG_EFFECT:
        case NETMSG_FLY_EFFECT:
        case NETMSG_PLAY_SOUND:
        case NETMSG_PLAY_SOUND_TYPE:
        case NETMSG_SEND_KARMA_VOTING:
        case NETMSG_SEND_TALK_NPC:
        case NETMSG_SEND_SAY_NPC:
        case NETMSG_PLAYERS_BARTER:
        case NETMSG_PLAYERS_BARTER_SET_HIDE:
        case NETMSG_SEND_GET_INFO:
        case NETMSG_GAME_INFO:
        case NETMSG_SEND_COMBAT:
        case NETMSG_LOADMAP:
        case NETMSG_SEND_GIVE_MAP:
        case NETMSG_SEND_LOAD_MAP_OK:
        case NETMSG_SHOW_SCREEN:
        case NETMSG_SEND_SCREEN_ANSWER:
        case NETMSG_DROP_TIMERS:
        case NETMSG_SEND_REFRESH_ME:
        case NETMSG_VIEW_MAP:
        case NETMSG_SEND_GIVE_GLOBAL_INFO:
        case NETMSG_SEND_RULE_GLOBAL:
        case NETMSG_FOLLOW:
        case NETMSG_QUEST:
        case NETMSG_SEND_GET_USER_HOLO_STR:
        case NETMSG_SEND_GET_SCORES:
        case NETMSG_SCORES:
        case NETMSG_CRITTER_LEXEMS:
        case NETMSG_ITEM_LEXEMS:
        case NETMSG_SEND_COMMAND:
        case NETMSG_SEND_TEXT:
        case NETMSG_CRITTER_TEXT:
        case NETMSG_MSG_LEX:
        case NETMSG_MAP_TEXT:
        case NETMSG_MAP_TEXT_MSG_LEX:
        case NETMSG_SEND_LEVELUP:
        case NETMSG_CRAFT_ASK:
        case NETMSG_CONTAINER_INFO:
        case NETMSG_TALK_NPC:
        case NETMSG_SEND_BARTER:
        case NETMSG_MAP:
        case NETMSG_RUN_CLIENT_SCRIPT:
        case NETMSG_SEND_RUN_SERVER_SCRIPT:
        case NETMSG_GLOBAL_INFO:
        case NETMSG_GLOBAL_ENTRANCES:
        case NETMSG_MSG_DATA:
        case NETMSG_ITEM_PROTOS:
        case NETMSG_QUESTS:
        case NETMSG_HOLO_INFO:
        case NETMSG_SEND_SET_USER_HOLO_STR:
        case NETMSG_USER_HOLO_STR:
        case NETMSG_AUTOMAPS_INFO:
            return true;
        default:
            return false;
    }
}
#endif
