#include "Game/Run/ExpeditionMode.hpp"

#include <algorithm>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Player/Player.hpp"
#include "Game/UI/Hud.hpp"
#include "Game/World/NavigationField.hpp"
#include "Game/World/WorldInteractions.hpp"
#include "Game/World/WorldMap.hpp"

//-----------------------------------------------------------------------------------------
ExpeditionMode::ExpeditionMode(WorldMap& world, RandomNumberGenerator& rng)
    : m_map(ExpeditionMap::Build(world, rng))
{
    for (int segment = 0; segment < ExpeditionMap::SEGMENT_COUNT; ++segment)
    {
        m_hordeTriggerXs.push_back(m_map.GetSegmentStart(segment) + ExpeditionMap::SEGMENT_LENGTH * 0.5f);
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
    if (!m_hasPlacedTreasure) PlaceTreasure(context);
    TickHordeTriggers(context);
    TickLockNoise(context);
    TickTrickle(seconds, context);
}

//-----------------------------------------------------------------------------------------
bool ExpeditionMode::IsWon(const Player& player, float) const
{
    return m_map.GetExitZone().Contains(player.GetPosition());
}

//-----------------------------------------------------------------------------------------
String ExpeditionMode::DescribeStatus(const Player& player, float elapsedSeconds) const
{
    const int segment = m_map.GetSegmentIndex(player.GetPosition().x) + 1;
    return String::Format("%s   Area %d of %d   %d%% to B", Hud::FormatClock(elapsedSeconds).c_str(),
                          segment, ExpeditionMap::SEGMENT_COUNT,
                          static_cast<int>(GetProgress(player.GetPosition()) * 100.f));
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
void ExpeditionMode::PlaceTreasure(RunModeContext& context)
{
    m_hasPlacedTreasure = true;
    std::vector<WeaponKind> unfound;
    for (int index = 0; index < WEAPON_KIND_COUNT; ++index)
    {
        const WeaponKind weapon = static_cast<WeaponKind>(index);
        if (!context.m_player.GetWeapons().Has(weapon)) unfound.push_back(weapon);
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
void ExpeditionMode::TickHordeTriggers(RunModeContext& context)
{
    const float playerX = context.m_player.GetPosition().x;
    const auto reached = std::find_if(m_hordeTriggerXs.begin(), m_hordeTriggerXs.end(),
                                      [playerX](float triggerX) { return playerX >= triggerX; });
    if (reached != m_hordeTriggerXs.end())
    {
        const int segment = m_map.GetSegmentIndex(*reached);
        m_hordeTriggerXs.erase(reached);
        context.m_announcements.push_back("A horde is coming!");
        SpawnHorde(24 + 10 * segment, context);
    }

    const float distanceToExit = m_map.GetExitZone().GetLeft() - playerX;
    if (!m_hasAnnouncedFinalRush && distanceToExit < FINAL_RUSH_DISTANCE)
    {
        m_hasAnnouncedFinalRush = true;
        context.m_announcements.push_back("They know you're leaving. Run for B!");
        SpawnHorde(45, context);
    }
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::TickLockNoise(RunModeContext& context)
{
    const bool isMakingNoise = context.m_interactions.IsMakingNoise();
    const bool hasJustStarted = isMakingNoise && !m_wasMakingNoise;
    m_wasMakingNoise = isMakingNoise;
    if (!hasJustStarted) return;

    const int segment = m_map.GetSegmentIndex(context.m_player.GetPosition().x);
    const float playerX = context.m_player.GetPosition().x;
    for (int index = 0; index < 10 + 4 * segment; ++index)
    {
        TrySpawnAt(playerX - context.m_rng.RollInRange(TRICKLE_NEAR, TRICKLE_FAR), true, context);
    }
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::TickTrickle(float seconds, RunModeContext& context)
{
    const int segment = m_map.GetSegmentIndex(context.m_player.GetPosition().x);
    float spawnsPerSecond = 0.8f + 0.4f * segment + 0.1f * (context.m_elapsedSeconds / 60.f);
    if (context.m_interactions.IsMakingNoise()) spawnsPerSecond += 2.f;
    if (m_hasAnnouncedFinalRush) spawnsPerSecond += 2.5f;

    m_owedSpawns += spawnsPerSecond * seconds;
    while (m_owedSpawns >= 1.f)
    {
        m_owedSpawns -= 1.f;
        const bool isBehind = context.m_rng.RollChance(0.35f);
        const float distance = context.m_rng.RollInRange(TRICKLE_NEAR, TRICKLE_FAR);
        const float playerX = context.m_player.GetPosition().x;
        TrySpawnAt(isBehind ? playerX - distance : playerX + distance, true, context);
    }
}

//-----------------------------------------------------------------------------------------
void ExpeditionMode::SpawnHorde(int mobCount, RunModeContext& context)
{
    const float playerX = context.m_player.GetPosition().x;
    for (int index = 0; index < mobCount; ++index)
    {
        const float distance = context.m_rng.RollInRange(TRICKLE_NEAR, TRICKLE_FAR + 200.f);
        const bool isBehind = index % 2 == 0;
        // Mobs ahead of a locked gate wait there for you; that is part of the horde too.
        TrySpawnAt(isBehind ? playerX - distance : playerX + distance, false, context);
    }
}

//-----------------------------------------------------------------------------------------
bool ExpeditionMode::TrySpawnAt(float routeX, bool mustReachPlayer, RunModeContext& context)
{
    if (context.m_mobs.GetCount() >= MAX_LIVING_MOBS) return false;
    const float x = std::clamp(routeX, 60.f, m_map.GetLength() - 60.f);
    const float halfWidth = m_map.GetHalfWidth(x);

    for (int attempt = 0; attempt < 4; ++attempt)
    {
        const Vec2 position(x + context.m_rng.RollInRange(-60.f, 60.f),
                            m_map.GetCenterY(x) + context.m_rng.RollInRange(-halfWidth, halfWidth) * 0.7f);
        if (!context.m_world.IsWalkable(Disc2(position, 20.f))) continue;
        if (mustReachPlayer && !context.m_navigation.CanReachGoal(position)) continue;
        context.m_mobs.Spawn(MobDefinition::RollKind(GetDangerLevel(context), context.m_rng), position);
        return true;
    }
    return false;
}

//-----------------------------------------------------------------------------------------
int ExpeditionMode::GetDangerLevel(const RunModeContext& context) const
{
    const int segment = m_map.GetSegmentIndex(context.m_player.GetPosition().x);
    return 1 + segment * 2 + static_cast<int>(context.m_elapsedSeconds / 120.f);
}

//-----------------------------------------------------------------------------------------
float ExpeditionMode::GetProgress(const Vec2& position) const
{
    const Vec2 start = m_map.GetStartPosition();
    return ClampZeroToOne(InverseLerp(start.x, m_map.GetExitZone().GetLeft(), position.x));
}
