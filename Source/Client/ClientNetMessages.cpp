#include "Core.h"

#include "Client.h"
#include "GameOptions.h"
#include "Keyboard.h"
#include "Log.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Script.h"
#include "ScriptReservedFunctions.h"
#include "Text.h"
#include "Timer.h"
#include "Utils.h"
#include "Window.h"
#include "ClientNetBuffer.h"
#include "SessionAccess.h"

using namespace std;

void FOClient::Net_OnText()
{
    uint   msg_len;
    uint   crid;
    uint8  how_say;
    uint16 intellect;
    bool   unsafe_text;
    uint16 len;
    char   str[MAX_FOTEXT + 1];

    Bin >> msg_len;
    Bin >> crid;
    Bin >> how_say;
    Bin >> intellect;
    Bin >> unsafe_text;

    Bin >> len;
    Bin.Pop( str, min( len, uint16( MAX_FOTEXT ) ) );
    if( len > MAX_FOTEXT )
        Bin.Pop( Str::GetBigBuf(), len - MAX_FOTEXT );
    str[min( len, uint16( MAX_FOTEXT ) )] = 0;

    CHECK_IN_BUFF_ERROR;

    if( how_say == SAY_FLASH_WINDOW )
    {
        FlashGameWindow();
        return;
    }

    if( unsafe_text )
        Keyb::EraseInvalidChars( str, KIF_NO_SPEC_SYMBOLS );

    OnText( str, crid, how_say, intellect );
}

void FOClient::Net_OnTextMsg( bool with_lexems )
{
    uint   msg_len;
    uint   crid;
    uint8  how_say;
    uint16 msg_num;
    uint   num_str;

    if( with_lexems )
        Bin >> msg_len;
    Bin >> crid;
    Bin >> how_say;
    Bin >> msg_num;
    Bin >> num_str;

    char messageLexems[MAX_DLG_LEXEMS_TEXT + 1] = { 0 };
    if( with_lexems )
    {
        uint16 lexems_len;
        Bin >> lexems_len;
        if( lexems_len && lexems_len <= MAX_DLG_LEXEMS_TEXT )
        {
            Bin.Pop( messageLexems, lexems_len );
            messageLexems[lexems_len] = '\0';
        }
    }

    CHECK_IN_BUFF_ERROR;

    if( how_say == SAY_FLASH_WINDOW )
    {
        FlashGameWindow();
        return;
    }

    if( msg_num >= TEXTMSG_MAX )
    {
        WriteLogF( _FUNC_, " - Msg num invalid value<%u>.\n", msg_num );
        return;
    }

    FOMsg& msg = CurLang.Msg[msg_num];
    if( msg_num == TEXTMSG_HOLO )
    {
        char str[MAX_FOTEXT];
        Str::Copy( str, GetHoloText( num_str ) );
        OnText( str, crid, how_say, 10 );
    }
    else if( msg.Count( num_str ) )
    {
        char str[MAX_FOTEXT];
        Str::Copy( str, msg.GetStr( num_str ) );
        FormatTags( str, MAX_FOTEXT, Chosen, GetCritter( crid ), messageLexems );
        OnText( str, crid, how_say, 10 );
    }
}

