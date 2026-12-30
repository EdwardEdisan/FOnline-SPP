#pragma once

// OTHER_YOU_TURN carries a 32-bit millisecond interval. Zero closes a turn.
// All ones is reserved for unlimited turns, including reconnect snapshots.
struct TurnClock
{
    static constexpr unsigned Unlimited = ~0u;
    unsigned started = 0;
    unsigned duration = 0;

    static constexpr unsigned PlayerDuration( bool solo, unsigned seconds )
    {
        return solo || !seconds ? Unlimited : seconds * 1000u;
    }

    unsigned Remaining( unsigned now ) const
    {
        if( duration == Unlimited ) return Unlimited;
        const unsigned elapsed = now - started;
        return elapsed < duration ? duration - elapsed : 0;
    }
};
