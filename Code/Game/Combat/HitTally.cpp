#include "Game/Combat/HitTally.hpp"

//-----------------------------------------------------------------------------------------
void HitTally::CountHit(AttackSource source)
{
    ++m_hits[static_cast<int>(source)];
}

//-----------------------------------------------------------------------------------------
void HitTally::CountCrowdedWave()
{
    ++m_crowdedWaves;
}

//-----------------------------------------------------------------------------------------
int HitTally::GetHits(AttackSource source) const
{
    return m_hits[static_cast<int>(source)];
}

//-----------------------------------------------------------------------------------------
int HitTally::GetCrowdedWaves() const
{
    return m_crowdedWaves;
}
