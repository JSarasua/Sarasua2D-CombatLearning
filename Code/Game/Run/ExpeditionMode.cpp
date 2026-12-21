#include "Game/Run/ExpeditionMode.hpp"

#include <algorithm>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Run/Challenge.hpp"
#include "Game/Run/Party.hpp"
#include "Game/UI/Hud.hpp"
#include "Game/World/NavigationField.hpp"
#include "Game/World/WorldInteractions.hpp"
#include "Game/World/WorldMap.hpp"

//-----------------------------------------------------------------------------------------
ExpeditionMode::ExpeditionMode(WorldMap& world, RandomNumberGenerator& rng)
    : m_map(ExpeditionMap::Build(world, rng))
{
    for (int area = 0; area < ExpeditionMap::SEGMENT_COUNT; ++area)
    {
        m_checkpointXs.push_back(m_map.GetSegmentStart(area) + ExpeditionMap::SEGMENT_LENGTH * 0.35f);
    }
}

//-----------------------------------------------------------------------------------------
Vec2 ExpeditionMode::GetStartPosition() const
{
    return m_map.GetStartPosition();
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::Tick(float seconds, RunModeContext& context)
{
    if (!m_hasPopulatedRoute)
    {
        m_hasPopulatedRoute = true;
        PlaceTreasure(context);
        PlaceIdlePacks(context);
    }
    TickTriggers(context);
    if (IsSwarming())
    {
        TickSwarm(seconds, context);
    }
    else
    {
        TickStragglers(seconds, context);
    }
}

//-----------------------------------------------------------------------------------------
bool ExpeditionMode::IsWon(const Party& party, float) const
{
    return m_map.GetExitZone().Contains(party.GetCenter());
}

//-----------------------------------------------------------------------------------------
String ExpeditionMode::DescribeStatus(const Party& party, float elapsedSeconds) const
{
    const int area = m_map.GetSegmentIndex(party.GetCenter().x) + 1;
    const String situation = IsSwarming() ? m_swarm->DescribeStatus() : String("Quiet");
    return String::Format("%s  Area %d/%d  %d%% to B  %s", Hud::FormatClock(elapsedSeconds).c_str(),
                          area, ExpeditionMap::SEGMENT_COUNT,
                          static_cast<int>(GetProgress(party.GetCenter()) * 100.f), situation.c_str());
}

//-----------------------------------------------------------------------------------------
const char* ExpeditionMode::GetVictoryTitle() const
{
    return "You made it to B";
}

//-----------------------------------------------------------------------------------------
std::optional<Vec2> ExpeditionMode::GetGuidePoint(const Vec2& from, const WorldMap& world) const
{
    constexpr float LOOK_AHEAD = 220.f;
    for (const ExpeditionGate& gate : m_map.GetGates())
    {
        const bool isAhead = gate.m_x > from.x - 10.f && gate.m_x < from.x + LOOK_AHEAD + 60.f;
        if (!isAhead) continue;

        const bool isDoorClosed = world.FindObstacle(gate.m_doorId) != nullptr;
        const bool isCrackOpen = world.FindObstacle(gate.m_crackedWallId) == nullptr;
        const Vec2 opening = isDoorClosed && isCrackOpen ? gate.m_crackedWallCenter : gate.m_doorCenter;
        if (isDoorClosed && !isCrackOpen && from.x < gate.m_x - 40.f)
        {
            return opening - Vec2(46.f, 0.f);
        }
        if (from.x < gate.m_x + 40.f) return opening + Vec2(60.f, 0.f);
    }

    const float targetX = Min(from.x + LOOK_AHEAD, m_map.GetExitZone().GetCenter().x);
    if (targetX >= m_map.GetExitZone().GetLeft()) return m_map.GetExitZone().GetCenter();
    return m_map.GetRoutePoint(targetX);
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::RenderGround() const
{
    const Rect& exit = m_map.GetExitZone();
    g_theRenderer->DrawRect(exit, Rgba8::FromHex(0x3FBF6A40));
    g_theRenderer->DrawRectOutline(exit, Rgba8::FromHex(0x3FBF6AFF), 4.f);
    const Vec2 labelSize = BitmapFont::GetTextDimensions("B", 8.f);
    g_theRenderer->DrawText((exit.GetCenter() - labelSize * 0.5f).GetRounded(), "B",
                            Rgba8::FromHex(0x3FBF6AFF), 8.f);

    const Vec2 start = m_map.GetStartPosition();
    g_theRenderer->DrawDiscOutline(Disc2(start, 60.f), Rgba8::FromHex(0x4A9CFF90), 4.f, 32);
    g_theRenderer->DrawText((start - Vec2(16.f, 100.f)).GetRounded(), "A", Rgba8::FromHex(0x4A9CFFC0), 4.f);
}

//-----------------------------------------------------------------------------------------
const ExpeditionMap& ExpeditionMode::GetMap() const
{
    return m_map;
}

//-----------------------------------------------------------------------------------------
bool ExpeditionMode::IsSwarming() const
{
    return m_swarm.has_value() && !m_swarm->IsOver();
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::PlaceTreasure(RunModeContext& context)
{
    std::vector<WeaponKind> unfound;
    for (int index = 0; index < WEAPON_KIND_COUNT; ++index)
    {
        const WeaponKind weapon = static_cast<WeaponKind>(index);
        if (!context.m_party.EveryoneHas(weapon)) unfound.push_back(weapon);
    }

    for (const Vec2& spot : m_map.GetTreasureSpots())
    {
        if (unfound.empty()) return;
        const int choice = context.m_rng.RollLessThan(static_cast<int>(unfound.size()));
        context.m_pickups.emplace_back(unfound[choice], spot);
        unfound.erase(unfound.begin() + choice);
    }
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::PlaceIdlePacks(RunModeContext& context)
{
    constexpr int PACKS_PER_AREA = 5;
    for (int area = 0; area < ExpeditionMap::SEGMENT_COUNT; ++area)
    {
        for (int pack = 0; pack < PACKS_PER_AREA; ++pack)
        {
            const float x = m_map.GetSegmentStart(area) + context.m_rng.RollInRange(150.f, ExpeditionMap::SEGMENT_LENGTH - 150.f);
            if (x < m_map.GetStartPosition().x + QUIET_START_DISTANCE) continue;
            const int packSize = context.m_challenge.ScaleCount(context.m_rng.RollInRange(2, 4 + area));
            for (int member = 0; member < packSize; ++member)
            {
                TrySpawnAt(x, MobAlertness::Idle, false, context);
            }
        }
    }
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::TickTriggers(RunModeContext& context)
{
    const int area = GetAreaIndex(context);

    const int noisyDoorId = context.m_interactions.GetNoisyDoorId();
    if (noisyDoorId != 0 && m_alarmedDoorIds.insert(noisyDoorId).second) SoundAlarm(noisyDoorId, context);

    const float playerX = context.m_party.GetCenter().x;
    const auto reached = std::find_if(m_checkpointXs.begin(), m_checkpointXs.end(),
                                      [playerX](float checkpointX) { return playerX >= checkpointX; });
    if (reached != m_checkpointXs.end())
    {
        m_checkpointXs.erase(reached);
        StartSwarm(2, context.m_challenge.ScaleCount(14 + 5 * area), 8.f, "A horde is coming!", context);
    }

    const float distanceToExit = m_map.GetExitZone().GetLeft() - playerX;
    if (!m_hasStartedFinalStretch && distanceToExit < FINAL_STRETCH_DISTANCE)
    {
        m_hasStartedFinalStretch = true;
        StartSwarm(4, context.m_challenge.ScaleCount(20 + 5 * area), 6.f, "They know you're leaving. Run for B!",
                   context);
    }
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::SoundAlarm(int doorId, RunModeContext& context)
{
    if (!IsGateDoor(doorId))
    {
        context.m_announcements.push_back("That lock was loud");
        const float playerX = context.m_party.GetCenter().x;
        for (int index = 0; index < context.m_challenge.ScaleCount(SIDE_ROOM_ALARM_MOBS); ++index)
        {
            const float distance = context.m_rng.RollInRange(SPAWN_NEAR, SPAWN_FAR);
            TrySpawnAt(playerX - distance, MobAlertness::Hunting, true, context);
        }
        return;
    }

    const int area = GetAreaIndex(context);
    context.m_world.SetBarred(doorId, true);
    StartSwarm(3, context.m_challenge.ScaleCount(16 + 6 * area), 7.f, "The gate's lock is loud. Hold them off!",
               context);
}

//-----------------------------------------------------------------------------------------
bool ExpeditionMode::IsGateDoor(int doorId) const
{
    return std::any_of(m_map.GetGates().begin(), m_map.GetGates().end(),
                       [doorId](const ExpeditionGate& gate) { return gate.m_doorId == doorId; });
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::UnbarGates(WorldMap& world) const
{
    for (const ExpeditionGate& gate : m_map.GetGates())
    {
        world.SetBarred(gate.m_doorId, false);
    }
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::TickSwarm(float seconds, RunModeContext& context)
{
    const int mobsToSend = m_swarm->Tick(seconds, context.m_mobs.GetHuntingCount());
    if (mobsToSend > 0) SpawnSwarmWave(mobsToSend, context);
    if (!m_swarm->IsOver()) return;

    UnbarGates(context.m_world);
    context.m_announcements.push_back("The swarm is beaten. Catch your breath.");
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::TickStragglers(float seconds, RunModeContext& context)
{
    m_secondsUntilStraggler -= seconds;
    if (m_secondsUntilStraggler > 0.f) return;
    m_secondsUntilStraggler = SECONDS_BETWEEN_STRAGGLERS / context.m_challenge.GetEnemyCountScale();

    const float distance = context.m_rng.RollInRange(SPAWN_NEAR, SPAWN_FAR);
    TrySpawnAt(context.m_party.GetCenter().x - distance, MobAlertness::Hunting, true, context);
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::StartSwarm(int waveCount, int mobsPerWave, float secondsBetweenWaves,
                                const char* announcement, RunModeContext& context)
{
    context.m_announcements.push_back(announcement);
    if (IsSwarming())
    {
        m_swarm->AddWaves(waveCount, mobsPerWave);
        return;
    }
    m_swarm.emplace(waveCount, mobsPerWave, secondsBetweenWaves);
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::SpawnSwarmWave(int mobCount, RunModeContext& context)
{
    const float playerX = context.m_party.GetCenter().x;
    for (int index = 0; index < mobCount; ++index)
    {
        // Half from each side; mobs that could not reach you (shut behind a gate) come from
        // the side that can.
        const float distance = context.m_rng.RollInRange(SPAWN_NEAR, SPAWN_FAR);
        const float firstSide = index % 2 == 0 ? 1.f : -1.f;
        if (TrySpawnAt(playerX + firstSide * distance, MobAlertness::Hunting, true, context)) continue;
        TrySpawnAt(playerX - firstSide * distance, MobAlertness::Hunting, true, context);
    }
}

//-----------------------------------------------------------------------------------------
bool ExpeditionMode::TrySpawnAt(float routeX, MobAlertness alertness, bool mustReachPlayer,
                                RunModeContext& context)
{
    if (context.m_mobs.GetCount() >= MAX_LIVING_MOBS) return false;
    const float x = std::clamp(routeX, 60.f, m_map.GetLength() - 60.f);
    const float halfWidth = m_map.GetHalfWidth(x);

    for (int attempt = 0; attempt < 4; ++attempt)
    {
        const float spawnX = x + context.m_rng.RollInRange(-60.f, 60.f);
        const float spawnY = m_map.GetCenterY(x) + context.m_rng.RollInRange(-halfWidth, halfWidth) * 0.7f;
        const Vec2 position(spawnX, spawnY);
        if (!context.m_world.IsWalkable(Disc2(position, 20.f))) continue;
        if (mustReachPlayer && !context.m_navigation.CanReachGoal(position)) continue;
        const int dangerLevel = GetDangerLevel(context);
        context.m_mobs.Spawn(MobDefinition::RollKind(dangerLevel, context.m_rng), position, alertness,
                             context.m_challenge.GetEnemyHealthScale(dangerLevel));
        return true;
    }
    return false;
}

//-----------------------------------------------------------------------------------------
int ExpeditionMode::GetAreaIndex(const RunModeContext& context) const
{
    return m_map.GetSegmentIndex(context.m_party.GetCenter().x);
}

//-----------------------------------------------------------------------------------------
int ExpeditionMode::GetDangerLevel(const RunModeContext& context) const
{
    return 1 + GetAreaIndex(context) * 2 + static_cast<int>(context.m_elapsedSeconds / 120.f);
}

//-----------------------------------------------------------------------------------------
float ExpeditionMode::GetProgress(const Vec2& position) const
{
    const Vec2 start = m_map.GetStartPosition();
    return ClampZeroToOne(InverseLerp(start.x, m_map.GetExitZone().GetLeft(), position.x));
}
