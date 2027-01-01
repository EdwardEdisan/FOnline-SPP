#pragma once

namespace Rest
{
    enum Option { TenMinutes, ThirtyMinutes, OneHour, TwoHours, ThreeHours, FourHours, FiveHours, SixHours,
                  Morning, Noon, Evening, Midnight, PlayerHealed, PartyHealed, Count };
    enum State { Idle, Requested, Running, Cancel, Complete, Interrupted, Unsafe, CannotHeal };
    inline unsigned Duration( int option, unsigned now )
    {
        if( option == TenMinutes ) return 600;
        if( option == ThirtyMinutes ) return 1800;
        if( option <= SixHours ) return (option - OneHour + 1) * 3600;
        if( option > Midnight ) return 0;
        const unsigned target = (option - Morning + 1) * 21600;
        return target > now ? target - now : 86400 + target - now;
    }
}
