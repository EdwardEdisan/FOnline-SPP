#include "Core.h"

#include "Client.h"
#include "MsgStr.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "Text.h"
#include "Utils.h"

using namespace std;

const char* FOClient::GetHoloText( uint str_num )
{
    if( str_num / 10 >= USER_HOLO_START_NUM )
    {
        if( !MsgUserHolo->Count( str_num ) )
        {
            Net_SendGetUserHoloStr( str_num );
            static char wait[32] = "...";
            return wait;
        }
        return MsgUserHolo->GetStr( str_num );
    }
    return MsgHolo->GetStr( str_num );
}

const char* FOClient::FmtGameText( uint str_num, ... )
{
//	return Str::FormatBuf(MsgGame->GetStr(str_num),(void*)(_ADDRESSOF(str_num)+_INTSIZEOF(str_num)));

    static char res[MAX_FOTEXT];
    static char str[MAX_FOTEXT];

    Str::Copy( str, MsgGame->GetStr( str_num ) );
    Str::Replacement( str, '\\', 'n', '\n' );

    va_list list;
    va_start( list, str_num );
    vsprintf( res, str, list );
    va_end( list );

    return res;
}

const char* FOClient::FmtCombatText( uint str_num, ... )
{
//	return Str::FormatBuf(MsgCombat->GetStr(str_num),(void*)(_ADDRESSOF(str_num)+_INTSIZEOF(str_num)));

    static char res[MAX_FOTEXT];
    static char str[MAX_FOTEXT];

    Str::Copy( str, MsgCombat->GetStr( str_num ) );

    va_list list;
    va_start( list, str_num );
    vsprintf( res, str, list );
    va_end( list );

    return res;
}

const char* FOClient::FmtGenericDesc( int desc_type, int& ox, int& oy )
{
    ox = 0;
    oy = 0;
    if( Script::PrepareContext( ClientFunctions.GenericDesc, _FUNC_, "Game" ) )
    {
        Script::SetArgUInt( desc_type );
        Script::SetArgAddress( &ox );
        Script::SetArgAddress( &oy );
        if( Script::RunPrepared() )
        {
            ScriptString* result = (ScriptString*)Script::GetReturnedObject();
            if( result )
            {
                static char str[MAX_FOTEXT];
                Str::Copy( str, result->c_str() );
                return str[0] ? str : NULL;
            }
        }
    }

    return Str::FormatBuf( "<error>" );
}

const char* FOClient::FmtCritLook( CritterCl* cr, int look_type )
{
    if( Script::PrepareContext( ClientFunctions.CritterLook, _FUNC_, "Game" ) )
    {
        Script::SetArgObject( cr );
        Script::SetArgUInt( look_type );
        if( Script::RunPrepared() )
        {
            ScriptString* result = (ScriptString*)Script::GetReturnedObject();
            if( result )
            {
                static char str[MAX_FOTEXT];
                Str::Copy( str, MAX_FOTEXT, result->c_str() );
                return str[0] ? str : NULL;
            }
        }
    }

    return MsgGame->GetStr( STR_CRIT_LOOK_NOTHING );
}

const char* FOClient::FmtItemLook( Item* item, int look_type )
{
    if( Script::PrepareContext( ClientFunctions.ItemLook, _FUNC_, "Game" ) )
    {
        Script::SetArgObject( item );
        Script::SetArgUInt( look_type );
        if( Script::RunPrepared() )
        {
            ScriptString* result = (ScriptString*)Script::GetReturnedObject();
            if( result )
            {
                static char str[MAX_FOTEXT];
                Str::Copy( str, MAX_FOTEXT, result->c_str() );
                return str[0] ? str : NULL;
            }
        }
    }

    return MsgGame->GetStr( STR_ITEM_LOOK_NOTHING );
}

