#include "Core.h"
#include "App.h"

#include "ConstantsManager.h"
#include "Critter.h"
#include "FileSystem.h"
#include "Ini.h"
#include "Map.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "Text.h"

using namespace std;

void FOServer::SScriptFunc::Synchronizer_Constructor( void* memory )
{
    new (memory) SyncObject();
}

void FOServer::SScriptFunc::Synchronizer_Destructor( void* memory )
{
    SyncObject* obj = (SyncObject*)memory;
    obj->Unlock();
    obj->~SyncObject();
}

uint FOServer::SScriptFunc::Global_GetCrittersDistantion( Critter* cr1, Critter* cr2 )
{
    if( cr1->IsNotValid )
        SCRIPT_ERROR_RX( "Critter1 arg nullptr.", UINT_MAX );
    if( cr2->IsNotValid )
        SCRIPT_ERROR_RX( "Critter2 arg nullptr.", UINT_MAX );
    if( cr1->GetMap() != cr2->GetMap() )
        SCRIPT_ERROR_RX( "Differernt maps.", UINT_MAX );
    return DistGame( cr1->GetHexX(), cr1->GetHexY(), cr2->GetHexX(), cr2->GetHexY() );
}

uint FOServer::SScriptFunc::Global_GetDistantion( uint16 hx1, uint16 hy1, uint16 hx2, uint16 hy2 )
{
    return DistGame( hx1, hy1, hx2, hy2 );
}

uint8 FOServer::SScriptFunc::Global_GetDirection( uint16 from_hx, uint16 from_hy, uint16 to_hx, uint16 to_hy )
{
    return static_cast<uint8>( GetFarDir( from_hx, from_hy, to_hx, to_hy ) );
}

uint8 FOServer::SScriptFunc::Global_GetOffsetDir( uint16 from_hx, uint16 from_hy, uint16 to_hx, uint16 to_hy, float offset )
{
    return static_cast<uint8>( GetFarDir( from_hx, from_hy, to_hx, to_hy, offset ) );
}

void FOServer::SScriptFunc::Global_Log( ScriptString& text )
{
    Script::Log( text.c_str() );
}

bool FOServer::SScriptFunc::Global_StrToInt( ScriptString* text, int& result )
{
    if( !text || !text->length() || !Str::IsNumber( text->c_str() ) )
        return false;
    result = Str::AtoI( text->c_str() );
    return true;
}

bool FOServer::SScriptFunc::Global_StrToFloat( ScriptString* text, float& result )
{
    if( !text || !text->length() )
        return false;
    result = (float)strtod( text->c_str(), NULL );
    return true;
}

void FOServer::SScriptFunc::Global_SetBestScore( int score, Critter* cl, ScriptString& name )
{
    if( score < 0 )
        SCRIPT_ERROR_R( "Score arg is negative." );
    if( score >= SCORES_MAX )
        SCRIPT_ERROR_R( "Score arg is greater than max scores." );
    if( cl && cl->IsNotValid )
        SCRIPT_ERROR_R( "Player arg nullptr." );
    if( cl && !cl->IsPlayer() )
        return;                           // SCRIPT_ERROR_R("Critter arg is not player.");
    if( cl )
        name = cl->GetName();
    if( !name.length() || name.length() >= SCORE_NAME_LEN - 1 )
        SCRIPT_ERROR_R( "Invalid length of name." );
    SetScore( score, name.c_str() );
}

ScriptString* FOServer::SScriptFunc::Global_GetScriptName( uint script_id )
{
    return new ScriptString( Script::GetScriptFuncName( script_id ) );
}

uint FOServer::SScriptFunc::Global_DecodeUTF8( ScriptString& text, uint& length )
{
    return Str::DecodeUTF8( text.c_str(), &length );
}

ScriptString* FOServer::SScriptFunc::Global_EncodeUTF8( uint ucs )
{
    char buf[5];
    uint len = Str::EncodeUTF8( ucs, buf );
    buf[len] = 0;
    return new ScriptString( buf );
}

uint FOServer::SScriptFunc::Global_GetStrHash( ScriptString* str )
{
    if( str )
        return Str::GetHash( str->c_str() );
    return 0;
}

bool FOServer::SScriptFunc::Global_LoadDataFile( ScriptString& dat_name )
{
    if( FileManager::LoadDataFile( dat_name.c_str() ) )
    {
        ConstantsManager::Initialize( PATH_SERVER_DATA );
        return true;
    }
    return false;
}

int FOServer::SScriptFunc::Global_GetConstantValue( int const_collection, ScriptString* name )
{
    if( !ConstantsManager::IsCollectionInit( const_collection ) )
        SCRIPT_ERROR_R0( "Invalid namesFile arg." );
    if( !name || !name->length() )
        SCRIPT_ERROR_R0( "Invalid name arg." );
    return ConstantsManager::GetValue( const_collection, name->c_str() );
}

ScriptString* FOServer::SScriptFunc::Global_GetConstantName( int const_collection, int value )
{
    if( !ConstantsManager::IsCollectionInit( const_collection ) )
        SCRIPT_ERROR_R0( "Invalid namesFile arg." );
    return new ScriptString( ConstantsManager::GetName( const_collection, value ) );
}

void FOServer::SScriptFunc::Global_AddConstant( int const_collection, ScriptString* name, int value )
{
    if( !ConstantsManager::IsCollectionInit( const_collection ) )
        SCRIPT_ERROR_R( "Invalid namesFile arg." );
    if( !name || !name->length() )
        SCRIPT_ERROR_R( "Invalid name arg." );
    ConstantsManager::AddConstant( const_collection, name->c_str(), value );
}

bool FOServer::SScriptFunc::Global_LoadConstants( int const_collection, ScriptString* file_name, int path_type )
{
    if( const_collection < 0 || const_collection > 1000 )
        SCRIPT_ERROR_R0( "Invalid namesFile arg." );
    if( !file_name || !file_name->length() )
        SCRIPT_ERROR_R0( "Invalid fileName arg." );
    return ConstantsManager::AddCollection( const_collection, file_name->c_str(), path_type );
}

uint FOServer::SScriptFunc::Global_GetScriptId( ScriptString& script_name, ScriptString& func_decl )
{
    return Script::GetScriptFuncNum( script_name.c_str(), func_decl.c_str() );
}

void FOServer::SScriptFunc::Global_Synchronize()
{
    if( !Script::SynchronizeThread() )
        SCRIPT_ERROR_R( "Invalid call." );
}

void FOServer::SScriptFunc::Global_Resynchronize()
{
    if( !Script::ResynchronizeThread() )
        SCRIPT_ERROR_R( "Invalid call." );
}

/************************************************************************/
/*                                                                      */
/************************************************************************/