void FOClient::OnText( const char* str, uint crid, int how_say, uint16 intellect )
{
    Str::Copy( fstr, str );
    uint len = Str::Length( str );
    if( !len )
        return;

    uint text_delay = GameOpt.TextDelay + len * 100;
    if( Script::PrepareContext( ClientFunctions.InMessage, _FUNC_, "Game" ) )
    {
        ScriptString* sstr = new ScriptString( fstr );
        Script::SetArgObject( sstr );
        Script::SetArgAddress( &how_say );
        Script::SetArgAddress( &crid );
        Script::SetArgAddress( &text_delay );
        Script::RunPrepared();
        Str::Copy( fstr, sstr->c_str() );
        sstr->Release();

        if( !Script::GetReturnedBool() )
            return;

        len = Str::Length( fstr );
        if( !len )
            return;
    }

    // Intellect format
    if( how_say >= SAY_NORM && how_say <= SAY_RADIO )
        FmtTextIntellect( fstr, intellect );

    // Type stream
    uint fstr_cr = 0;
    uint fstr_mb = 0;
    int  mess_type = MSGBOX_TALK;

    switch( how_say )
    {
        case SAY_NORM:
            fstr_mb = STR_MBNORM;
        case SAY_NORM_ON_HEAD:
            fstr_cr = STR_CRNORM;
            break;
        case SAY_SHOUT:
            fstr_mb = STR_MBSHOUT;
        case SAY_SHOUT_ON_HEAD:
            fstr_cr = STR_CRSHOUT;
            Str::UpperUTF8( fstr );
            break;
        case SAY_EMOTE:
            fstr_mb = STR_MBEMOTE;
        case SAY_EMOTE_ON_HEAD:
            fstr_cr = STR_CREMOTE;
            break;
        case SAY_WHISP:
            fstr_mb = STR_MBWHISP;
        case SAY_WHISP_ON_HEAD:
            fstr_cr = STR_CRWHISP;
            Str::LowerUTF8( fstr );
            break;
        case SAY_SOCIAL:
            fstr_cr = STR_CRSOCIAL;
            fstr_mb = STR_MBSOCIAL;
            break;
		case SAY_FACTION:
			mess_type = MSGBOX_SOCIAL;
			fstr_mb = STR_MBFACTION;
			break;
		case SAY_SQUAD:
			mess_type = MSGBOX_SOCIAL;
			fstr_mb = STR_MBSQUAD;
			break;
		case SAY_RADIO:
            fstr_mb = STR_MBRADIO;
            break;
		case SAY_RADIO_0:
			fstr_mb = STR_MBRADIO + 1;
			break;
		case SAY_RADIO_2:
			fstr_mb = STR_MBRADIO + 1;
			break;
		case SAY_NETMSG:
            mess_type = MSGBOX_GAME;
            fstr_mb = STR_MBNET;
            break;
        default:
            break;
    }

    CritterCl* cr = NULL;
    if( how_say != SAY_RADIO )
        cr = GetCritter( crid );

    string crit_name = (cr ? cr->GetName() : "?");

    // CritterCl on head text
    if( fstr_cr && cr )
        cr->SetText( FmtGameText( fstr_cr, fstr ), COLOR_TEXT, text_delay );

    // Message box text
    if( fstr_mb )
    {
		if (how_say == SAY_FACTION) {
			AddMess(mess_type, FmtGameText(fstr_mb, fstr));
		}
		else if (how_say == SAY_SQUAD)
		{
			AddMess(mess_type, FmtGameText(fstr_mb, fstr));
		}
		else if( how_say == SAY_NETMSG )
        {
            AddMess( mess_type, FmtGameText( fstr_mb, fstr ) );
            if( Str::Compare( fstr, SessionAccess::shutdownNotice ) )
                WriteLog( "Host shutdown notice displayed.\n" );
        }
        else if( how_say == SAY_RADIO )
        {
            uint16 channel = 0;
            if( Chosen )
            {
                Item* radio = Chosen->GetItem( crid );
                if( radio )
                    channel = radio->Data.RadioChannel;
            }
			if (channel % 2 == 0) {
				string messageText = fstr;
				std::size_t pos = messageText.find(":");
				if (pos > 0) {
					string nameStr = messageText.substr(0, pos);
					string messageStr = messageText.substr(pos + 1);
					AddMess(MSGBOX_RADIO, FmtGameText(fstr_mb + 1, channel, nameStr.c_str(), messageStr.c_str()));
				}
				else {
					WriteLog("Radio 0 bad format, missing name or separator ':'\n");
				}
			} else {
				AddMess(MSGBOX_RADIO, FmtGameText(fstr_mb, channel, fstr));
			}
		}
		else if (how_say == SAY_RADIO_0) {
			string messageText = fstr;
			std::size_t pos = messageText.find(":");
			if (pos > 0) {
				string nameStr = messageText.substr(0, pos);
				string messageStr = messageText.substr(pos + 1);
				int radioChannel = 0;
				AddMess(MSGBOX_RADIO, FmtGameText(STR_MBRADIO + 1, radioChannel, nameStr.c_str(), messageStr.c_str()));
			}
			else {
				WriteLog("Radio 0 bad format, missing name or separator ':'\n");
			}
		}
		else if (how_say == SAY_RADIO_2) {
			string messageText = fstr;
			std::size_t pos = messageText.find(":");
			if (pos > 0) {
				string nameStr = messageText.substr(0, pos);
				string messageStr = messageText.substr(pos + 1);
				int radioChannel = 2;
				AddMess(MSGBOX_RADIO_HIDDEN, FmtGameText(STR_MBRADIO + 1, radioChannel, nameStr.c_str(), messageStr.c_str()));
			}
			else {
				WriteLog("Radio 2 bad format, missing name or separator ':'\n");
			}
		}
		else
        {
            AddMess(mess_type, FmtGameText( fstr_mb, crit_name.c_str(), fstr ) );
        }

        if( IsScreenPlayersBarter() && Chosen && (crid == BarterOpponentId || crid == Chosen->GetId() ) )
        {
            if( how_say == SAY_NETMSG || how_say == SAY_RADIO )
                BarterText += FmtGameText( fstr_mb, fstr );
            else
                BarterText += FmtGameText( fstr_mb, crit_name.c_str(), fstr );
            BarterText += "\n";
            BarterText += Str::FormatBuf( "|%u ", COLOR_TEXT );
            DlgMainTextLinesReal = SprMngr.GetLinesCount( DlgWText.W(), 0, BarterText.c_str(), dialogFont );
        }
    }

    // Dialog text
    bool is_dialog = IsScreenPresent( CLIENT_SCREEN_DIALOG );
    bool is_barter = IsScreenPresent( CLIENT_SCREEN_BARTER );
    if( (how_say == SAY_DIALOG || how_say == SAY_APPEND) && (is_dialog || is_barter) )
    {
        CritterCl* dialogNpc = GetCritter( DlgNpcId );
        FormatTags( fstr, MAX_FOTEXT, Chosen, dialogNpc, "" );

        if( is_dialog )
        {
            if( how_say == SAY_APPEND )
                DlgMainText += fstr;
            else
                DlgMainText = fstr;
            DlgMainTextLinesReal = SprMngr.GetLinesCount( DlgWText.W(), 0, DlgMainText.c_str(), dialogFont );
        }
        else if( is_barter )
        {
            if( how_say == SAY_APPEND )
                BarterText += fstr;
            else
                BarterText = fstr;
            DlgMainTextLinesReal = SprMngr.GetLinesCount( DlgWText.W(), 0, BarterText.c_str(), dialogFont);
        }
        if( how_say != SAY_APPEND )
            DlgMainTextCur = 0;
    }

    // Encounter question
    if( how_say >= SAY_ENCOUNTER_ANY && how_say <= SAY_ENCOUNTER_TB && IsMainScreen( CLIENT_MAIN_SCREEN_WORLDMAP ) )
    {
        ShowScreen( CLIENT_SCREEN_DIALOGBOX );
        if( how_say == SAY_ENCOUNTER_ANY )
        {
            DlgboxType = DIALOGBOX_ENCOUNTER_ANY;
            DlgboxButtonText[0] = MsgGame->GetStr( STR_DIALOGBOX_ENCOUNTER_RT );
            DlgboxButtonText[1] = MsgGame->GetStr( STR_DIALOGBOX_ENCOUNTER_TB );
            DlgboxButtonText[2] = MsgGame->GetStr( STR_DIALOGBOX_CANCEL );
            DlgboxButtonsCount = 3;
        }
        else if( how_say == SAY_ENCOUNTER_RT )
        {
            DlgboxType = DIALOGBOX_ENCOUNTER_RT;
            DlgboxButtonText[0] = MsgGame->GetStr( STR_DIALOGBOX_ENCOUNTER_RT );
            DlgboxButtonText[1] = MsgGame->GetStr( STR_DIALOGBOX_CANCEL );
            DlgboxButtonsCount = 2;
        }
        else
        {
            DlgboxType = DIALOGBOX_ENCOUNTER_TB;
            DlgboxButtonText[0] = MsgGame->GetStr( STR_DIALOGBOX_ENCOUNTER_TB );
            DlgboxButtonText[1] = MsgGame->GetStr( STR_DIALOGBOX_CANCEL );
            DlgboxButtonsCount = 2;
        }
        DlgboxWait = Timer::GameTick() + GM_ANSWER_WAIT_TIME;
        Str::Copy( DlgboxText, fstr );
    }

    // FixBoy result
    if( how_say == SAY_FIX_RESULT )
        FixResultStr = fstr;

    // Dialogbox
    if( how_say == SAY_DIALOGBOX_TEXT )
        Str::Copy( DlgboxText, fstr );
    else if( how_say >= SAY_DIALOGBOX_BUTTON( 0 ) && how_say < SAY_DIALOGBOX_BUTTON( MAX_DLGBOX_BUTTONS ) )
        DlgboxButtonText[how_say - SAY_DIALOGBOX_BUTTON( 0 )] = fstr;

    // Say box
    if( how_say == SAY_SAY_TITLE )
        SayTitle = fstr;
    else if( how_say == SAY_SAY_TEXT )
        SayText = fstr;

    FlashGameWindow();
}

