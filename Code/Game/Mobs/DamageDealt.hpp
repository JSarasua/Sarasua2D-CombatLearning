#pragma once

// What one hit did to a mob: the health it took (no more than the mob had left) and
// whether it was the killing blow.
struct DamageDealt
{
    float m_amount = 0.f;
    bool m_wasKillingBlow = false;
};
