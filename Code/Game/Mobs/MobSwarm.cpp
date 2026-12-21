#include "Game/Mobs/MobSwarm.hpp"

#include <algorithm>

#include "Game/World/NavigationField.hpp"
#include "Game/World/WorldMap.hpp"

//-----------------------------------------------------------------------------------------
void MobSwarm::Spawn(MobKind kind, const Vec2& position, MobAlertness alertness, float healthScale)
{
    m_mobs.emplace_back(m_nextMobId++, kind, position, alertness, healthScale);
}

//-----------------------------------------------------------------------------------------
void MobSwarm::Update(float seconds, const Vec2& chaseTarget, const NavigationField& navigation,
                      const WorldMap& world)
{
    Update(seconds, std::vector<Vec2>{chaseTarget}, navigation, world);
}

//-----------------------------------------------------------------------------------------
void MobSwarm::Update(float seconds, const std::vector<Vec2>& chaseTargets, const NavigationField& navigation,
                      const WorldMap& world)
{
    for (const Vec2& target : chaseTargets)
    {
        WakeIdleMobsNear(target);
    }
    for (Mob& mob : m_mobs)
    {
        if (!mob.IsHunting() || chaseTargets.empty())
        {
            mob.Idle(seconds);
            continue;
        }
        const std::optional<Vec2> pathDirection = navigation.GetDirectionToGoal(mob.GetPosition());
        if (pathDirection)
        {
            mob.WalkAlong(*pathDirection, seconds);
            continue;
        }
        const Vec2 target = FindNearest(chaseTargets, mob.GetPosition());
        mob.WalkAlong((target - mob.GetPosition()).GetNormalized(), seconds);
    }
    SeparateOverlappingMobs();

    for (Mob& mob : m_mobs)
    {
        Disc2 body = mob.GetBody();
        if (world.PushOut(body)) mob.MoveBy(body.center - mob.GetPosition());
    }
}

//-----------------------------------------------------------------------------------------
Vec2 MobSwarm::FindNearest(const std::vector<Vec2>& points, const Vec2& from)
{
    Vec2 nearest = points.front();
    for (const Vec2& point : points)
    {
        if (point.GetDistanceSquaredTo(from) < nearest.GetDistanceSquaredTo(from)) nearest = point;
    }
    return nearest;
}

//-----------------------------------------------------------------------------------------
int MobSwarm::GetHuntingCount() const
{
    return static_cast<int>(std::count_if(m_mobs.begin(), m_mobs.end(),
                                          [](const Mob& mob) { return mob.IsHunting(); }));
}

//-----------------------------------------------------------------------------------------
void MobSwarm::WakeIdleMobsNear(const Vec2& target)
{
    std::vector<Vec2> newlyHunting;
    for (Mob& mob : m_mobs)
    {
        if (mob.IsHunting()) continue;
        if ((mob.GetPosition() - target).GetLengthSquared() > NOTICE_DISTANCE * NOTICE_DISTANCE) continue;
        mob.StartHunting();
        newlyHunting.push_back(mob.GetPosition());
    }

    // A pack goes together: anything idle near a mob that just woke joins it.
    while (!newlyHunting.empty())
    {
        const Vec2 waker = newlyHunting.back();
        newlyHunting.pop_back();
        for (Mob& mob : m_mobs)
        {
            if (mob.IsHunting()) continue;
            if ((mob.GetPosition() - waker).GetLengthSquared() > WAKE_NEIGHBOR_DISTANCE * WAKE_NEIGHBOR_DISTANCE)
                continue;
            mob.StartHunting();
            newlyHunting.push_back(mob.GetPosition());
        }
    }
}

//-----------------------------------------------------------------------------------------
std::vector<Mob> MobSwarm::TakeDeadMobs()
{
    std::vector<Mob> deadMobs;
    for (const Mob& mob : m_mobs)
    {
        if (mob.IsDead()) deadMobs.push_back(mob);
    }
    std::erase_if(m_mobs, [](const Mob& mob) { return mob.IsDead(); });
    return deadMobs;
}

//-----------------------------------------------------------------------------------------
std::vector<Mob>& MobSwarm::GetMobs()
{
    return m_mobs;
}

//-----------------------------------------------------------------------------------------
const std::vector<Mob>& MobSwarm::GetMobs() const
{
    return m_mobs;
}

//-----------------------------------------------------------------------------------------
const Mob* MobSwarm::FindNearest(const Vec2& position) const
{
    const Mob* nearest = nullptr;
    float nearestDistanceSquared = 0.f;
    for (const Mob& mob : m_mobs)
    {
        const float distanceSquared = mob.GetPosition().GetDistanceSquaredTo(position);
        if (!nearest || distanceSquared < nearestDistanceSquared)
        {
            nearest = &mob;
            nearestDistanceSquared = distanceSquared;
        }
    }
    return nearest;
}

//-----------------------------------------------------------------------------------------
int MobSwarm::GetCount() const
{
    return static_cast<int>(m_mobs.size());
}

//-----------------------------------------------------------------------------------------
void MobSwarm::Render() const
{
    for (const Mob& mob : m_mobs)
    {
        mob.Render();
    }
}

//-----------------------------------------------------------------------------------------
void MobSwarm::SeparateOverlappingMobs()
{
    // Every pair; the director caps the swarm well below where this starts to cost.
    const std::size_t count = m_mobs.size();
    for (std::size_t first = 0; first < count; ++first)
    {
        for (std::size_t second = first + 1; second < count; ++second)
        {
            Mob& a = m_mobs[first];
            Mob& b = m_mobs[second];
            const Vec2 apart = b.GetPosition() - a.GetPosition();
            const float minimumDistance = a.GetBody().radius + b.GetBody().radius;
            const float distanceSquared = apart.GetLengthSquared();
            if (distanceSquared >= minimumDistance * minimumDistance) continue;

            const float distance = apart.GetLength();
            const Vec2 direction = distance > 0.f ? apart / distance : Vec2::RIGHT;
            const Vec2 halfPush = direction * ((minimumDistance - distance) * 0.5f);
            a.MoveBy(-halfPush);
            b.MoveBy(halfPush);
        }
    }
}