void FOClient::OnMapText( const char* str, uint16 hx, uint16 hy, uint color, uint16 intellect )
{
    uint          len = Str::Length( str );
    uint          text_delay = GameOpt.TextDelay + len * 100;
    ScriptString* sstr = new ScriptString( str );
    if( Script::PrepareContext( ClientFunctions.MapMessage, _FUNC_, "Game" ) )
    {
        Script::SetArgObject( sstr );
        Script::SetArgAddress( &hx );
        Script::SetArgAddress( &hy );
        Script::SetArgAddress( &color );
        Script::SetArgAddress( &text_delay );
        Script::RunPrepared();
        if( !Script::GetReturnedBool() )
        {
            sstr->Release();
            return;
        }
    }

    char formattedText[MAX_FOTEXT];
    Str::Copy( formattedText, sstr->c_str() );
    sstr->Release();

    FmtTextIntellect( formattedText, intellect );

    MapText t;
    t.HexX = hx;
    t.HexY = hy;
    t.Color = (color ? color : COLOR_TEXT);
    t.Fade = false;
    t.StartTick = Timer::GameTick();
    t.Tick = text_delay;
    t.Text = formattedText;
    t.Pos = HexMngr.GetRectForText( hx, hy );
    t.EndPos = t.Pos;
    auto it = std::find( GameMapTexts.begin(), GameMapTexts.end(), t );
    if( it != GameMapTexts.end() )
        GameMapTexts.erase( it );
    GameMapTexts.push_back( t );

    FlashGameWindow();
}

