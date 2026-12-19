#include "Game/Simulation/FixedTimestep.hpp"

//-----------------------------------------------------------------------------------------
int FixedTimestep::ConsumeTicks(float frameDeltaSeconds)
{
    // The epsilon keeps a frame of exactly TICK_SECONDS from rounding down to zero ticks.
    constexpr float ROUNDING_TOLERANCE_SECONDS = 1e-5f;

    m_unsimulatedSeconds += frameDeltaSeconds;
    int ticks = static_cast<int>((m_unsimulatedSeconds + ROUNDING_TOLERANCE_SECONDS) / TICK_SECONDS);
    if (ticks > MAX_TICKS_PER_FRAME)
    {
        ticks = MAX_TICKS_PER_FRAME;
        m_unsimulatedSeconds = 0.f;
        return ticks;
    }

    m_unsimulatedSeconds -= static_cast<float>(ticks) * TICK_SECONDS;
    if (m_unsimulatedSeconds < 0.f) m_unsimulatedSeconds = 0.f;
    return ticks;
}
