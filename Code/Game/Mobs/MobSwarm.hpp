#pragma once

#include <vector>

#include "Game/Mobs/Mob.hpp"

class NavigationField;
class WorldMap;

class MobSwarm
{
public:
    void Spawn(MobKind kind, const Vec2& position);
    // Each mob follows the navigation field toward the target where it can, and walks
    // straight at it where the field does not reach; then nobody is left inside a wall.
    void Update(float seconds, const Vec2& chaseTarget, const NavigationField& navigation,
                const WorldMap& world);

    std::vector<Mob> TakeDeadMobs();

    std::vector<Mob>& GetMobs();
    const std::vector<Mob>& GetMobs() const;
    const Mob* FindNearest(const Vec2& position) const;
    int GetCount() const;

    void Render() const;

private:
    void SeparateOverlappingMobs();

    std::vector<Mob> m_mobs;
    int m_nextMobId = 1;
};