void FOClient::Net_OnMapText()
{
    uint   msg_len;
    uint16 hx, hy;
    uint   color;
    uint16 len;
    char   str[MAX_FOTEXT + 1];
    uint16 intellect;
    bool   unsafe_text;

    Bin >> msg_len;
    Bin >> hx;
    Bin >> hy;
    Bin >> color;

    Bin >> len;
    Bin.Pop( str, min( len, uint16( MAX_FOTEXT ) ) );
    if( len > MAX_FOTEXT )
        Bin.Pop( Str::GetBigBuf(), len - MAX_FOTEXT );
    str[min( len, uint16( MAX_FOTEXT ) )] = 0;

    Bin >> intellect;
    Bin >> unsafe_text;

    CHECK_IN_BUFF_ERROR;

    if( hx >= HexMngr.GetMaxHexX() || hy >= HexMngr.GetMaxHexY() )
    {
        WriteLogF( _FUNC_, " - Invalid coords, hx<%u>, hy<%u>, text<%s>.\n", hx, hy, str );
        return;
    }

    if( unsafe_text )
        Keyb::EraseInvalidChars( str, KIF_NO_SPEC_SYMBOLS );

    OnMapText( str, hx, hy, color, intellect );
}

void FOClient::Net_OnMapTextMsg()
{
    uint16 hx, hy;
    uint   color;
    uint16 msg_num;
    uint   num_str;

    Bin >> hx;
    Bin >> hy;
    Bin >> color;
    Bin >> msg_num;
    Bin >> num_str;

    if( msg_num >= TEXTMSG_MAX )
    {
        WriteLogF( _FUNC_, " - Msg num invalid value, num<%u>.\n", msg_num );
        return;
    }

    static char str[MAX_FOTEXT];
    Str::Copy( str, CurLang.Msg[msg_num].GetStr( num_str ) );
    FormatTags( str, MAX_FOTEXT, Chosen, NULL, "" );

    OnMapText( str, hx, hy, color, 0 );
}

void FOClient::Net_OnMapTextMsgLex()
{
    uint   msg_len;
    uint16 hx, hy;
    uint   color;
    uint16 msg_num;
    uint   num_str;
    uint16 lexems_len;

    Bin >> msg_len;
    Bin >> hx;
    Bin >> hy;
    Bin >> color;
    Bin >> msg_num;
    Bin >> num_str;
    Bin >> lexems_len;

    char messageLexems[MAX_DLG_LEXEMS_TEXT + 1] = { 0 };
    if( lexems_len && lexems_len <= MAX_DLG_LEXEMS_TEXT )
    {
        Bin.Pop( messageLexems, lexems_len );
        messageLexems[lexems_len] = '\0';
    }

    CHECK_IN_BUFF_ERROR;

    if( msg_num >= TEXTMSG_MAX )
    {
        WriteLogF( _FUNC_, " - Msg num invalid value, num<%u>.\n", msg_num );
        return;
    }

    char str[MAX_FOTEXT];
    Str::Copy( str, CurLang.Msg[msg_num].GetStr( num_str ) );
    FormatTags( str, MAX_FOTEXT, Chosen, NULL, messageLexems );

    OnMapText( str, hx, hy, color, 0 );
}

