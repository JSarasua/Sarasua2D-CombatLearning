#pragma once

#include "Engine/Math/Disc2.hpp"

//-----------------------------------------------------------------------------------------
// A barrier around the player that soaks up damage until it is spent or runs out of time.
//-----------------------------------------------------------------------------------------
class ArcaneShield
{
public:
    void Raise(float amount, float seconds);
    void Tick(float seconds);

    // Takes what it can of the damage and returns how much it took.
    float Absorb(float damage);

    bool IsUp() const;
    void Render(const Disc2& body) const;

private:
    float m_amountLeft = 0.f;
    float m_fullAmount = 0.f;
    float m_secondsLeft = 0.f;
};
