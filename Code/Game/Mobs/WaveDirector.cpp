#include "Game/Mobs/WaveDirector.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Run/Challenge.hpp"

//-----------------------------------------------------------------------------------------
void WaveDirector::Update(float seconds, const Vec2& playerPosition, MobSwarm& swarm,
                          RandomNumberGenerator& rng, const Challenge& challenge)
{
    m_elapsedSeconds += seconds;

    const int waveNow = 1 + static_cast<int>(m_elapsedSeconds / SECONDS_PER_WAVE);
    if (waveNow != m_waveNumber)
    {
        m_waveNumber = waveNow;
        SpawnSurge(playerPosition, swarm, rng, challenge);
    }

    m_owedSpawns += GetSpawnsPerSecond() * challenge.GetEnemyCountScale() * seconds;
    while (m_owedSpawns >= 1.f)
    {
        m_owedSpawns -= 1.f;
        SpawnOne(playerPosition, swarm, rng, challenge);
    }
}

//-----------------------------------------------------------------------------------------
int WaveDirector::GetWaveNumber() const
{
    return m_waveNumber;
}

//-----------------------------------------------------------------------------------------
float WaveDirector::GetSecondsUntilNextWave() const
{
    return SECONDS_PER_WAVE * static_cast<float>(m_waveNumber) - m_elapsedSeconds;
}

//-----------------------------------------------------------------------------------------
void WaveDirector::SpawnSurge(const Vec2& playerPosition, MobSwarm& swarm,
                              RandomNumberGenerator& rng, const Challenge& challenge)
{
    const int surgeSize = challenge.ScaleCount(6 + 4 * m_waveNumber);
    for (int i = 0; i < surgeSize; ++i)
    {
        SpawnOne(playerPosition, swarm, rng, challenge);
    }
}

//-----------------------------------------------------------------------------------------
void WaveDirector::SpawnOne(const Vec2& playerPosition, MobSwarm& swarm,
                            RandomNumberGenerator& rng, const Challenge& challenge)
{
    if (swarm.GetCount() >= MAX_LIVING_MOBS) return;
    const Vec2 position = playerPosition + rng.RollDirection() * SPAWN_DISTANCE;
    const MobKind kind = MobDefinition::RollKind(m_waveNumber, rng);
    swarm.Spawn(kind, position, MobAlertness::Hunting, challenge.GetEnemyHealthScale(m_waveNumber));
}

//-----------------------------------------------------------------------------------------
float WaveDirector::GetSpawnsPerSecond() const
{
    return 1.f + 0.6f * static_cast<float>(m_waveNumber);
}
