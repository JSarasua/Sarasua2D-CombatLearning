#pragma once

#include <vector>

#include "Game/Mobs/Mob.hpp"

class NavigationField;
class WorldMap;

class MobSwarm
{
public:
    void Spawn(MobKind kind, const Vec2& position, MobAlertness alertness = MobAlertness::Hunting);
    // Each hunting mob follows the navigation field toward the target where it can, and walks
    // straight at it where the field does not reach; then nobody is left inside a wall. Idle
    // mobs start hunting when the target comes near, and wake the idle mobs around them.
    void Update(float seconds, const Vec2& chaseTarget, const NavigationField& navigation,
                const WorldMap& world);

    std::vector<Mob> TakeDeadMobs();

    std::vector<Mob>& GetMobs();
    const std::vector<Mob>& GetMobs() const;
    const Mob* FindNearest(const Vec2& position) const;
    int GetCount() const;
    int GetHuntingCount() const;

    void Render() const;

private:
    void SeparateOverlappingMobs();
    void WakeIdleMobsNear(const Vec2& target);

    static constexpr float NOTICE_DISTANCE = 320.f;
    static constexpr float WAKE_NEIGHBOR_DISTANCE = 160.f;

    std::vector<Mob> m_mobs;
    int m_nextMobId = 1;
};
