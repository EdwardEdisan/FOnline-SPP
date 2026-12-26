#include "Core.h"

#include "Client.h"
#include "ClientScriptError.h"
#include "MsgStr.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "Text.h"
#include "Timer.h"

using namespace std;

uint FOClient::SScriptFunc::Global_GetMessageFilters( ScriptArray* filters )
{
    if( filters )
        Script::AppendVectorToArray( Self->MessBoxFilters, filters );
    return (uint)Self->MessBoxFilters.size();
}

void FOClient::SScriptFunc::Global_SetMessageFilters( ScriptArray* filters )
{
    Self->MessBoxFilters.clear();
    if( filters )
        Script::AssignScriptArrayInVector( Self->MessBoxFilters, filters );
}

void FOClient::SScriptFunc::Global_Message( ScriptString& msg )
{
    Self->AddMess( MSGBOX_GAME, msg.c_str() );
}

void FOClient::SScriptFunc::Global_MessageType( ScriptString& msg, int type )
{
    if( type < MSGBOX_GAME || type > MSGBOX_RADIO_HIDDEN)
        type = MSGBOX_GAME;
    Self->AddMess( type, msg.c_str() );
}

void FOClient::SScriptFunc::Global_MessageMsg( int text_msg, uint str_num )
{
    if( text_msg >= TEXTMSG_MAX )
        SCRIPT_ERROR_R( "Invalid text msg arg." );
    Self->AddMess( MSGBOX_GAME, Self->CurLang.Msg[text_msg].GetStr( str_num ) );
}

void FOClient::SScriptFunc::Global_MessageMsgType( int text_msg, uint str_num, int type )
{
    if( text_msg >= TEXTMSG_MAX )
        SCRIPT_ERROR_R( "Invalid text msg arg." );
    if( type < MSGBOX_GAME || type > MSGBOX_RADIO_HIDDEN)
        type = MSGBOX_GAME;
    Self->AddMess( type, Self->CurLang.Msg[text_msg].GetStr( str_num ) );
}

void FOClient::SScriptFunc::Global_MapMessage( ScriptString& text, uint16 hx, uint16 hy, uint ms, uint color, bool fade, int ox, int oy )
{
    FOClient::MapText t;
    t.HexX = hx;
    t.HexY = hy;
    t.Color = (color ? color : COLOR_TEXT);
    t.Fade = fade;
    t.StartTick = Timer::GameTick();
    t.Tick = ms;
    t.Text = text.c_std_str();
    t.Pos = Self->HexMngr.GetRectForText( hx, hy );
    t.EndPos = Rect( t.Pos, ox, oy );
    auto it = std::find( Self->GameMapTexts.begin(), Self->GameMapTexts.end(), t );
    //if( it != Self->GameMapTexts.end() )
    //    Self->GameMapTexts.erase( it );
    Self->GameMapTexts.push_back( t );
}

ScriptString* FOClient::SScriptFunc::Global_GetMsgStr( int text_msg, uint str_num )
{
    if( text_msg >= TEXTMSG_MAX )
        SCRIPT_ERROR_RX( "Invalid text msg arg.", new ScriptString( "" ) );
    return new ScriptString( text_msg == TEXTMSG_HOLO ? Self->GetHoloText( str_num ) : Self->CurLang.Msg[text_msg].GetStr( str_num ) );
}

ScriptString* FOClient::SScriptFunc::Global_GetMsgStrSkip( int text_msg, uint str_num, uint skip_count )
{
    if( text_msg >= TEXTMSG_MAX )
        SCRIPT_ERROR_RX( "Invalid text msg arg.", new ScriptString( "" ) );
    return new ScriptString( text_msg == TEXTMSG_HOLO ? Self->GetHoloText( str_num ) : Self->CurLang.Msg[text_msg].GetStr( str_num, skip_count ) );
}

uint FOClient::SScriptFunc::Global_GetMsgStrNumUpper( int text_msg, uint str_num )
{
    if( text_msg >= TEXTMSG_MAX )
        SCRIPT_ERROR_R0( "Invalid text msg arg." );
    return Self->CurLang.Msg[text_msg].GetStrNumUpper( str_num );
}

uint FOClient::SScriptFunc::Global_GetMsgStrNumLower( int text_msg, uint str_num )
{
    if( text_msg >= TEXTMSG_MAX )
        SCRIPT_ERROR_R0( "Invalid text msg arg." );
    return Self->CurLang.Msg[text_msg].GetStrNumLower( str_num );
}

uint FOClient::SScriptFunc::Global_GetMsgStrCount( int text_msg, uint str_num )
{
    if( text_msg >= TEXTMSG_MAX )
        SCRIPT_ERROR_R0( "Invalid text msg arg." );
    return Self->CurLang.Msg[text_msg].Count( str_num );
}

bool FOClient::SScriptFunc::Global_IsMsgStr( int text_msg, uint str_num )
{
    if( text_msg >= TEXTMSG_MAX )
        SCRIPT_ERROR_R0( "Invalid text msg arg." );
    return Self->CurLang.Msg[text_msg].Count( str_num ) > 0;
}

ScriptString* FOClient::SScriptFunc::Global_ReplaceTextStr( ScriptString& text, ScriptString& replace, ScriptString& str )
{
    size_t pos = text.c_std_str().find( replace.c_std_str(), 0 );
    if( pos == std::string::npos )
        return new ScriptString( text );
    string result = text.c_std_str();
    return new ScriptString( result.replace( pos, replace.length(), str.c_std_str() ) );
}

ScriptString* FOClient::SScriptFunc::Global_ReplaceTextInt( ScriptString& text, ScriptString& replace, int i )
{
    size_t pos = text.c_std_str().find( replace.c_std_str(), 0 );
    if( pos == std::string::npos )
        return new ScriptString( text );
    char   val[32];
    Str::Format( val, "%d", i );
    string result = text.c_std_str();
    return new ScriptString( result.replace( pos, replace.length(), val ) );
}

ScriptString* FOClient::SScriptFunc::Global_FormatTags( ScriptString& text, ScriptString* lexems )
{
    static char* buf = NULL;
    static uint  buf_len = 0;
    if( !buf )
    {
        buf = new char[MAX_FOTEXT];
        if( !buf )
            SCRIPT_ERROR_R0( "Allocation fail." );
        buf_len = MAX_FOTEXT;
    }

    if( buf_len < text.length() * 2 )
    {
        delete[] buf;
        buf = new char[text.length() * 2];
        if( !buf )
            SCRIPT_ERROR_R0( "Reallocation fail." );
        buf_len = (uint)text.length() * 2;
    }

    Str::Copy( buf, buf_len, text.c_str() );
    Self->FormatTags( buf, buf_len, Self->Chosen, NULL, lexems ? lexems->c_str() : NULL );
    return new ScriptString( buf );
}

int FOClient::SScriptFunc::Global_GetSomeValue( int var )
{
    switch( var )
    {
        case 0:
        case 1:
            break;
    }
    return 0;
}
