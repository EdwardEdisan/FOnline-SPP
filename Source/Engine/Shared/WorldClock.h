#pragma once

#include "GameOptions.h"

namespace WorldTime
{
    // Only the private server uses this binding. During an explicit skip,
    // rearmed script delays retain their original world-time cadence.
    inline uint16 scriptRate = 1;
    inline uint16 worldRate = 1;

    struct AdvanceScope
    {
        AdvanceScope() { scriptRate = worldRate; }
        ~AdvanceScope() { scriptRate = GameOpt.TimeMultiplier; }
    };
}
