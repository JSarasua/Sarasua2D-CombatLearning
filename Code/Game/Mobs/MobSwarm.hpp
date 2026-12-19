#pragma once

#include <vector>

#include "Game/Mobs/Mob.hpp"

class MobSwarm
{
public:
    void Spawn(MobKind kind, const Vec2& position);
    void Update(float seconds, const Vec2& chaseTarget);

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
