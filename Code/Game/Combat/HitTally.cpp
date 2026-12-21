#include "Game/Combat/HitTally.hpp"

//-----------------------------------------------------------------------------------------
void HitTally::CountHit(AttackSource source, const DamageCredit& credit, const DamageDealt& dealt)
{
    ++m_hits[static_cast<int>(source)];
    m_damage.Record(credit, dealt);
}

//-----------------------------------------------------------------------------------------
const DamageLedger& HitTally::GetDamage() const
{
    return m_damage;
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
