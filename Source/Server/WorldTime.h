#pragma once

#include "GameOptions.h"
#include "Timer.h"

namespace WorldTime
{
    constexpr uint TravelSeconds = 30 * 60;

    // Only called on the private logic thread between script invocations.
    inline void SetSecond( uint second )
    {
        GameOpt.FullSecondStart = second;
        GameOpt.GameTimeTick = Timer::GameTick();
        Timer::ProcessGameTime();
    }
}
