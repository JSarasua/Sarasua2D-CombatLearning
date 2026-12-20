#include "Game/Combat/MeleeSwing.hpp"

#include <cmath>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Combat/ImpactEffects.hpp"
#include "Game/Mobs/MobSwarm.hpp"

//-----------------------------------------------------------------------------------------
MeleeSwing::MeleeSwing(const Vec2& origin, const Vec2& aimDirection, float reach,
                       float arcRadians, float damage, float knockback, const Rgba8& color)
    : m_origin(origin)
    , m_aimRadians(aimDirection.GetAngleRadians())
    , m_reach(reach)
    , m_arcRadians(arcRadians)
    , m_damage(damage)
    , m_knockback(knockback)
    , m_color(color)
{
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::Update(float seconds, MobSwarm& swarm, ImpactEffects& impacts)
{
    if (!m_hasHit)
    {
        HitEverythingInArc(swarm, impacts);
        m_hasHit = true;
    }
    m_remainingSeconds -= seconds;
}

//-----------------------------------------------------------------------------------------
bool MeleeSwing::IsFinished() const
{
    return m_remainingSeconds <= 0.f;
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::Render() const
{
    constexpr int SEGMENTS = 14;
    const float fade = ClampZeroToOne(m_remainingSeconds / VISIBLE_SECONDS);
    const Rgba8 color = m_color.WithAlpha(static_cast<unsigned char>(150.f * fade));

    const float startRadians = m_aimRadians - m_arcRadians * 0.5f;
    const float stepRadians = m_arcRadians / static_cast<float>(SEGMENTS);
    for (int segment = 0; segment < SEGMENTS; ++segment)
    {
        const float fromRadians = startRadians + stepRadians * static_cast<float>(segment);
        const Vec2 from = m_origin + Vec2::MakeFromPolarRadians(fromRadians, m_reach);
        const Vec2 to = m_origin + Vec2::MakeFromPolarRadians(fromRadians + stepRadians, m_reach);
        g_theRenderer->DrawTriangle(m_origin, from, to, color);
    }
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::HitEverythingInArc(MobSwarm& swarm, ImpactEffects& impacts) const
{
    for (Mob& mob : swarm.GetMobs())
    {
        const Vec2 toMob = mob.GetPosition() - m_origin;
        const float distance = toMob.GetLength();
        const float mobRadius = mob.GetBody().radius;
        if (distance > m_reach + mobRadius) continue;

        // A mob whose edge pokes into the arc counts, not only one whose centre is inside.
        const float edgeAllowanceRadians =
            distance > mobRadius ? std::asin(mobRadius / distance) : PI;
        const float offAimRadians =
            Absolute(GetAngleDifferenceRadians(m_aimRadians, toMob.GetAngleRadians()));
        if (offAimRadians > m_arcRadians * 0.5f + edgeAllowanceRadians) continue;

        mob.TakeDamage(m_damage, toMob, m_knockback);
        impacts.AddDamageNumber(mob.GetPosition() - Vec2(0.f, mobRadius), m_damage, m_color);
    }
}
