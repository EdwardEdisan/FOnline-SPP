#include "Core.h"

#include "Client.h"
#include "LocalSession.h"
#include "GameOptions.h"
#include "Log.h"
#include "MsgStr.h"
#include "ResourceManager.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

static Rect AlarmButton( Rect& clock )
{
    return Rect( clock[2] + 5, clock[1] - 3, clock[2] + 87, clock[3] + 1 );
}

static Rect RestRow( Rect& screen, int row )
{
    const int height = screen.H() / (Rest::Count + 4);
    const int top = screen[1] + (row + 2) * height;
    return Rect( screen[0], top, screen[2], top + height - 1 );
}

void FOClient::PipDraw()
{
    SprMngr.DrawSprite( PipPMain, PipWMain[0] + PipX, PipWMain[1] + PipY );
    if( !Chosen )
        return;

    switch( IfaceHold )
    {
        case IFACE_PIP_STATUS:
            SprMngr.DrawSprite( PipPBStatusDn, PipBStatus[0] + PipX, PipBStatus[1] + PipY );
            break;
        // case IFACE_PIP_GAMES: SprMngr.DrawSprite(PipPBGamesDn,PipBGames[0]+PipX,PipBGames[1]+PipY); break;
        case IFACE_PIP_AUTOMAPS:
            SprMngr.DrawSprite( PipPBAutomapsDn, PipBAutomaps[0] + PipX, PipBAutomaps[1] + PipY );
            break;
        case IFACE_PIP_ARCHIVES:
            SprMngr.DrawSprite( PipPBArchivesDn, PipBArchives[0] + PipX, PipBArchives[1] + PipY );
            break;
        case IFACE_PIP_CLOSE:
            SprMngr.DrawSprite( PipPBCloseDn, PipBClose[0] + PipX, PipBClose[1] + PipY );
            break;
        default:
            break;
    }

    int scr = -(int)PipScroll[PipMode];
    Rect& r = PipWMonitor;
    int ml = SprMngr.GetLinesCount( 0, r.H(), NULL, pipboyFont);
    int h = r.H() / ml;
    #define PIP_DRAW_TEXT( text, flags, color, font ) \
        do { if( scr >= 0 && scr < ml )         \
                 SprMngr.DrawStr( Rect( r[0], r[1] + scr * h, r[2], r[1] + scr * h + h, PipX, PipY ), text, flags, color, font ); } while( 0 )
    #define PIP_DRAW_TEXTR( text, flags, color, font ) \
        do { if( scr >= 0 && scr < ml )          \
                 SprMngr.DrawStr( Rect( r[2] - r.W() / 3, r[1] + scr * h, r[2], r[1] + scr * h + h, PipX, PipY ), text, flags, color, font); } while( 0 )
	#define PIP_DRAW_QUESTS_TEXT( text, flags, color, font ) \
        do { if( scr >= 0 && scr < ml - 2 )         \
                 SprMngr.DrawStr( Rect( r[0], r[1] + (scr + 2) * h, r[2], r[1] + (scr + 2) * h + h, PipX, PipY ), text, flags, color, font ); } while( 0 )


    switch( PipMode )
    {
        case PIP__ALARM:
        {
            static const char* options[Rest::Count] = {
                "10 minutes", "30 minutes", "1 hour", "2 hours", "3 hours", "4 hours", "5 hours", "6 hours",
                "Until morning     06:00", "Until noon        12:00", "Until evening     18:00", "Until midnight    00:00",
                "Until healed", "Until party is healed"
            };
            auto line = [&]( int row, const char* text, uint color ) {
                SprMngr.DrawStr( Rect( RestRow( r, row ), PipX, PipY ), text, FONT_FLAG_CENTERX, color, pipboyFont );
            };
            const uint gold = 0xFFF8F993;
            const int state = LocalSession::RestState();
            const bool busy = state == Rest::Running || state == Rest::Requested || state == Rest::Cancel;
            line( -2, "ALARM CLOCK", gold );
            line( -1, Str::FormatBuf( "%02d:%02d     HP %d/%d", GameOpt.Hour, GameOpt.Minute,
                  Chosen->GetParam( ST_CURRENT_HP ), Chosen->GetParam( ST_MAX_LIFE ) ), COLOR_IFACE );
            for( int i = 0; i < Rest::Count; ++i )
                line( i, options[i], busy ? COLOR_TEXT_DGREEN : IsCurInRect( RestRow( r, i ), PipX, PipY ) ? gold : COLOR_IFACE );
            const char* info = "Choose a rest duration";
            if( busy ) info = "Resting  -  Esc to cancel";
            else if( state == Rest::Complete ) info = "Rest complete";
            else if( state == Rest::Unsafe ) info = "Cannot rest here or while moving";
            else if( state == Rest::Interrupted ) info = "Rest interrupted";
            else if( state == Rest::CannotHeal ) info = "Cannot heal by resting";
            line( Rest::Count, info, gold );
            const int elapsed = LocalSession::RestElapsed();
            if( elapsed ) line( Rest::Count + 1, Str::FormatBuf( "Elapsed %dh %02dm", elapsed / 3600, elapsed / 60 % 60 ), COLOR_IFACE );
            break;
        }
        case PIP__NONE:
        {
            SpriteInfo* si = SprMngr.GetSpriteInfo( PipPWMonitor->GetCurSprId() );
            SprMngr.DrawSprite( PipPWMonitor, PipWMonitor[0] + (PipWMonitor[2] - PipWMonitor[0] - si->Width) / 2 + PipX, PipWMonitor[1] + (PipWMonitor[3] - PipWMonitor[1] - si->Height) / 2 + PipY );
            break;
        }
        case PIP__STATUS:
        {
			SprMngr.DrawStr(Rect(IntWPipQuestTabAll, PipX, PipY), "All", FONT_FLAG_CENTERX, activeQuestTab == FOClient::ActiveQuestTab::ALL ? 0xFFF8F993 : COLOR_TEXT_DGREEN, pipboyFont);
			SprMngr.DrawStr(Rect(IntWPipQuestTabActive, PipX, PipY), "Active", FONT_FLAG_CENTERX, activeQuestTab == FOClient::ActiveQuestTab::ACTIVE ? 0xFFF8F993 : COLOR_TEXT_DGREEN, pipboyFont);
			SprMngr.DrawStr(Rect(IntWPipQuestTabJobs, PipX, PipY), "Jobs", FONT_FLAG_CENTERX, activeQuestTab == FOClient::ActiveQuestTab::JOBS ? 0xFFF8F993 : COLOR_TEXT_DGREEN, pipboyFont);
			SprMngr.DrawStr(Rect(IntWPipQuestTabCompleted, PipX, PipY), "Completed", FONT_FLAG_CENTERX, activeQuestTab == FOClient::ActiveQuestTab::COMPLETED ? 0xFFF8F993 : COLOR_TEXT_DGREEN, pipboyFont);
			SprMngr.DrawStr(Rect(IntWPipQuestTabFailed, PipX, PipY), "Failed", FONT_FLAG_CENTERX, activeQuestTab == FOClient::ActiveQuestTab::FAILED ? 0xFFF8F993 : COLOR_TEXT_DGREEN, pipboyFont);
			QuestTabMap* tabs = QuestMngr.GetTabs();
            for( auto it = tabs->begin(), end = tabs->end(); it != end; ++it )
            {
				uint color = COLOR_TEXT;
				QuestTab* tab = &((*it).second);
				Quest* quest = &((tab->GetQuests())->front());
				if (quest != NULL) {
					if (activeQuestTab == FOClient::ActiveQuestTab::ACTIVE) {
						if (quest->progress == SOFT_COMPLETED || quest->progress == HARD_COMPLETED ||
							quest->progress == SOFT_FAILED || quest->progress == HARD_FAILED) {
							continue;
						}
					}
					if (activeQuestTab == FOClient::ActiveQuestTab::JOBS) {
						if (quest->type != JOB) {
							continue;
						}
					}
					if (activeQuestTab == FOClient::ActiveQuestTab::COMPLETED) {
						if (quest->progress != SOFT_COMPLETED && quest->progress != HARD_COMPLETED) {
							continue;
						}
					}
					if (activeQuestTab == FOClient::ActiveQuestTab::FAILED) {
						if (quest->progress != SOFT_FAILED && quest->progress != HARD_FAILED) {
							continue;
						}
					}
					color = quest->getQuestColor();
				}
				else {
					WriteLogF(_FUNC_, " PIP__STATUS_QUESTS: '&((tab->GetQuests())->front());' == NULL\n");
				}
				PIP_DRAW_QUESTS_TEXT(QuestManager::removeFormat((*it).first).c_str(), FONT_FLAG_NOBREAK, color, pipboyFont);
                scr++;
            }

            // Scores title
            scr++;
			PIP_DRAW_QUESTS_TEXT( FmtGameText( STR_PIP_SCORES ), FONT_FLAG_CENTERX, COLOR_TEXT_DGREEN, pipboyFont);
            break;
        }
        case PIP__STATUS_QUESTS:
        {
            QuestTab* tab = QuestMngr.GetTab( QuestNumTab );
            if( !tab )
                break;
            const auto tabText = QuestManager::removeFormat( tab->GetText() );
            auto& quests = *tab->GetQuests();
            const uint color = quests.empty() ? 0U : quests.front().getQuestColor();
            SprMngr.DrawStr( Rect( PipWMonitor, PipX, PipY ), tabText.c_str(), FONT_FLAG_SKIPLINES( PipScroll[PipMode] ), color, pipboyFont);
            break;
        }
        case PIP__STATUS_SCORES:
        {
            bool is_first_title = true;
            char last_title[256];
            for( int i = 0; i < SCORES_MAX; i++ )
            {
                if( MsgGame->Count( STR_SCORES_TITLE_( i ) ) )
                    Str::Copy( last_title, MsgGame->GetStr( STR_SCORES_TITLE_( i ) ) );
                char* name = &BestScores[i][0];
                if( !name[0] )
                    continue;
                if( last_title[0] )
                {
                    if( !is_first_title )
                        scr++;
                    PIP_DRAW_TEXT( last_title, FONT_FLAG_CENTERX, COLOR_TEXT_DGREEN, pipboyFont);
                    scr += 2;
                    last_title[0] = '\0';
                    is_first_title = false;
                }
                PIP_DRAW_TEXT( MsgGame->GetStr( STR_SCORES_NAME_( i ) ), FONT_FLAG_CENTERX, COLOR_TEXT, pipboyFont);
                scr++;
                PIP_DRAW_TEXT( name, FONT_FLAG_CENTERX, COLOR_TEXT, pipboyFont);
                scr++;
            }
            break;
        }
//	case PIP__GAMES:
//		break;
        case PIP__AUTOMAPS:
        {
            PIP_DRAW_TEXT( FmtGameText( STR_PIP_MAPS ), FONT_FLAG_CENTERX, COLOR_TEXT_DGREEN, pipboyFont);
            scr += 2;
            for( uint i = 0, j = (uint)Automaps.size(); i < j; i++ )
            {
                Automap& amap = Automaps[i];
                PIP_DRAW_TEXT( amap.LocName.c_str(), FONT_FLAG_CENTERX, COLOR_TEXT, pipboyFont);
                scr++;

                for( uint k = 0, l = (uint)amap.MapNames.size(); k < l; k++ )
                {
                    PIP_DRAW_TEXT( amap.MapNames[k].c_str(), FONT_FLAG_CENTERX, COLOR_TEXT_GREEN, pipboyFont);
                    scr++;
                }
                scr++;
            }
            break;
        }
        case PIP__AUTOMAPS_LOC:
        {
            SprMngr.DrawStr( Rect( PipWMonitor, PipX, PipY ), MsgGM->GetStr( STR_GM_INFO_( AutomapSelected.LocPid ) ), FONT_FLAG_SKIPLINES( PipScroll[PipMode] ) | FONT_FLAG_ALIGN );
            break;
        }
        case PIP__AUTOMAPS_MAP:
        {
            uint16 map_pid = AutomapSelected.MapPids[AutomapSelected.CurMap];
            const char* map_name = AutomapSelected.MapNames[AutomapSelected.CurMap].c_str();

            scr = 0;
            PIP_DRAW_TEXT( map_name, FONT_FLAG_CENTERX, COLOR_TEXT_GREEN, pipboyFont);
            scr += 2;

            // Draw already builded minimap
            if( map_pid == AutomapCurMapPid )
            {
                RectF stencil( (float)(PipWMonitor.L + PipX), (float)(PipWMonitor.T + PipY), (float)(PipWMonitor.R + PipX), (float)(PipWMonitor.B + PipY) );
                PointF offset( AutomapScrX, AutomapScrY );
                SprMngr.DrawPoints( AutomapPoints, DRAW_PRIMITIVE_LINELIST, &AutomapZoom, &stencil, &offset );
                break;
            }

            // Check wait of data
            if( AutomapWaitPids.count( map_pid ) )
            {
                PIP_DRAW_TEXT( MsgGame->GetStr( STR_AUTOMAP_LOADING ), FONT_FLAG_CENTERX, COLOR_TEXT, pipboyFont);
                break;
            }

            // Try load map
            uint16 maxhx, maxhy;
            ItemVec items;
            if( !HexMngr.GetMapData( map_pid, items, maxhx, maxhy ) )
            {
                // Check for already received
                if( AutomapReceivedPids.count( map_pid ) )
                {
                    PIP_DRAW_TEXT( MsgGame->GetStr( STR_AUTOMAP_LOADING_ERROR ), FONT_FLAG_CENTERX, COLOR_TEXT, pipboyFont);
                    break;
                }

                Net_SendGiveMap( true, map_pid, AutomapSelected.LocId, 0, 0, 0 );
                AutomapWaitPids.insert( map_pid );
                break;
            }

            // Build minimap
            AutomapPoints.clear();
            AutomapScrX = (float)(PipX - maxhx * 2 / 2 + PipWMonitor.W() / 2);
            AutomapScrY = (float)(PipY - maxhy * 2 / 2 + PipWMonitor.H() / 2);
            for( auto it = items.begin(), end = items.end(); it != end; ++it )
            {
                Item& item = *it;
                uint16 pid = item.GetProtoId();
                if( pid == SP_SCEN_IBLOCK || pid == SP_MISC_SCRBLOCK )
                    continue;

                uint color;
                if( pid == SP_GRID_EXITGRID )
                    color = 0x3FFF7F00;
                else if( item.Proto->IsWall() )
                    color = 0xFF00FF00;
                else if( item.Proto->IsScen() )
                    color = 0x7F00FF00;
                else if( item.Proto->IsGrid() )
                    color = 0x7F00FF00;
                else
                    continue;

                int x = PipWMonitor.L + maxhx * 2 - item.AccHex.HexX * 2;
                int y = PipWMonitor.T + item.AccHex.HexY * 2;

                AutomapPoints.push_back( PrepPoint( x, y, color ) );
                AutomapPoints.push_back( PrepPoint( x + 1, y + 1, color ) );
            }
            AutomapCurMapPid = map_pid;
            AutomapZoom = 1.0f;
            break;
        }
        case PIP__ARCHIVES:
        {
            PIP_DRAW_TEXT( FmtGameText( STR_PIP_INFO ), FONT_FLAG_CENTERX, COLOR_TEXT_DGREEN, pipboyFont);
            scr++;
            for( int i = 0; i < MAX_HOLO_INFO; i++ )
            {
                uint num = HoloInfo[i];
                if( !num )
                {
                    scr++;
                    continue;
                }
                PIP_DRAW_TEXT( GetHoloText( STR_HOLO_INFO_NAME_( num ) ), 0, COLOR_TEXT, pipboyFont);
                scr++;
            }
            break;
        }
        case PIP__ARCHIVES_INFO:
        {
            SprMngr.DrawStr( Rect( PipWMonitor, PipX, PipY ), GetHoloText( STR_HOLO_INFO_DESC_( PipInfoNum ) ), FONT_FLAG_SKIPLINES( PipScroll[PipMode] ) | FONT_FLAG_ALIGN );
            break;
        }
        default:
            break;
    }

    if( LocalSession::CanEdit() )
    {
        Rect button = AlarmButton( PipWTime );
        SprMngr.DrawStr( Rect( button, PipX, PipY ), "[ALARM]", FONT_FLAG_CENTERX,
                         IsCurInRect( button, PipX, PipY ) ? 0xFFF8F993 : COLOR_IFACE, pipboyFont );
    }
    // Time
    SprMngr.DrawStr( Rect( PipWTime, PipX, PipY ), Str::FormatBuf( "%02d", GameOpt.Day ), 0, COLOR_IFACE, FONT_TYPE_NUM );                            // Day
    const int mval = '0' + GameOpt.Month - 1 + 0x30;                                                                                                       // Month
    SprMngr.DrawStr( Rect( PipWTime, PipX + 26, PipY + 1 ), Str::FormatBuf( "%c", mval ), 0, COLOR_IFACE, FONT_TYPE_NUM );                            // Month
    SprMngr.DrawStr( Rect( PipWTime, PipX + 63, PipY ), Str::FormatBuf( "%04d", GameOpt.Year ), 0, COLOR_IFACE, FONT_TYPE_NUM );                      // Year
    SprMngr.DrawStr( Rect( PipWTime, PipX + 135, PipY ), Str::FormatBuf( "%02d%02d", GameOpt.Hour, GameOpt.Minute ), 0, COLOR_IFACE, FONT_TYPE_NUM ); // Hour,Minute
}

