#pragma once

#include "Defines.h"

// One server process owns one world. Keep this outside the extension ABI.
namespace WorldCombat
{
    inline bool solo = false;
    inline unsigned playerSeconds = 0;
    inline int mode = COMBAT_MODE_TURN_BASED;
}
