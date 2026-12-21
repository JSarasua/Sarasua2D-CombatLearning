#include "Game/Player/RotationResources.hpp"

#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------
void RotationResources::Tick(float seconds)
{
    m_opportunitySeconds = Max(0.f, m_opportunitySeconds - seconds);
    m_furySeconds = Max(0.f, m_furySeconds - seconds);
}

//-----------------------------------------------------------------------------------------
void RotationResources::OnBasicAttackLanded()
{
    GainMomentum(IsFurious() ? 2 : 1);
    if (m_rng.RollChance(OPPORTUNITY_CHANCE_PER_LANDED_ATTACK)) m_opportunitySeconds = OPPORTUNITY_SECONDS;
}

//-----------------------------------------------------------------------------------------
void RotationResources::GainMomentum(int amount)
{
    m_momentum = Min(MAX_MOMENTUM, m_momentum + amount);
}

//-----------------------------------------------------------------------------------------
int RotationResources::SpendAllMomentum()
{
    const int spent = m_momentum;
    m_momentum = 0;
    return spent;
}

//-----------------------------------------------------------------------------------------
void RotationResources::ConsumeOpportunity()
{
    m_opportunitySeconds = 0.f;
}

//-----------------------------------------------------------------------------------------
void RotationResources::StartFury(float seconds)
{
    m_furySeconds = seconds;
    m_fullFurySeconds = seconds;
}

//-----------------------------------------------------------------------------------------
int RotationResources::GetMomentum() const
{
    return m_momentum;
}

//-----------------------------------------------------------------------------------------
bool RotationResources::HasOpportunity() const
{
    return m_opportunitySeconds > 0.f;
}

//-----------------------------------------------------------------------------------------
float RotationResources::GetOpportunityFraction() const
{
    return m_opportunitySeconds / OPPORTUNITY_SECONDS;
}

//-----------------------------------------------------------------------------------------
bool RotationResources::IsFurious() const
{
    return m_furySeconds > 0.f;
}

//-----------------------------------------------------------------------------------------
float RotationResources::GetFuryFraction() const
{
    if (m_fullFurySeconds <= 0.f) return 0.f;
    return m_furySeconds / m_fullFurySeconds;
}

//-----------------------------------------------------------------------------------------
float RotationResources::GetDamageMultiplier() const
{
    return IsFurious() ? FURY_DAMAGE_MULTIPLIER : 1.f;
}

//-----------------------------------------------------------------------------------------
float RotationResources::GetAttackCooldownMultiplier() const
{
    return IsFurious() ? FURY_ATTACK_COOLDOWN_MULTIPLIER : 1.f;
}

//-----------------------------------------------------------------------------------------
bool RotationResources::IsMomentumFull() const
{
    return m_momentum >= MAX_MOMENTUM;
}
