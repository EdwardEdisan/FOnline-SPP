#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "MsgStr.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "ScriptUtils.h"
#include "Text.h"

using namespace std;

bool FOClient::RegCheckData( CritterCl* newcr )
{
    // Name
    uint name_len_utf8 = Str::LengthUTF8( newcr->Name.c_str() );
    if( name_len_utf8 < MIN_NAME || name_len_utf8 < GameOpt.MinNameLength ||
        name_len_utf8 > MAX_NAME || name_len_utf8 > GameOpt.MaxNameLength )
    {
        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_WRONG_NAME ) );
        return false;
    }

    if( !Str::IsValidUTF8( newcr->Name.c_str() ) || Str::Substring( newcr->Name.c_str(), "*" ) )
    {
        AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_NAME_WRONG_CHARS ) );
        return false;
    }

    // Password
    {
        uint pass_len_utf8 = Str::LengthUTF8( newcr->Pass.c_str() );
        if( pass_len_utf8 < MIN_NAME || pass_len_utf8 < GameOpt.MinNameLength ||
            pass_len_utf8 > MAX_NAME || pass_len_utf8 > GameOpt.MaxNameLength )
        {
            AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_WRONG_PASS ) );
            return false;
        }

        if( !Str::IsValidUTF8( newcr->Pass.c_str() ) || Str::Substring( newcr->Pass.c_str(), "*" ) )
        {
            AddMess( MSGBOX_GAME, MsgGame->GetStr( STR_NET_PASS_WRONG_CHARS ) );
            return false;
        }
    }

    if( Script::PrepareContext( ClientFunctions.PlayerGenerationCheck, _FUNC_, "Registration" ) )
    {
        ScriptString* name = new ScriptString( newcr->Name );
        ScriptArray*  arr = Script::CreateArray( "int[]" );

        arr->Resize( MAX_PARAMS );
        for( int i = 0; i < MAX_PARAMS; i++ )
            (*(int*)arr->At( i ) ) = newcr->ParamsReg[i];

        bool result = false;
        Script::SetArgObject( name );
        Script::SetArgObject( arr );
        if( Script::RunPrepared() )
            result = Script::GetReturnedBool();
        name->Release();

        if( !result )
        {
            arr->Release();
            return false;
        }

        if( arr->GetSize() == MAX_PARAMS )
            for( int i = 0; i < MAX_PARAMS; i++ )
                newcr->ParamsReg[i] = (*(int*)arr->At( i ) );
        arr->Release();
    }

    return true;
}
