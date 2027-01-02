#pragma once

#include "WorldClock.h"
#include "Timer.h"

namespace WorldTime
{
    // The save owns the configured rate. A private local map temporarily
    // overrides the runtime rate shared by the server, scripts and client.
    inline void SelectMapRate( bool local )
    {
        const uint16 rate = local ? 1 : worldRate;
        if( GameOpt.TimeMultiplier == rate ) return;
        Timer::ProcessGameTime();
        GameOpt.FullSecondStart = GameOpt.FullSecond;
        GameOpt.GameTimeTick = Timer::GameTick();
        GameOpt.TimeMultiplier = scriptRate = rate;
    }

    constexpr uint TravelSeconds = 30 * 60;

    // Only called on the private logic thread between script invocations.
    inline void SetSecond( uint second )
    {
        GameOpt.FullSecondStart = second;
        GameOpt.GameTimeTick = Timer::GameTick();
        Timer::ProcessGameTime();
    }
}