void FOClient::ParseIntellectWords( char* words, PCharPairVec& text )
{
    Str::SkipLine( words );

    bool parse_in = true;
    char in[MAX_FOTEXT] = { 0 };
    char out[MAX_FOTEXT] = { 0 };

    while( true )
    {
        if( *words == 0 )
            break;

        if( *words == '\n' || *words == '\r' )
        {
            Str::SkipLine( words );
            parse_in = true;

            uint in_len = Str::Length( in ) + 1;
            uint out_len = Str::Length( out ) + 1;
            if( in_len < 2 )
                continue;

            char* in_ = new char[in_len];
            char* out_ = new char[out_len];
            Str::Copy( in_, in_len, in );
            Str::Copy( out_, out_len, out );

            text.push_back( PAIR( in_, out_ ) );
            in[0] = 0;
            out[0] = 0;
            continue;
        }

        if( *words == ' ' && *(words + 1) == ' ' && parse_in )
        {
            if( !Str::Length( in ) )
            {
                Str::SkipLine( words );
            }
            else
            {
                words += 2;
                parse_in = false;
            }
            continue;
        }

        strncat( parse_in ? in : out, words, 1 );
        words++;
    }
}

auto FOClient::FindIntellectWord( const char* word, PCharPairVec& text, Randomizer& rnd )->PCharPairVec::iterator
{
    auto it = text.begin();
    auto end = text.end();
    for( ; it != end; ++it )
    {
        if( Str::CompareCaseUTF8( word, (*it).first ) )
            break;
    }

    if( it != end )
    {
        auto it_ = it;
        it++;
        int  cnt = 0;
        for( ; it != end; ++it )
        {
            if( Str::CompareCaseUTF8( (*it_).first, (*it).first ) )
                cnt++;
            else
                break;
        }
        it_ += rnd.Random( 0, cnt );
        it = it_;
    }

    return it;
}

void FOClient::FmtTextIntellect( char* str, uint16 intellect )
{
    static bool is_parsed = false;
    if( !is_parsed )
    {
        ParseIntellectWords( (char*)MsgGame->GetStr( STR_INTELLECT_WORDS ), IntellectWords );
        ParseIntellectWords( (char*)MsgGame->GetStr( STR_INTELLECT_SYMBOLS ), IntellectSymbols );
        is_parsed = true;
    }

    uint8 intellegence = intellect & 0xF;
    if( !intellect || intellegence >= 5 )
        return;

    int word_proc;
    int symbol_proc;
    switch( intellegence )
    {
        default:
        case 1:
            word_proc = 100;
            symbol_proc = 20;
            break;
        case 2:
            word_proc = 80;
            symbol_proc = 15;
            break;
        case 3:
            word_proc = 60;
            symbol_proc = 10;
            break;
        case 4:
            word_proc = 30;
            symbol_proc = 5;
            break;
    }

    Randomizer rnd( (intellect << 16) | intellect );

    char       word[1024] = { 0 };
    while( true )
    {
        while( *str )
        {
            uint length;
            Str::DecodeUTF8( str, &length );
            if( length == 1 && !( (*str >= 'a' && *str <= 'z') || (*str >= 'A' && *str <= 'Z') ) )
                break;
            strncat( word, str, length );
            str += length;
        }

        uint len = Str::Length( word );
        if( len )
        {
            auto it = FindIntellectWord( word, IntellectWords, rnd );
            if( it != IntellectWords.end() && rnd.Random( 1, 100 ) <= word_proc )
            {
                Str::EraseInterval( str - len, len );
                Str::Insert( str - len, (*it).second );
                str = str - len + Str::Length( (*it).second );
            }
            else
            {
                for( char* s = str - len; s < str;)
                {
                    if( rnd.Random( 1, 100 ) > symbol_proc )
                        continue;

                    uint length;
                    Str::DecodeUTF8( s, &length );
                    strncpy( word, s, length );
                    word[length] = 0;

                    it = FindIntellectWord( word, IntellectSymbols, rnd );
                    if( it != IntellectSymbols.end() )
                    {
                        uint f_len = Str::Length( (*it).first );
                        uint s_len = Str::Length( (*it).second );
                        Str::EraseInterval( s, f_len );
                        Str::Insert( s, (*it).second );
                        str -= f_len;
                        str += s_len;
                    }

                    s += length;
                }
            }
            word[0] = 0;
        }

        if( *str == 0 )
            break;

        uint length;
        Str::DecodeUTF8( str, &length );
        str += length;
    }
}
