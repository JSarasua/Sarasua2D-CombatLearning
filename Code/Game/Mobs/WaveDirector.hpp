#pragma once

#include "Engine/Math/Vec2.hpp"
#include "Game/Mobs/MobDefinition.hpp"

class Challenge;
class MobSwarm;
class RandomNumberGenerator;

//-----------------------------------------------------------------------------------------
// Decides when, where and what spawns. Each wave lasts SECONDS_PER_WAVE, opens with a surge
// around the player, then trickles mobs in at a rate that rises wave by wave. Tougher kinds
// join in later waves. The Challenge scales numbers and health for the party.
//-----------------------------------------------------------------------------------------
class WaveDirector
{
public:
    void Update(float seconds, const Vec2& playerPosition, MobSwarm& swarm, RandomNumberGenerator& rng,
                const Challenge& challenge);

    int GetWaveNumber() const;
    float GetSecondsUntilNextWave() const;

private:
    void SpawnSurge(const Vec2& playerPosition, MobSwarm& swarm, RandomNumberGenerator& rng,
                    const Challenge& challenge);
    void SpawnOne(const Vec2& playerPosition, MobSwarm& swarm, RandomNumberGenerator& rng,
                  const Challenge& challenge);
    float GetSpawnsPerSecond() const;

    static constexpr float SECONDS_PER_WAVE = 30.f;
    static constexpr int MAX_LIVING_MOBS = 350;

    // Just outside a 1280x720 view, so mobs walk in rather than appear.
    static constexpr float SPAWN_DISTANCE = 780.f;

    float m_elapsedSeconds = 0.f;
    float m_owedSpawns = 0.f;
    int m_waveNumber = 0;
};
