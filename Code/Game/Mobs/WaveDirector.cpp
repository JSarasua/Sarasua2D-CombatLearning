#include "Game/Mobs/WaveDirector.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Game/Mobs/MobSwarm.hpp"

//-----------------------------------------------------------------------------------------
void WaveDirector::Update(float seconds, const Vec2& playerPosition, MobSwarm& swarm,
                          RandomNumberGenerator& rng)
{
    m_elapsedSeconds += seconds;

    const int waveNow = 1 + static_cast<int>(m_elapsedSeconds / SECONDS_PER_WAVE);
    if (waveNow != m_waveNumber)
    {
        m_waveNumber = waveNow;
        SpawnSurge(playerPosition, swarm, rng);
    }

    m_owedSpawns += GetSpawnsPerSecond() * seconds;
    while (m_owedSpawns >= 1.f)
    {
        m_owedSpawns -= 1.f;
        SpawnOne(playerPosition, swarm, rng);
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
                              RandomNumberGenerator& rng)
{
    const int surgeSize = 4 + 3 * m_waveNumber;
    for (int i = 0; i < surgeSize; ++i)
    {
        SpawnOne(playerPosition, swarm, rng);
    }
}

//-----------------------------------------------------------------------------------------
void WaveDirector::SpawnOne(const Vec2& playerPosition, MobSwarm& swarm,
                            RandomNumberGenerator& rng)
{
    if (swarm.GetCount() >= MAX_LIVING_MOBS) return;
    const Vec2 position = playerPosition + rng.RollDirection() * SPAWN_DISTANCE;
    swarm.Spawn(RollMobKind(rng), position);
}

//-----------------------------------------------------------------------------------------
MobKind WaveDirector::RollMobKind(RandomNumberGenerator& rng) const
{
    const float bruteChance = m_waveNumber >= 5 ? Min(0.04f * (m_waveNumber - 4), 0.3f) : 0.f;
    const float runnerChance = m_waveNumber >= 3 ? Min(0.1f * (m_waveNumber - 2), 0.4f) : 0.f;

    const float roll = rng.RollZeroToOne();
    if (roll < bruteChance) return MobKind::Brute;
    if (roll < bruteChance + runnerChance) return MobKind::Runner;
    return MobKind::Shambler;
}

//-----------------------------------------------------------------------------------------
float WaveDirector::GetSpawnsPerSecond() const
{
    return 0.8f + 0.45f * static_cast<float>(m_waveNumber);
}
