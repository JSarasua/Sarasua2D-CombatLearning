#pragma once

#include "Engine/Math/RandomNumberGenerator.hpp"

//-----------------------------------------------------------------------------------------
// What the Rotation combat style keeps track of. Basic attacks that land build Momentum,
// up to MAX_MOMENTUM, which a finisher spends all at once; they also have a chance to grant
// Opportunity, a short window in which the proc ability can be used. Fury is a big cooldown
// that makes everything hit harder and faster while it lasts.
//-----------------------------------------------------------------------------------------
class RotationResources
{
public:
    static constexpr int MAX_MOMENTUM = 5;
    static constexpr float OPPORTUNITY_CHANCE_PER_LANDED_ATTACK = 0.2f;
    static constexpr float OPPORTUNITY_SECONDS = 6.f;
    static constexpr float FURY_DAMAGE_MULTIPLIER = 1.5f;
    static constexpr float FURY_ATTACK_COOLDOWN_MULTIPLIER = 0.7f;

    void Tick(float seconds);
    void OnBasicAttackLanded();

    void GainMomentum(int amount);
    // Returns how much Momentum was spent.
    int SpendAllMomentum();
    void ConsumeOpportunity();
    void StartFury(float seconds);

    int GetMomentum() const;
    bool IsMomentumFull() const;
    bool HasOpportunity() const;
    float GetOpportunityFraction() const;
    bool IsFurious() const;
    float GetFuryFraction() const;
    float GetDamageMultiplier() const;
    float GetAttackCooldownMultiplier() const;

private:
    // Seeded the same every run, so a replay or a networked peer rolls the same procs.
    RandomNumberGenerator m_rng{7u};
    int m_momentum = 0;
    float m_opportunitySeconds = 0.f;
    float m_furySeconds = 0.f;
    float m_fullFurySeconds = 0.f;
};