void FOClient::PipLMouseDown()
{
    IfaceHold = IFACE_NONE;
    if( !Chosen )
        return;
    Rect& r = PipWMonitor;
    int ml = SprMngr.GetLinesCount( 0, r.H(), NULL, pipboyFont);
    int h = r.H() / ml;
    int scr = -(int)PipScroll[PipMode];

    if( LocalSession::CanEdit() && (IsCurInRect( AlarmButton( PipWTime ), PipX, PipY ) || IsCurInRect( PipWTime, PipX, PipY )) )
    {
        PipMode = PIP__ALARM;
        return;
    }
    if( PipMode == PIP__ALARM && IsCurInRect( r, PipX, PipY ) )
    {
        for( int i = 0; i < Rest::Count; ++i )
            if( IsCurInRect( RestRow( r, i ), PipX, PipY ) ) LocalSession::RequestRest( i );
        return;
    }
    if( IsCurInRect( PipBStatus, PipX, PipY ) )
        IfaceHold = IFACE_PIP_STATUS;
    // else if(IsCurInRect(PipBGames,PipX,PipY)) PipHold=IFACE_PIP_GAMES;
    else if( IsCurInRect( PipBAutomaps, PipX, PipY ) )
        IfaceHold = IFACE_PIP_AUTOMAPS;
    else if( IsCurInRect( PipBArchives, PipX, PipY ) )
        IfaceHold = IFACE_PIP_ARCHIVES;
    else if( IsCurInRect( PipBClose, PipX, PipY ) )
        IfaceHold = IFACE_PIP_CLOSE;
    else if( IsCurInRect( PipWMonitor, PipX, PipY ) )
    {
        switch( PipMode )
        {
            case PIP__STATUS:
            {
				scr += 2;
                int scr_ = scr;
				int skipped = 0;

				RecalcPipQuestTabRectangles();

				if (IsCurInRect(IntWPipQuestTabs, PipX, PipY)) {
					if (IsCurInRect(IntWPipQuestTabAll, PipX, PipY)) {
						activeQuestTab = FOClient::ActiveQuestTab::ALL;
						PipScroll[PipMode] = 0;
					}
					else if (IsCurInRect(IntWPipQuestTabActive, PipX, PipY)) {
						activeQuestTab = FOClient::ActiveQuestTab::ACTIVE;
						PipScroll[PipMode] = 0;
					}
					else if (IsCurInRect(IntWPipQuestTabJobs, PipX, PipY)) {
						activeQuestTab = FOClient::ActiveQuestTab::JOBS;
						PipScroll[PipMode] = 0;
					}
					else if (IsCurInRect(IntWPipQuestTabCompleted, PipX, PipY)) {
						activeQuestTab = FOClient::ActiveQuestTab::COMPLETED;
						PipScroll[PipMode] = 0;
					}
					else if (IsCurInRect(IntWPipQuestTabFailed, PipX, PipY)) {
						activeQuestTab = FOClient::ActiveQuestTab::FAILED;
						PipScroll[PipMode] = 0;
					}
					return;
				}
                QuestTabMap* tabs = QuestMngr.GetTabs();
                for( auto it = tabs->begin(), end = tabs->end(); it != end; ++it )
                {
					QuestTab* tab = &((*it).second);
					Quest* quest = &((tab->GetQuests())->front());
					if (quest != NULL) {
						if (activeQuestTab == FOClient::ActiveQuestTab::ACTIVE) {
							if (quest->progress == SOFT_COMPLETED || quest->progress == HARD_COMPLETED ||
								quest->progress == SOFT_FAILED || quest->progress == HARD_FAILED) {
								skipped++;
								continue;
							}
						}
						if (activeQuestTab == FOClient::ActiveQuestTab::JOBS) {
							if (quest->type != JOB) {
								skipped++;
								continue;
							}
						}
						if (activeQuestTab == FOClient::ActiveQuestTab::COMPLETED) {
							if (quest->progress != SOFT_COMPLETED && quest->progress != HARD_COMPLETED) {
								skipped++;
								continue;
							}
						}
						if (activeQuestTab == FOClient::ActiveQuestTab::FAILED) {
							if (quest->progress != SOFT_FAILED && quest->progress != HARD_FAILED) {
								skipped++;
								continue;
							}
						}
					}

                    if( scr >= 0 && scr < ml && IsCurInRect( Rect( r[0], r[1] + scr * h, r[2], r[1] + scr * h + h ), PipX, PipY ) )
                    {
						QuestNumTab = scr - scr_ + skipped;
						PipMode = PIP__STATUS_QUESTS;
                        PipScroll[PipMode] = 0;
						break;
                    }
                    scr++;
                }
                if( PipMode == PIP__STATUS )
                {
                    scr++;
                    if( scr >= 0 && scr < ml && IsCurInRect( Rect( r[0], r[1] + scr * h, r[2], r[1] + scr * h + h ), PipX, PipY ) )
                    {
						PipMode = PIP__STATUS_SCORES;
                        PipScroll[PipMode] = 0;
                        if( Timer::FastTick() >= ScoresNextUploadTick )
                        {
                            Net_SendGetScores();
                            ScoresNextUploadTick = Timer::FastTick() + SCORES_SEND_TIME;
                        }
                        break;
                    }
                }
                break;
            }
//		case PIP__GAMES:
//			PipMode=PIP__STATUS;
//			break;
            case PIP__AUTOMAPS:
            {
                scr += 2;
                for( uint i = 0, j = (uint)Automaps.size(); i < j; i++ )
                {
                    Automap& amap = Automaps[i];

                    if( scr >= 0 && scr < ml && IsCurInRect( Rect( r[0], r[1] + scr * h, r[2], r[1] + scr * h + h ), PipX, PipY ) )
                    {
                        PipMode = PIP__AUTOMAPS_LOC;
                        AutomapSelected = amap;
                        PipScroll[PipMode] = 0;
                        break;
                    }
                    scr++;

                    for( uint k = 0, l = (uint)amap.MapNames.size(); k < l; k++ )
                    {
                        if( scr >= 0 && scr < ml && IsCurInRect( Rect( r[0], r[1] + scr * h, r[2], r[1] + scr * h + h ), PipX, PipY ) )
                        {
                            PipMode = PIP__AUTOMAPS_MAP;
                            AutomapSelected = amap;
                            AutomapSelected.CurMap = k;
                            PipScroll[PipMode] = 0;
                            AutomapCurMapPid = 0;
                            i = j;
                            break;
                        }
                        scr++;
                    }
                    scr++;
                }
                break;
            }
            case PIP__AUTOMAPS_MAP:
            {
                PipVectX = GameOpt.MouseX - (int)AutomapScrX;
                PipVectY = GameOpt.MouseY - (int)AutomapScrY;
                IfaceHold = IFACE_PIP_AUTOMAPS_SCR;
                break;
            }
            case PIP__ARCHIVES:
            {
                scr += 1;
                for( int i = 0; i < MAX_HOLO_INFO; i++ )
                {
                    if( scr >= 0 && scr < ml && IsCurInRect( Rect( r[0], r[1] + scr * h, r[2], r[1] + scr * h + h ), PipX, PipY ) )
                    {
                        PipInfoNum = HoloInfo[scr - 1 + PipScroll[PipMode]];
                        if( !PipInfoNum )
                            break;
                        PipMode = PIP__ARCHIVES_INFO;
                        PipScroll[PipMode] = 0;
                        break;
                    }
                    scr++;
                }
                break;
            }
            default:
                break;
        }
    }
    else if( IsCurInRect( PipWMain, PipX, PipY ) )
    {
        PipVectX = GameOpt.MouseX - PipX;
        PipVectY = GameOpt.MouseY - PipY;
        IfaceHold = IFACE_PIP_MAIN;
    }
}

