#pragma once

//-----------------------------------------------------------------------------------------
// Turns variable frame times into a whole number of equal simulation ticks. Gameplay only
// ever advances by TICK_SECONDS, so a recorded or networked command stream replays the same.
//-----------------------------------------------------------------------------------------
class FixedTimestep
{
public:
    static constexpr float TICK_SECONDS = 1.f / 60.f;

    int ConsumeTicks(float frameDeltaSeconds);

private:
    // A long hitch would otherwise make the game run many ticks in one frame to catch up,
    // which takes longer still. Past this, the lost time is dropped.
    static constexpr int MAX_TICKS_PER_FRAME = 6;

    float m_unsimulatedSeconds = 0.f;
};
