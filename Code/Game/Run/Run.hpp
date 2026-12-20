#pragma once

#include <vector>

#include "Engine/Core/String.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Game/Combat/CombatSystem.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Mobs/WaveDirector.hpp"
#include "Game/Player/Player.hpp"
#include "Game/Weapons/WeaponPickup.hpp"

struct PlayerCommand;

//-----------------------------------------------------------------------------------------
// One attempt, from choosing a weapon to death or the clock running out. Everything in the
// world lives here, so a new run is a new Run and nothing carries over by accident.
//-----------------------------------------------------------------------------------------
class Run
{
public:
    static constexpr float RUN_LENGTH_SECONDS = 20.f * 60.f;

    Run(WeaponKind startingWeapon, unsigned int seed);

    void Tick(const PlayerCommand& command, float seconds);

    bool IsOver() const;
    bool WasSurvived() const;
    float GetElapsedSeconds() const;
    int GetKillCount() const;
    int GetWaveNumber() const;
    const Player& GetPlayer() const;
    Player& GetPlayer();
    const MobSwarm& GetMobs() const;

    // Things worth telling the player about since the last call: skills learned, weapons found.
    std::vector<String> TakeAnnouncements();

    void Render() const;

private:
    void TickLearning(float seconds);
    void ApplyContactDamage();
    bool IsPlayerSurrounded() const;
    void CollectDeadMobs();
    void TryDropWeapon(const Mob& mob);
    void CollectPickups();

    static constexpr float WEAPON_DROP_CHANCE = 0.03f;
    static constexpr float SURROUNDED_RADIUS = 110.f;
    static constexpr int SURROUNDED_MOB_COUNT = 4;

    RandomNumberGenerator m_rng;
    Player m_player;
    MobSwarm m_mobs;
    CombatSystem m_combat;
    WaveDirector m_waves;
    std::vector<WeaponPickup> m_pickups;
    std::vector<String> m_announcements;
    float m_elapsedSeconds = 0.f;
    float m_secondsUntilLearningCheck = 0.f;
    int m_killCount = 0;
};
