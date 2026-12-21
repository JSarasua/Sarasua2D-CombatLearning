#pragma once

#include <memory>
#include <span>
#include <vector>

#include "Engine/Core/String.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Game/Abilities/LoadoutChange.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Run/Challenge.hpp"
#include "Game/Run/GameMode.hpp"
#include "Game/Run/Party.hpp"
#include "Game/Run/RunMode.hpp"
#include "Game/Run/RunStats.hpp"
#include "Game/Weapons/UpgradePickup.hpp"
#include "Game/World/NavigationField.hpp"
#include "Game/World/WorldInteractions.hpp"
#include "Game/World/WorldMap.hpp"

struct PlayerCommand;

//-----------------------------------------------------------------------------------------
// One attempt, from choosing a weapon to death or victory, for one player or a party.
// Everything in the world lives here, so a new run is a new Run and nothing carries over by
// accident. What differs between game modes is the RunMode it owns.
//
// Each tick takes one command per player, in seat order. Given the same seed and the same
// commands, every machine computes the same run, which is what online play relies on.
//-----------------------------------------------------------------------------------------
class Run
{
public:
    Run(GameMode mode, const std::vector<PlayerSetup>& players, unsigned int seed);
    // One player.
    Run(GameMode mode, CombatStyle style, WeaponKind startingWeapon, unsigned int seed);

    // One command for each player, in seat order.
    void Tick(std::span<const PlayerCommand> commands, float seconds);
    void Tick(const PlayerCommand& command, float seconds);

    bool IsOver() const;
    bool WasWon() const;
    float GetElapsedSeconds() const;
    int GetKillCount() const;
    GameMode GetGameMode() const;
    WeaponKind GetStartingWeapon() const;
    const RunStats& GetStats() const;
    // Puts a skill on a button (or empties it) for the player in that seat. Ticks do this from
    // commands; solo, the skills screen does it straight away while the run is paused.
    void ApplyLoadoutChange(int seat, const LoadoutChange& change);
    const RunMode& GetMode() const;
    const WorldMap& GetWorld() const;
    const WorldInteractions& GetInteractions() const;
    const Party& GetParty() const;
    Party& GetParty();
    const Player& GetPlayer(int seat = 0) const;
    Player& GetPlayer(int seat = 0);
    const MobSwarm& GetMobs() const;

    // Things worth telling the player about since the last call: skills learned, weapons found.
    std::vector<String> TakeAnnouncements();

    void Render(const Rect& visibleWorld) const;

private:
    static std::unique_ptr<RunMode> MakeMode(GameMode mode, WorldMap& world,
                                             RandomNumberGenerator& rng);
    void TickPlayers(std::span<const PlayerCommand> commands, float seconds);
    void TickInteractions(std::span<const PlayerCommand> commands, float seconds);
    void KeepPlayerOutOfObstacles(Player& player);
    void TickNavigation(float seconds);
    void TickLearning(float seconds);
    void ApplyContactDamage();
    bool IsPlayerSurrounded(const Player& player) const;
    bool IsEnemyAtArmsLength(const Player& player) const;
    void CollectDeadMobs();
    void TryDropUpgrade(const Mob& mob);
    void CollectPickups(std::span<const PlayerCommand> commands);
    void RenderReviveRings() const;

    // Brutes drop upgrades; the first one a run kills always does.
    static constexpr float UPGRADE_DROP_CHANCE = 0.2f;
    static constexpr float SURROUNDED_RADIUS = 110.f;
    static constexpr float ARMS_LENGTH = 55.f;
    static constexpr int SURROUNDED_MOB_COUNT = 4;
    static constexpr float SECONDS_BETWEEN_NAVIGATION_REBUILDS = 0.25f;

    GameMode m_gameMode;
    WeaponKind m_startingWeapon;
    RandomNumberGenerator m_rng;
    WorldMap m_world;
    std::unique_ptr<RunMode> m_mode;
    Party m_party;
    Challenge m_challenge;
    MobSwarm m_mobs;
    NavigationField m_navigation;
    WorldInteractions m_interactions;
    float m_secondsUntilNavigationRebuild = 0.f;
    std::vector<UpgradePickup> m_pickups;
    bool m_hasDroppedUpgrade = false;
    std::vector<String> m_announcements;
    float m_elapsedSeconds = 0.f;
    float m_secondsUntilLearningCheck = 0.f;
    int m_killCount = 0;
    RunStats m_stats;
};
