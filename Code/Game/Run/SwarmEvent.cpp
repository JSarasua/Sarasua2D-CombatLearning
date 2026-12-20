#include "Game/Run/SwarmEvent.hpp"

#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------
SwarmEvent::SwarmEvent(int waveCount, int mobsPerWave, float secondsBetweenWaves)
    : m_waveCount(waveCount)
    , m_mobsPerWave(mobsPerWave)
    , m_secondsBetweenWaves(secondsBetweenWaves)
{
}

//-----------------------------------------------------------------------------------------
int SwarmEvent::Tick(float seconds, int huntingMobCount)
{
    if (m_isOver) return 0;

    if (m_wavesSent >= m_waveCount)
    {
        m_secondsSinceLastWave += seconds;
        m_isOver = huntingMobCount <= MOBS_LEFT_TO_COUNT_AS_BEATEN ||
                   m_secondsSinceLastWave >= MAX_SECONDS_AFTER_LAST_WAVE;
        return 0;
    }

    m_secondsUntilNextWave -= seconds;
    if (m_secondsUntilNextWave > 0.f) return 0;
    m_secondsUntilNextWave = m_secondsBetweenWaves;
    m_secondsSinceLastWave = 0.f;
    ++m_wavesSent;
    return m_mobsPerWave;
}

//-----------------------------------------------------------------------------------------
void SwarmEvent::AddWaves(int waveCount, int mobsPerWave)
{
    m_waveCount += waveCount;
    m_mobsPerWave = Max(m_mobsPerWave, mobsPerWave);
}

//-----------------------------------------------------------------------------------------
bool SwarmEvent::IsOver() const
{
    return m_isOver;
}

//-----------------------------------------------------------------------------------------
String SwarmEvent::DescribeStatus() const
{
    if (m_wavesSent < m_waveCount) return String::Format("SWARM %d/%d", m_wavesSent, m_waveCount);
    return "SWARM: finish them";
}
