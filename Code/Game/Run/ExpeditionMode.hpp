#pragma once

#include <optional>
#include <set>
#include <vector>

#include "Game/Mobs/Mob.hpp"
#include "Game/Run/ExpeditionMap.hpp"
#include "Game/Run/RunMode.hpp"
#include "Game/Run/SwarmEvent.hpp"

//-----------------------------------------------------------------------------------------
// Get from A to B. The route is walled into areas by gates you pick or break through.
//
// Travel is mostly quiet: small idle packs along the way that notice you as you pass, and
// now and then a straggler from behind. Then something sets off a swarm you have to fight
// off: reaching the checkpoint a third of the way through an area, the last stretch to B, and above all
// starting on a gate's lock, which is loud. A gate stays barred until its swarm is beaten,
// so you fight before you go on, unless you are strong enough to break the cracked wall
// beside it quietly. Side-room locks only bring a few. The quiet between is the time to check
// your build on the skills screen.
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
    bool IsSwarming() const;

private:
    void PlaceTreasure(RunModeContext& context);
    void PlaceIdlePacks(RunModeContext& context);
    void TickTriggers(RunModeContext& context);
    void SoundAlarm(int doorId, RunModeContext& context);
    bool IsGateDoor(int doorId) const;
    void UnbarGates(WorldMap& world) const;
    void TickSwarm(float seconds, RunModeContext& context);
    void TickStragglers(float seconds, RunModeContext& context);
    void StartSwarm(int waveCount, int mobsPerWave, float secondsBetweenWaves, const char* announcement,
                    RunModeContext& context);
    void SpawnSwarmWave(int mobCount, RunModeContext& context);
    bool TrySpawnAt(float routeX, MobAlertness alertness, bool mustReachPlayer, RunModeContext& context);
    int GetAreaIndex(const RunModeContext& context) const;
    int GetDangerLevel(const RunModeContext& context) const;
    float GetProgress(const Vec2& position) const;

    static constexpr float SPAWN_NEAR = 650.f;
    static constexpr float SPAWN_FAR = 950.f;
    static constexpr float FINAL_STRETCH_DISTANCE = 900.f;
    static constexpr float SECONDS_BETWEEN_STRAGGLERS = 9.f;
    static constexpr float QUIET_START_DISTANCE = 700.f;
    static constexpr int MAX_LIVING_MOBS = 300;
    static constexpr int SIDE_ROOM_ALARM_MOBS = 6;

    ExpeditionMap m_map;
    std::vector<float> m_checkpointXs;
    std::set<int> m_alarmedDoorIds;
    std::optional<SwarmEvent> m_swarm;
    float m_secondsUntilStraggler = SECONDS_BETWEEN_STRAGGLERS;
    bool m_hasPopulatedRoute = false;
    bool m_hasStartedFinalStretch = false;
};
