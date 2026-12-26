#pragma once

#include <cmath>

// ScrollStep and auto-scroll speed were tuned for the default 60 Hz loop.
struct CameraMotion
{
    double lastMs = -1.0;
    double carryX = 0.0, carryY = 0.0;

    double Advance( double nowMs, unsigned delay )
    {
        constexpr double referenceMs = 1000.0 / 60.0;
        const double period = delay * 0.5 > referenceMs ? delay * 0.5 : referenceMs;
        const double elapsed = lastMs < 0 ? referenceMs : nowMs - lastMs;
        lastMs = nowMs;
        if( elapsed <= 0 )
            return 0;
        // Never replay a long pause or a map load as a large camera jump.
        return (elapsed > 50.0 ? referenceMs : elapsed) / period;
    }

    static int Pixels( double amount, double& carry )
    {
        if( amount == 0 || amount * carry < 0 )
            carry = 0;
        carry += amount;
        const int pixels = static_cast<int>( carry );
        carry -= pixels;
        return pixels;
    }

    static double Follow( double remaining, double speed, double step, int limit )
    {
        if( speed <= 0 )
            return 0;
        const double factor = speed >= 1 ? 1 : 1 - std::pow( 1 - speed, step );
        const double delta = remaining * factor;
        const double bound = limit * step;
        return delta < -bound ? -bound : delta > bound ? bound : delta;
    }
};
