#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "ItemManager.h"
#include "Map.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"
#include "Text.h"

using namespace std;

void FOServer::SScriptFunc::Crit_Say( Critter* cr, uint8 how_say, ScriptString& text )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( how_say == SAY_FLASH_WINDOW )
        text = " ";
    if( !text.length() )
        SCRIPT_ERROR_R( "Text empty." );
    if( cr->IsNpc() && !cr->IsLife() )
        return;                                  // SCRIPT_ERROR_R("Npc is not life.");

    if( how_say >= SAY_NETMSG )
        cr->Send_Text( cr, text.c_str(), how_say );
    else if( cr->GetMap() )
        cr->SendAA_Text( cr->VisCr, text.c_str(), how_say, false );
}

void FOServer::SScriptFunc::Crit_SayMsg( Critter* cr, uint8 how_say, uint16 text_msg, uint num_str )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( cr->IsNpc() && !cr->IsLife() )
        return;                                  // SCRIPT_ERROR_R("Npc is not life.");

    if( how_say >= SAY_NETMSG )
        cr->Send_TextMsg( cr, num_str, how_say, text_msg );
    else if( cr->GetMap() )
        cr->SendAA_Msg( cr->VisCr, num_str, how_say, text_msg );
}

void FOServer::SScriptFunc::Crit_SayMsgLex( Critter* cr, uint8 how_say, uint16 text_msg, uint num_str, ScriptString& lexems )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( cr->IsNpc() && !cr->IsLife() )
        return;                                  // SCRIPT_ERROR_R("Npc is not life.");
    // if(!lexems.length()) SCRIPT_ERROR_R("Lexems arg is empty.");

    if( how_say >= SAY_NETMSG )
        cr->Send_TextMsgLex( cr, num_str, how_say, text_msg, lexems.c_str() );
    else if( cr->GetMap() )
        cr->SendAA_MsgLex( cr->VisCr, num_str, how_say, text_msg, lexems.c_str() );
}

void FOServer::SScriptFunc::Crit_SendMessage( Critter* cr, int num, int val, int to )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    cr->SendMessage( num, val, to );
}

void FOServer::SScriptFunc::Crit_SendCombatResult( Critter* cr, ScriptArray& arr )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( arr.GetElementSize() != sizeof(uint) )
        SCRIPT_ERROR_R( "Element size is not equal to 4." );
    if( arr.GetSize() > GameOpt.FloodSize / sizeof(uint) )
        SCRIPT_ERROR_R( "Elements count is greater than maximum." );
    cr->Send_CombatResult( (uint*)arr.At( 0 ), arr.GetSize() );
}

void FOServer::SScriptFunc::Crit_Action( Critter* cr, int action, int action_ext, Item* item )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    cr->SendAA_Action( action, action_ext, item );
}

void FOServer::SScriptFunc::Crit_Animate( Critter* cr, uint anim1, uint anim2, Item* item, bool clear_sequence, bool delay_play )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    cr->SendAA_Animate( anim1, anim2, item, clear_sequence, delay_play );
}

void FOServer::SScriptFunc::Crit_SetAnims( Critter* cr, int cond, uint anim1, uint anim2 )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );
    if( cond == 0 || cond == CRITTER_CONDITION_LIFE )
    {
        cr->Data.Anim1Life = anim1;
        cr->Data.Anim2Life = anim2;
    }
    if( cond == 0 || cond == CRITTER_CONDITION_KNOCKOUT )
    {
        cr->Data.Anim1Knockout = anim1;
        cr->Data.Anim2Knockout = anim2;
    }
    if( cond == 0 || cond == CRITTER_CONDITION_DEAD )
    {
        cr->Data.Anim1Dead = anim1;
        cr->Data.Anim2Dead = anim2;
    }
    cr->SendAA_SetAnims( cond, anim1, anim2 );
}

void FOServer::SScriptFunc::Crit_PlaySound( Critter* cr, ScriptString& sound_name, bool send_self )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );

    char sound_name_[100];
    Str::Copy( sound_name_, sound_name.c_str() );
    uint crid = cr->GetId();

    if( send_self )
        cr->Send_PlaySound( crid, sound_name_ );
    for( auto it = cr->VisCr.begin(), end = cr->VisCr.end(); it != end; ++it )
    {
        Critter* cr_ = *it;
        cr_->Send_PlaySound( crid, sound_name_ );
    }
}

void FOServer::SScriptFunc::Crit_PlaySoundType( Critter* cr, uint8 sound_type, uint8 sound_type_ext, uint8 sound_id, uint8 sound_id_ext, bool send_self )
{
    if( cr->IsNotValid )
        SCRIPT_ERROR_R( "This nullptr." );

    uint crid = cr->GetId();
    if( send_self )
        cr->Send_PlaySoundType( crid, sound_type, sound_type_ext, sound_id, sound_id_ext );
    for( auto it = cr->VisCr.begin(), end = cr->VisCr.end(); it != end; ++it )
    {
        Critter* cr_ = *it;
        cr_->Send_PlaySoundType( crid, sound_type, sound_type_ext, sound_id, sound_id_ext );
    }
}

void FOServer::SScriptFunc::Global_RadioMessage( uint16 channel, ScriptString& text )
{
    if( text.c_std_str().size() > UINT16_MAX )
        SCRIPT_ERROR_R( "Radio message too long." );
    ItemMngr.RadioSendTextEx( channel, RADIO_BROADCAST_FORCE_ALL, 0, 0, 0, text.c_str(), static_cast<uint16>( text.c_std_str().size() ), 0, false, 0, 0, NULL );
}

