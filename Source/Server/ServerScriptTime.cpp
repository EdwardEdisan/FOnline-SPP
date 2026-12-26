#include "Core.h"
#include "App.h"

#include "Critter.h"
#include "Map.h"
#include "Server.h"
#include "Script.h"
#include "ScriptUtils.h"

using namespace std;

uint FOServer::SScriptFunc::Global_GetFullSecond( uint16 year, uint16 month, uint16 day, uint16 hour, uint16 minute, uint16 second )
{
    if( !year )
        year = GameOpt.Year;
    else
        year = CLAMP( year, GameOpt.YearStart, GameOpt.YearStart + 130 );
    if( !month )
        month = GameOpt.Month;
    else
        month = CLAMP( month, 1, 12 );
    if( !day )
        day = GameOpt.Day;
    else
    {
        uint month_day = Timer::GameTimeMonthDay( year, month );
        day = static_cast<uint16>( CLAMP( day, 1, month_day ) );
    }
    if( hour > 23 )
        hour = 23;
    if( minute > 59 )
        minute = 59;
    if( second > 59 )
        second = 59;
    return Timer::GetFullSecond( year, month, day, hour, minute, second );
}

void FOServer::SScriptFunc::Global_GetGameTime( uint full_second, uint16& year, uint16& month, uint16& day, uint16& day_of_week, uint16& hour, uint16& minute, uint16& second )
{
    DateTime dt = Timer::GetGameTime( full_second );
    year = dt.Year;
    month = dt.Month;
    day_of_week = dt.DayOfWeek;
    day = dt.Day;
    hour = dt.Hour;
    minute = dt.Minute;
    second = dt.Second;
}

uint FOServer::SScriptFunc::Global_CreateTimeEventEmpty( uint begin_second, ScriptString& script_name, bool save )
{
    return CreateTimeEvent( begin_second, script_name.c_str(), 0, 0, NULL, save );
}

uint FOServer::SScriptFunc::Global_CreateTimeEventValue( uint begin_second, ScriptString& script_name, uint value, bool save )
{
    return CreateTimeEvent( begin_second, script_name.c_str(), 1, value, NULL, save );
}

uint FOServer::SScriptFunc::Global_CreateTimeEventValues( uint begin_second, ScriptString& script_name, ScriptArray& values, bool save )
{
    return CreateTimeEvent( begin_second, script_name.c_str(), 2, 0, &values, save );
}

bool FOServer::SScriptFunc::Global_EraseTimeEvent( uint num )
{
    return EraseTimeEvent( num );
}

bool FOServer::SScriptFunc::Global_GetTimeEvent( uint num, uint& duration, ScriptArray* values )
{
    return GetTimeEvent( num, duration, values );
}

bool FOServer::SScriptFunc::Global_SetTimeEvent( uint num, uint duration, ScriptArray* values )
{
    return SetTimeEvent( num, duration, values );
}

void FOServer::SScriptFunc::Global_GetTime( uint16& year, uint16& month, uint16& day, uint16& day_of_week, uint16& hour, uint16& minute, uint16& second, uint16& milliseconds )
{
    DateTime cur_time;
    Timer::GetCurrentDateTime( cur_time );
    year = cur_time.Year;
    month = cur_time.Month;
    day_of_week = cur_time.DayOfWeek;
    day = cur_time.Day;
    hour = cur_time.Hour;
    minute = cur_time.Minute;
    second = cur_time.Second;
    milliseconds = cur_time.Milliseconds;
}
