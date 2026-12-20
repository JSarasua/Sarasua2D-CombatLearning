#include "Game/Mobs/MobSwarm.hpp"

#include <algorithm>

#include "Game/World/NavigationField.hpp"
#include "Game/World/WorldMap.hpp"

//-----------------------------------------------------------------------------------------
void MobSwarm::Spawn(MobKind kind, const Vec2& position)
{
    m_mobs.emplace_back(m_nextMobId++, kind, position);
}

//-----------------------------------------------------------------------------------------
void MobSwarm::Update(float seconds, const Vec2& chaseTarget, const NavigationField& navigation,
                      const WorldMap& world)
{
    for (Mob& mob : m_mobs)
    {
        const std::optional<Vec2> pathDirection = navigation.GetDirectionToGoal(mob.GetPosition());
        mob.WalkAlong(pathDirection.value_or((chaseTarget - mob.GetPosition()).GetNormalized()), seconds);
    }
    SeparateOverlappingMobs();

    for (Mob& mob : m_mobs)
    {
        Disc2 body = mob.GetBody();
        if (world.PushOut(body)) mob.MoveBy(body.center - mob.GetPosition());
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
