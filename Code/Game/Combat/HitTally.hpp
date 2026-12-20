#pragma once

#include <array>

#include "Game/Combat/AttackSource.hpp"

//-----------------------------------------------------------------------------------------
// What the player's attacks hit since it was last read: hits per source, and how many
// waves rolled through a crowd.
//-----------------------------------------------------------------------------------------
class HitTally
{
public:
    static constexpr int CROWD_SIZE = 5;

    void CountHit(AttackSource source);
    void CountCrowdedWave();

    int GetHits(AttackSource source) const;
    int GetCrowdedWaves() const;

private:
    std::array<int, ATTACK_SOURCE_COUNT> m_hits = {};
    int m_crowdedWaves = 0;
};
