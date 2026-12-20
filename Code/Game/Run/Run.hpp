#pragma once

#include <memory>
#include <vector>

#include "Engine/Core/String.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Game/Combat/CombatSystem.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Player/Player.hpp"
#include "Game/Run/GameMode.hpp"
#include "Game/Run/RunMode.hpp"
#include "Game/Run/RunStats.hpp"
#include "Game/Weapons/WeaponPickup.hpp"
#include "Game/World/NavigationField.hpp"
#include "Game/World/WorldInteractions.hpp"
#include "Game/World/WorldMap.hpp"

struct PlayerCommand;

//-----------------------------------------------------------------------------------------
// One attempt, from choosing a weapon to death or victory. Everything in the world lives
// here, so a new run is a new Run and nothing carries over by accident. What differs between
// game modes is the RunMode it owns.
//-----------------------------------------------------------------------------------------
class Run
{
public:
    Run(GameMode mode, CombatStyle style, WeaponKind startingWeapon, unsigned int seed);

    void Tick(const PlayerCommand& command, float seconds);

    bool IsOver() const;
    bool WasWon() const;
    float GetElapsedSeconds() const;
    int GetKillCount() const;
    GameMode GetGameMode() const;
    WeaponKind GetStartingWeapon() const;
    const RunStats& GetStats() const;
    void NoteLoadoutChange();
    const RunMode& GetMode() const;
    const WorldMap& GetWorld() const;
    const WorldInteractions& GetInteractions() const;
    const Player& GetPlayer() const;
    Player& GetPlayer();
    const MobSwarm& GetMobs() const;

    // Things worth telling the player about since the last call: skills learned, weapons found.
    std::vector<String> TakeAnnouncements();

    void Render(const Rect& visibleWorld) const;

private:
    static std::unique_ptr<RunMode> MakeMode(GameMode mode, WorldMap& world,
                                             RandomNumberGenerator& rng);
    void KeepPlayerOutOfObstacles();
    void TickNavigation(float seconds);
    void TickLearning(float seconds);
    void ApplyContactDamage();
    bool IsPlayerSurrounded() const;
    bool IsEnemyAtArmsLength() const;
    void CollectDeadMobs();
    void TryDropWeapon(const Mob& mob);
    void CollectPickups();

    static constexpr float WEAPON_DROP_CHANCE = 0.03f;
    static constexpr float SURROUNDED_RADIUS = 110.f;
    static constexpr float ARMS_LENGTH = 55.f;
    static constexpr int SURROUNDED_MOB_COUNT = 4;
    static constexpr float SECONDS_BETWEEN_NAVIGATION_REBUILDS = 0.25f;

    GameMode m_gameMode;
    WeaponKind m_startingWeapon;
    RandomNumberGenerator m_rng;
    WorldMap m_world;
    std::unique_ptr<RunMode> m_mode;
    Player m_player;
    MobSwarm m_mobs;
    CombatSystem m_combat;
    NavigationField m_navigation;
    WorldInteractions m_interactions;
    float m_secondsUntilNavigationRebuild = 0.f;
    std::vector<WeaponPickup> m_pickups;
    std::vector<String> m_announcements;
    float m_elapsedSeconds = 0.f;
    float m_secondsUntilLearningCheck = 0.f;
    int m_killCount = 0;
    RunStats m_stats;
};
