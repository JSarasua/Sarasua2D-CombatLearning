#pragma once

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Vec2.hpp"

class ImpactEffects;
class MobSwarm;

//-----------------------------------------------------------------------------------------
// One sweep of a melee weapon. It hits everything in its arc on the tick it is made, then
// lingers briefly so the player can see what it covered.
//-----------------------------------------------------------------------------------------
class MeleeSwing
{
public:
    MeleeSwing(const Vec2& origin, const Vec2& aimDirection, float reach, float arcRadians,
               float damage, float knockback, const Rgba8& color);

    void Update(float seconds, MobSwarm& swarm, ImpactEffects& impacts);
    bool IsFinished() const;
    void Render() const;

private:
    void HitEverythingInArc(MobSwarm& swarm, ImpactEffects& impacts) const;

    static constexpr float VISIBLE_SECONDS = 0.15f;

    Vec2 m_origin;
    float m_aimRadians = 0.f;
    float m_reach = 0.f;
    float m_arcRadians = 0.f;
    float m_damage = 0.f;
    float m_knockback = 0.f;
    Rgba8 m_color;
    float m_remainingSeconds = VISIBLE_SECONDS;
    bool m_hasHit = false;
};