void FOClient::Net_OnChosenTalk()
{
    uint  msg_len;
    uint8 is_npc;
    uint  talk_id;
    //uint8 count_answ;
    uint  text_id;
    uint  talk_time;

    Bin >> msg_len;
    Bin >> is_npc;
    Bin >> talk_id;
    Bin >> count_answ;

    DlgCurAnswPage = 0;
    DlgMaxAnswPage = 0;
    DlgAllAnswers.clear();
    DlgAnswers.clear();
	answers_texts.clear();

    if( !count_answ )
    {
        // End dialog or barter
        if( IsScreenPresent( CLIENT_SCREEN_DIALOG ) )
            HideScreen( CLIENT_SCREEN_DIALOG );
        if( IsScreenPresent( CLIENT_SCREEN_BARTER ) )
            HideScreen( CLIENT_SCREEN_BARTER );
        return;
    }

    // Text params
    uint16 lexems_len;
    memset(lexems, 0, MAX_DLG_LEXEMS_TEXT + 1);
    Bin >> lexems_len;
    if( lexems_len && lexems_len <= MAX_DLG_LEXEMS_TEXT )
    {
        Bin.Pop( lexems, lexems_len );
        lexems[lexems_len] = '\0';
    }

    // Find critter
    DlgIsNpc = is_npc;
    DlgNpcId = talk_id;
    npc = (is_npc ? GetCritter( talk_id ) : NULL);

    // Avatar
    DlgAvatarPic = NULL;
    if( npc && npc->Avatar.length() )
        DlgAvatarPic = ResMngr.GetAnim( Str::GetHash( npc->Avatar.c_str() ), 0, RES_IFACE_EXT );

    // Main text
    Bin >> text_id;

    char str[MAX_FOTEXT];
    Str::Copy( str, MsgDlg->GetStr( text_id ) );
    FormatTags( str, MAX_FOTEXT, Chosen, npc, lexems );
    DlgMainText = str;
    DlgMainTextCur = 0;
    DlgMainTextLinesReal = SprMngr.GetLinesCount( DlgWText.W(), 0, str, dialogFont);

    // Answers
    //UIntVec answers_texts;
    for( int i = 0; i < count_answ; i++ )
    {
        Bin >> text_id;
        answers_texts.push_back( text_id );
    }

    const char answ_beg[] = { ' ', ' ', '\x95', ' ', 0 };
    const char page_up[] = { (char)TEXT_SYMBOL_UP, (char)TEXT_SYMBOL_UP, (char)TEXT_SYMBOL_UP, 0 };
    const int  page_up_height = SprMngr.GetLinesHeight( DlgAnswText.W(), 0, page_up, dialogFont);
    const char page_down[] = { (char)TEXT_SYMBOL_DOWN, (char)TEXT_SYMBOL_DOWN, (char)TEXT_SYMBOL_DOWN, 0 };
    const int  page_down_height = SprMngr.GetLinesHeight( DlgAnswText.W(), 0, page_down, dialogFont);

    int        line = 0, height = 0, page = 0, answ = 0;
    while( true )
    {
        Rect pos(
            DlgAnswText.L + DlgNextAnswX* line,
            DlgAnswText.T + DlgNextAnswY* line + height,
            DlgAnswText.R + DlgNextAnswX* line,
            DlgAnswText.T + DlgNextAnswY* line + height );

        // Up arrow
        if( page && !line )
        {
            height += page_up_height;
            pos.B += page_up_height;
            line++;
            DlgAllAnswers.push_back( Answer( page, pos, page_up, -1 ) );
            continue;
        }

        Str::Copy( str, MsgDlg->GetStr( answers_texts[answ] ) );
        FormatTags( str, MAX_FOTEXT, Chosen, npc, lexems );
        Str::Insert( str, answ_beg );      // TODO: GetStr

        height += SprMngr.GetLinesHeight( DlgAnswText.W(), 0, str, dialogFont);
        pos.B = DlgAnswText.T + DlgNextAnswY * line + height;

        if( pos.B >= DlgAnswText.B && line > 1 )
        {
            // Down arrow
            Answer& answ_prev = DlgAllAnswers.back();
            if( line > 2 && DlgAnswText.B - answ_prev.Position.B < page_down_height )     // Check free space
            {
                // Not enough space
                // Migrate last answer to next page
                DlgAllAnswers.pop_back();
                pos = answ_prev.Position;
                pos.B = pos.T + page_down_height;
                DlgAllAnswers.push_back( Answer( page, pos, page_down, -2 ) );
                answ--;
            }
            else
            {
                // Add down arrow
                pos.B = pos.T + page_down_height;
                DlgAllAnswers.push_back( Answer( page, pos, page_down, -2 ) );
            }

            page++;
            height = 0;
            line = 0;
            DlgMaxAnswPage = page;
        }
        else
        {
            // Answer
            DlgAllAnswers.push_back( Answer( page, pos, str, answ ) );
            line++;
            answ++;
            if( answ >= count_answ )
                break;
        }
    }

    Bin >> talk_time;

    DlgCollectAnswers( false );
    if( talk_time )
        DlgEndTick = Timer::GameTick() + talk_time;
    else
        DlgEndTick = 0;
    if( IsScreenPresent( CLIENT_SCREEN_BARTER ) )
        HideScreen( CLIENT_SCREEN_BARTER );
    ShowScreen( CLIENT_SCREEN_DIALOG );
}