void FOServer::SScriptFunc::Global_RadioMessageMsg( uint16 channel, uint16 text_msg, uint num_str )
{
    ItemMngr.RadioSendTextEx( channel, RADIO_BROADCAST_FORCE_ALL, 0, 0, 0, NULL, 0, 0, false, text_msg, num_str, NULL );
}

void FOServer::SScriptFunc::Global_RadioMessageMsgLex( uint16 channel, uint16 text_msg, uint num_str, ScriptString* lexems )
{
    ItemMngr.RadioSendTextEx( channel, RADIO_BROADCAST_FORCE_ALL, 0, 0, 0, NULL, 0, 0, false, text_msg, num_str, lexems && lexems->length() ? lexems->c_str() : NULL );
}

bool FOServer::SScriptFunc::Global_RunDialogNpc( Critter* player, Critter* npc, bool ignore_distance )
{
    if( player->IsNotValid )
        SCRIPT_ERROR_R0( "Player arg nullptr." );
    if( !player->IsPlayer() )
        SCRIPT_ERROR_R0( "Player arg is not player." );
    if( npc->IsNotValid )
        SCRIPT_ERROR_R0( "Npc arg nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R0( "Npc arg is not npc." );
    Client* cl = (Client*)player;
    if( cl->Talk.Locked )
        SCRIPT_ERROR_R0( "Can't open new dialog from demand, result or dialog functions." );                   // if(DlgCtx->GetState()==asEXECUTION_ACTIVE)
    Dialog_Begin( cl, (Npc*)npc, 0, 0, 0, ignore_distance );
    return cl->Talk.TalkType == TALK_WITH_NPC && cl->Talk.TalkNpc == npc->GetId();
}

bool FOServer::SScriptFunc::Global_RunDialogNpcDlgPack( Critter* player, Critter* npc, uint dlg_pack, bool ignore_distance )
{
    if( player->IsNotValid )
        SCRIPT_ERROR_R0( "Player arg nullptr." );
    if( !player->IsPlayer() )
        SCRIPT_ERROR_R0( "Player arg is not player." );
    if( npc->IsNotValid )
        SCRIPT_ERROR_R0( "Npc arg nullptr." );
    if( !npc->IsNpc() )
        SCRIPT_ERROR_R0( "Npc arg is not npc." );
    Client* cl = (Client*)player;
    if( cl->Talk.Locked )
        SCRIPT_ERROR_R0( "Can't open new dialog from demand, result or dialog functions." );                   // if(DlgCtx->GetState()==asEXECUTION_ACTIVE)
    Dialog_Begin( cl, (Npc*)npc, dlg_pack, 0, 0, ignore_distance );
    return cl->Talk.TalkType == TALK_WITH_NPC && cl->Talk.TalkNpc == npc->GetId();
}

bool FOServer::SScriptFunc::Global_RunDialogHex( Critter* player, uint dlg_pack, uint16 hx, uint16 hy, bool ignore_distance )
{
    if( player->IsNotValid )
        SCRIPT_ERROR_R0( "Player arg nullptr." );
    if( !player->IsPlayer() )
        SCRIPT_ERROR_R0( "Player arg is not player." );
    if( !DlgMngr.GetDialogPack( dlg_pack ) )
        SCRIPT_ERROR_R0( "Dialog not found." );
    Client* cl = (Client*)player;
    if( cl->Talk.Locked )
        SCRIPT_ERROR_R0( "Can't open new dialog from demand, result or dialog functions." );                   // if(DlgCtx->GetState()==asEXECUTION_ACTIVE)
    Dialog_Begin( cl, NULL, dlg_pack, hx, hy, ignore_distance );
    return cl->Talk.TalkType == TALK_WITH_HEX && cl->Talk.TalkHexX == hx && cl->Talk.TalkHexY == hy;
}

bool FOServer::SScriptFunc::Global_AddTextListener( int say_type, ScriptString& first_str, uint16 parameter, ScriptString& script_name )
{
    if( first_str.length() < TEXT_LISTEN_FIRST_STR_MIN_LEN )
        SCRIPT_ERROR_R0( "First string arg length less than minimum." );
    if( first_str.length() >= TEXT_LISTEN_FIRST_STR_MAX_LEN )
        SCRIPT_ERROR_R0( "First string arg length greater than maximum." );

    int func_id = Script::Bind( script_name.c_str(), "void %s(Critter&,string&)", false );
    if( func_id <= 0 )
        SCRIPT_ERROR_R0( "Unable to bind script function." );

    TextListen tl;
    tl.FuncId = func_id;
    tl.SayType = say_type;
    Str::Copy( tl.FirstStr, first_str.c_str() );
    tl.FirstStrLen = Str::Length( tl.FirstStr );
    tl.Parameter = parameter;

    SCOPE_LOCK( TextListenersLocker );

    TextListeners.push_back( tl );
    return true;
}

void FOServer::SScriptFunc::Global_EraseTextListener( int say_type, ScriptString& first_str, uint16 parameter )
{
    SCOPE_LOCK( TextListenersLocker );

    for( auto it = TextListeners.begin(), end = TextListeners.end(); it != end; ++it )
    {
        TextListen& tl = *it;
        if( say_type == tl.SayType && Str::CompareCaseUTF8( first_str.c_str(), tl.FirstStr ) && tl.Parameter == parameter )
        {
            TextListeners.erase( it );
            return;
        }
    }
}