void FOClient::PipLMouseUp()
{
    switch( IfaceHold )
    {
        case IFACE_PIP_STATUS:
            if( !IsCurInRect( PipBStatus, PipX, PipY ) )
                break;
            PipMode = PIP__STATUS;
            break;
//	case IFACE_PIP_GAMES:
//		if(!IsCurInRect(PipBGames,PipX,PipY)) break;
//		PipMode=PIP__GAMES;
//		break;
        case IFACE_PIP_AUTOMAPS:
            if( !IsCurInRect( PipBAutomaps, PipX, PipY ) )
                break;
            PipMode = PIP__AUTOMAPS;
            break;
        case IFACE_PIP_ARCHIVES:
            if( !IsCurInRect( PipBArchives, PipX, PipY ) )
                break;
            PipMode = PIP__ARCHIVES;
            break;
        case IFACE_PIP_CLOSE:
            if( !IsCurInRect( PipBClose, PipX, PipY ) )
                break;
            ShowScreen( CLIENT_SCREEN_NONE );
            break;
        default:
            break;
    }

    IfaceHold = IFACE_NONE;
}

void FOClient::PipRMouseDown()
{
    if( IsCurInRect( PipWMonitor, PipX, PipY ) )
    {
        switch( PipMode )
        {
            case PIP__ALARM:
            case PIP__STATUS_QUESTS:
                PipMode = PIP__STATUS;
                break;
            case PIP__STATUS_SCORES:
                PipMode = PIP__STATUS;
                break;
            case PIP__AUTOMAPS_LOC:
                PipMode = PIP__AUTOMAPS;
                break;
            case PIP__AUTOMAPS_MAP:
                PipMode = PIP__AUTOMAPS;
                break;
            case PIP__ARCHIVES_INFO:
                PipMode = PIP__ARCHIVES;
                break;
            default:
                break;
        }
    }
}