void FOClient::Net_OnShowScreen()
{
    int  screen_type;
    uint param;
    bool need_answer;
    Bin >> screen_type;
    Bin >> param;
    Bin >> need_answer;

    // Close current
    switch( screen_type )
    {
        case SHOW_SCREEN_TIMER:
        case SHOW_SCREEN_DIALOGBOX:
        case SHOW_SCREEN_SKILLBOX:
        case SHOW_SCREEN_BAG:
        case SHOW_SCREEN_SAY:
            ShowScreen( CLIENT_SCREEN_NONE );
            break;
        default:
            ShowScreen( CLIENT_SCREEN_NONE );
            break;
    }

    // Open new
    switch( screen_type )
    {
        case SHOW_SCREEN_TIMER:
            TimerStart( 0, ResMngr.GetInvAnim( param ), 0 );
            break;
        case SHOW_SCREEN_DIALOGBOX:
            ShowScreen( CLIENT_SCREEN_DIALOGBOX );
            DlgboxWait = 0;
            DlgboxText[0] = 0;
            DlgboxType = DIALOGBOX_MANUAL;
            if( param >= MAX_DLGBOX_BUTTONS )
                param = MAX_DLGBOX_BUTTONS - 1;
            DlgboxButtonsCount = param + 1;
            for( uint i = 0; i < DlgboxButtonsCount; i++ )
                DlgboxButtonText[i] = "";
            DlgboxButtonText[param] = MsgGame->GetStr( STR_DIALOGBOX_CANCEL );
            break;
        case SHOW_SCREEN_SKILLBOX:
            SboxUseOn.Clear();
            ShowScreen( CLIENT_SCREEN_SKILLBOX );
            break;
        case SHOW_SCREEN_BAG:
            UseSelect.Clear();
            ShowScreen( CLIENT_SCREEN_USE );
            break;
        case SHOW_SCREEN_SAY:
            ShowScreen( CLIENT_SCREEN_SAY );
            SayType = DIALOGSAY_TEXT;
            SayText = "";
            if( param )
                SayOnlyNumbers = true;
            break;
        case SHOW_SCREEN_ELEVATOR:
            ElevatorGenerate( param );
            break;
        // Just open
        case SHOW_SCREEN_INVENTORY:
            ShowScreen( CLIENT_SCREEN_INVENTORY );
            return;
        case SHOW_SCREEN_CHARACTER:
            ShowScreen( CLIENT_SCREEN_CHARACTER );
            return;
        case SHOW_SCREEN_FIXBOY:
            ShowScreen( CLIENT_SCREEN_FIXBOY );
            return;
        case SHOW_SCREEN_PIPBOY:
            ShowScreen( CLIENT_SCREEN_PIPBOY );
            return;
        case SHOW_SCREEN_MINIMAP:
            ShowScreen( CLIENT_SCREEN_MINIMAP );
            return;
        case SHOW_SCREEN_CLOSE:
            return;
        default:
            return;
    }

    ShowScreenType = screen_type;
    ShowScreenParam = param;
    ShowScreenNeedAnswer = need_answer;
}
