#pragma once

#include <array>

#include "Game/Combat/AttackSource.hpp"
#include "Game/Combat/DamageLedger.hpp"

//-----------------------------------------------------------------------------------------
// What the player's attacks hit since it was last read: hits per source, how many waves
// rolled through a crowd, and the damage and kills each skill or basic attack is owed.
//-----------------------------------------------------------------------------------------
class HitTally
{
public:
    static constexpr int CROWD_SIZE = 5;

    void CountHit(AttackSource source, const DamageCredit& credit, const DamageDealt& dealt);
    void CountCrowdedWave();

    int GetHits(AttackSource source) const;
    int GetCrowdedWaves() const;
    const DamageLedger& GetDamage() const;

private:
    std::array<int, ATTACK_SOURCE_COUNT> m_hits = {};
    int m_crowdedWaves = 0;
    DamageLedger m_damage;
};