void FOClient::PipMouseMove()
{
    if( IfaceHold == IFACE_PIP_MAIN )
    {
        AutomapScrX -= (float)PipX;
        AutomapScrY -= (float)PipY;
        PipX = GameOpt.MouseX - PipVectX;
        PipY = GameOpt.MouseY - PipVectY;

        if( PipX < 0 )
            PipX = 0;
        if( PipX + PipWMain[2] > MODE_WIDTH )
            PipX = MODE_WIDTH - PipWMain[2];
        if( PipY < 0 )
            PipY = 0;
        if( PipY + PipWMain[3] > MODE_HEIGHT )
            PipY = MODE_HEIGHT - PipWMain[3];
        AutomapScrX += (float)PipX;
        AutomapScrY += (float)PipY;
    }
    else if( IfaceHold == IFACE_PIP_AUTOMAPS_SCR )
    {
        AutomapScrX = (float)(GameOpt.MouseX - PipVectX);
        AutomapScrY = (float)(GameOpt.MouseY - PipVectY);
    }
}

void FOClient::RecalcPipQuestTabRectangles() {
	int left = PipWMonitor.L;
	int top = PipWMonitor.T;
	int bot = PipWMonitor.T + SprMngr.GetLineHeight(pipboyFont);
	int width = PipWMonitor.R - PipWMonitor.L;

	//	" All  Active  Jobs  Completed  Failed ";
	IntWPipQuestTabs = Rect(left, top, left + width, bot + SprMngr.GetLineHeight(pipboyFont) + 1);

	int allWidth = (width * 5) / 38;
	IntWPipQuestTabAll = Rect(left, top, left + allWidth, bot);

	int activeWidth = (width * 8) / 38;
	IntWPipQuestTabActive = Rect(IntWPipQuestTabAll.R + 1, top, IntWPipQuestTabAll.R + activeWidth, bot);

	int jobsWidth = (width * 6) / 38;
	IntWPipQuestTabJobs = Rect(IntWPipQuestTabActive.R + 1, top, IntWPipQuestTabActive.R + jobsWidth, bot);

	int completedWidth = (width * 11) / 38;
	IntWPipQuestTabCompleted = Rect(IntWPipQuestTabJobs.R + 1, top, IntWPipQuestTabJobs.R + completedWidth, bot);

	int failedWidth = (width * 8) / 38;
	IntWPipQuestTabFailed = Rect(IntWPipQuestTabCompleted.R + 1, top, IntWPipQuestTabCompleted.R + failedWidth, bot);
}
