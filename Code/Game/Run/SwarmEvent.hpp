#pragma once

#include "Engine/Core/String.hpp"

//-----------------------------------------------------------------------------------------
// A fight the route forces on you: a number of waves, a few seconds apart, and it is over
// once they are all out and nearly everything hunting you is dead. Between events the route
// is quiet, which is the time to look at your build.
//-----------------------------------------------------------------------------------------
class SwarmEvent
{
public:
    SwarmEvent(int waveCount, int mobsPerWave, float secondsBetweenWaves);

    // How many mobs to send this tick.
    int Tick(float seconds, int huntingMobCount);
    void AddWaves(int waveCount, int mobsPerWave);

    bool IsOver() const;
    String DescribeStatus() const;

private:
    static constexpr int MOBS_LEFT_TO_COUNT_AS_BEATEN = 4;
    static constexpr float MAX_SECONDS_AFTER_LAST_WAVE = 40.f;

    int m_wavesSent = 0;
    int m_waveCount = 0;
    int m_mobsPerWave = 0;
    float m_secondsBetweenWaves = 0.f;
    float m_secondsUntilNextWave = 0.f;
    float m_secondsSinceLastWave = 0.f;
    bool m_isOver = false;
};
