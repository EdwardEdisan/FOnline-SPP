#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "Log.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "SoundManager.h"
#include "Text.h"
#include "Utils.h"
#include "ClientNetBuffer.h"

using namespace std;

void FOClient::Net_OnCombatResult()
{
    uint    msg_len;
    uint    data_count;
    UIntVec data_vec;
    Bin >> msg_len;
    Bin >> data_count;
    if( data_count > GameOpt.FloodSize / sizeof(uint) )
        return;                                               // Insurance
    if( data_count )
    {
        data_vec.resize( data_count );
        Bin.Pop( (char*)&data_vec[0], data_count * sizeof(uint) );
    }

    CHECK_IN_BUFF_ERROR;

    ScriptArray* arr = Script::CreateArray( "uint[]" );
    if( !arr )
        return;
    arr->Resize( data_count );
    for( uint i = 0; i < data_count; i++ )
        *( (uint*)arr->At( i ) ) = data_vec[i];

    if( Script::PrepareContext( ClientFunctions.CombatResult, _FUNC_, "Game" ) )
    {
        Script::SetArgObject( arr );
        Script::RunPrepared();
    }

    arr->Release();
}

void FOClient::Net_OnEffect()
{
    uint16 eff_pid;
    uint16 hx;
    uint16 hy;
    uint16 radius;
    Bin >> eff_pid;
    Bin >> hx;
    Bin >> hy;
    Bin >> radius;

    // Base hex effect
    HexMngr.RunEffect( eff_pid, hx, hy, hx, hy );

    // Radius hexes effect
    if( radius > MAX_HEX_OFFSET )
        radius = MAX_HEX_OFFSET;
    int    cnt = NumericalNumber( radius ) * DIRS_COUNT;
    short* sx, * sy;
    GetHexOffsets( hx & 1, sx, sy );
    int    maxhx = HexMngr.GetMaxHexX();
    int    maxhy = HexMngr.GetMaxHexY();

    for( int i = 0; i < cnt; i++ )
    {
        int ex = hx + sx[i];
        int ey = hy + sy[i];
        if( ex >= 0 && ey >= 0 && ex < maxhx && ey < maxhy )
        {
            const auto x = static_cast<uint16>( ex );
            const auto y = static_cast<uint16>( ey );
            HexMngr.RunEffect( eff_pid, x, y, x, y );
        }
    }
}

#pragma MESSAGE("Synchronize effects showing.")
void FOClient::Net_OnFlyEffect()
{
    uint16 eff_pid;
    uint   eff_cr1_id;
    uint   eff_cr2_id;
    uint16 eff_cr1_hx;
    uint16 eff_cr1_hy;
    uint16 eff_cr2_hx;
    uint16 eff_cr2_hy;
    Bin >> eff_pid;
    Bin >> eff_cr1_id;
    Bin >> eff_cr2_id;
    Bin >> eff_cr1_hx;
    Bin >> eff_cr1_hy;
    Bin >> eff_cr2_hx;
    Bin >> eff_cr2_hy;

    CritterCl* cr1 = GetCritter( eff_cr1_id );
    CritterCl* cr2 = GetCritter( eff_cr2_id );

    if( cr1 )
    {
        eff_cr1_hx = cr1->GetHexX();
        eff_cr1_hy = cr1->GetHexY();
    }

    if( cr2 )
    {
        eff_cr2_hx = cr2->GetHexX();
        eff_cr2_hy = cr2->GetHexY();
    }

    if( !HexMngr.RunEffect( eff_pid, eff_cr1_hx, eff_cr1_hy, eff_cr2_hx, eff_cr2_hy ) )
    {
        WriteLogF( _FUNC_, " - Run effect fail, pid<%u>.\n", eff_pid );
        return;
    }
}

void FOClient::Net_OnPlaySound( bool by_type )
{
    if( !by_type )
    {
        uint synchronize_crid;
        char sound_name[101];
        Bin >> synchronize_crid;
        Bin.Pop( sound_name, 100 );
        sound_name[100] = 0;
        SndMngr.PlaySound( sound_name );
    }
    else
    {
        uint  synchronize_crid;
        uint8 sound_type;
        uint8 sound_type_ext;
        uint8 sound_id;
        uint8 sound_id_ext;
        Bin >> synchronize_crid;
        Bin >> sound_type;
        Bin >> sound_type_ext;
        Bin >> sound_id;
        Bin >> sound_id_ext;
        SndMngr.PlaySoundType( sound_type, sound_type_ext, sound_id, sound_id_ext );
    }
}
