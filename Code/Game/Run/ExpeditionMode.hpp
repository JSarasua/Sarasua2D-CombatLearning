#pragma once

#include <vector>

#include "Game/Run/ExpeditionMap.hpp"
#include "Game/Run/RunMode.hpp"

//-----------------------------------------------------------------------------------------
// Get from A to B. The route is walled into segments by gates you pick or break through.
//
// Enemies come three ways: a steady trickle from out of sight ahead and behind that grows
// the deeper you go; a horde from both directions when you reach the middle of a segment;
// and company while you pick a lock, because lockpicking is loud: starting on one brings a
// rush from behind, and the trickle thickens until it opens. Near the exit it
// all comes at once.
//-----------------------------------------------------------------------------------------
class ExpeditionMode : public RunMode
{
public:
    ExpeditionMode(WorldMap& world, RandomNumberGenerator& rng);

    Vec2 GetStartPosition() const override;
    void Tick(float seconds, RunModeContext& context) override;

    bool IsWon(const Player& player, float elapsedSeconds) const override;
    String DescribeStatus(const Player& player, float elapsedSeconds) const override;
    const char* GetVictoryTitle() const override;

    std::optional<Vec2> GetGuidePoint(const Vec2& from, const WorldMap& world) const override;
    void RenderGround() const override;

    const ExpeditionMap& GetMap() const;

private:
    void PlaceTreasure(RunModeContext& context);
    void TickHordeTriggers(RunModeContext& context);
    void TickLockNoise(RunModeContext& context);
    void TickTrickle(float seconds, RunModeContext& context);
    void SpawnHorde(int mobCount, RunModeContext& context);
    bool TrySpawnAt(float routeX, bool mustReachPlayer, RunModeContext& context);
    int GetDangerLevel(const RunModeContext& context) const;
    float GetProgress(const Vec2& position) const;

    static constexpr float TRICKLE_NEAR = 750.f;
    static constexpr float TRICKLE_FAR = 1050.f;
    static constexpr float FINAL_RUSH_DISTANCE = 800.f;
    static constexpr int MAX_LIVING_MOBS = 260;

    ExpeditionMap m_map;
    std::vector<float> m_hordeTriggerXs;
    float m_owedSpawns = 0.f;
    bool m_hasPlacedTreasure = false;
    bool m_hasAnnouncedFinalRush = false;
    bool m_wasMakingNoise = false;
};
