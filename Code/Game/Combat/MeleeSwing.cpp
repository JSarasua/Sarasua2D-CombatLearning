#include "Game/Combat/MeleeSwing.hpp"

#include <algorithm>
#include <cmath>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/DeterministicMath.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Combat/HitTally.hpp"
#include "Game/Combat/ImpactEffects.hpp"
#include "Game/Mobs/MobSwarm.hpp"

//-----------------------------------------------------------------------------------------
MeleeSwing MeleeSwing::MakeBlade(const Vec2& origin, const Vec2& aimDirection, float reach, float arcRadians,
                                 float damage, float knockback, const Rgba8& color, float sweepSign,
                                 AttackSource source)
{
    return MeleeSwing(Shape::Blade, origin, aimDirection.GetAngleRadians(), reach, arcRadians, damage,
                      knockback, color, sweepSign, source);
}

//-----------------------------------------------------------------------------------------
MeleeSwing MeleeSwing::MakeBurst(const Vec2& origin, float radius, float damage, float knockback,
                                 const Rgba8& color, float slowFraction, float slowSeconds,
                                 AttackSource source)
{
    MeleeSwing burst(Shape::Burst, origin, 0.f, radius, TWO_PI, damage, knockback, color, 1.f, source);
    burst.m_slowFraction = slowFraction;
    burst.m_slowSeconds = slowSeconds;
    return burst;
}

//-----------------------------------------------------------------------------------------
MeleeSwing::MeleeSwing(Shape shape, const Vec2& origin, float aimRadians, float reach, float arcRadians,
                       float damage, float knockback, const Rgba8& color, float sweepSign,
                       AttackSource source)
    : m_shape(shape)
    , m_origin(origin)
    , m_aimRadians(aimRadians)
    , m_reach(reach)
    , m_arcRadians(arcRadians)
    , m_damage(damage)
    , m_knockback(knockback)
    , m_color(color)
    , m_sweepSign(sweepSign)
    , m_source(source)
    , m_sweepSeconds(shape == Shape::Burst
                         ? 0.f
                         : std::clamp(arcRadians / SWEEP_RADIANS_PER_SECOND, MIN_SWEEP_SECONDS, MAX_SWEEP_SECONDS))
{
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::AlsoSlow(float fraction, float seconds)
{
    m_slowFraction = fraction;
    m_slowSeconds = seconds;
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::CreditTo(const DamageCredit& credit)
{
    m_credit = credit;
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::Update(float seconds, MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally)
{
    if (m_shape == Shape::Burst)
    {
        if (m_elapsedSeconds == 0.f) HitEverythingInRange(swarm, impacts, tally);
        m_elapsedSeconds += seconds;
        return;
    }

    m_elapsedSeconds += seconds;
    HitMobsTheEdgeHasReached(swarm, impacts, tally);
}

//-----------------------------------------------------------------------------------------
bool MeleeSwing::IsFinished() const
{
    if (m_shape == Shape::Burst) return m_elapsedSeconds >= BURST_SECONDS;
    return m_elapsedSeconds >= m_sweepSeconds + FADE_SECONDS;
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::Render() const
{
    if (m_shape == Shape::Burst)
    {
        RenderBurst();
        return;
    }
    if (IsThrust())
    {
        RenderThrust();
        return;
    }
    RenderBladeTrail();
    if (!HasFinishedSweeping()) RenderBlade();
}

//-----------------------------------------------------------------------------------------
bool MeleeSwing::IsThrust() const
{
    return m_arcRadians <= THRUST_MAX_ARC_RADIANS;
}

//-----------------------------------------------------------------------------------------
float MeleeSwing::GetSweptRadians() const
{
    return m_arcRadians * ClampZeroToOne(m_elapsedSeconds / m_sweepSeconds);
}

//-----------------------------------------------------------------------------------------
float MeleeSwing::GetBladeRadians() const
{
    const float startRadians = m_aimRadians - m_sweepSign * m_arcRadians * 0.5f;
    return startRadians + m_sweepSign * GetSweptRadians();
}

//-----------------------------------------------------------------------------------------
bool MeleeSwing::HasFinishedSweeping() const
{
    return m_elapsedSeconds >= m_sweepSeconds;
}

//-----------------------------------------------------------------------------------------
float MeleeSwing::GetFade() const
{
    if (!HasFinishedSweeping()) return 1.f;
    return ClampZeroToOne(1.f - (m_elapsedSeconds - m_sweepSeconds) / FADE_SECONDS);
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::HitMobsTheEdgeHasReached(MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally)
{
    const float startRadians = m_aimRadians - m_sweepSign * m_arcRadians * 0.5f;
    const float sweptRadians = GetSweptRadians();
    for (Mob& mob : swarm.GetMobs())
    {
        if (std::find(m_hitMobIds.begin(), m_hitMobIds.end(), mob.GetId()) != m_hitMobIds.end()) continue;

        const Vec2 toMob = mob.GetPosition() - m_origin;
        const float distance = toMob.GetLength();
        const float mobRadius = mob.GetBody().radius;
        if (distance > m_reach + mobRadius) continue;

        // A mob whose edge pokes into the arc counts, not only one whose centre is inside.
        const float edgeAllowanceRadians = distance > mobRadius ? DeterministicMath::Asin(mobRadius / distance) : PI;
        // How far round from where the blade started, in the direction it sweeps.
        float aroundRadians = Wrap(m_sweepSign * (toMob.GetAngleRadians() - startRadians), 0.f, TWO_PI);
        if (aroundRadians > TWO_PI - edgeAllowanceRadians) aroundRadians -= TWO_PI;

        const bool isInArc = aroundRadians <= m_arcRadians + edgeAllowanceRadians;
        const bool hasEdgeReached = aroundRadians <= sweptRadians + edgeAllowanceRadians;
        if (isInArc && hasEdgeReached) Hit(mob, impacts, tally);
    }
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::HitEverythingInRange(MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally)
{
    for (Mob& mob : swarm.GetMobs())
    {
        const float distance = (mob.GetPosition() - m_origin).GetLength();
        if (distance <= m_reach + mob.GetBody().radius) Hit(mob, impacts, tally);
    }
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::Hit(Mob& mob, ImpactEffects& impacts, HitTally& tally)
{
    m_hitMobIds.push_back(mob.GetId());
    const DamageDealt dealt = mob.TakeDamage(m_damage, mob.GetPosition() - m_origin, m_knockback);
    if (m_slowSeconds > 0.f) mob.Slow(m_slowFraction, m_slowSeconds);
    tally.CountHit(m_source, m_credit, dealt);
    impacts.AddDamageNumber(mob.GetPosition() - Vec2(0.f, mob.GetBody().radius), m_damage, m_color);
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::RenderBladeTrail() const
{
    // The trail is a crescent behind the edge, brightest at the edge and fading to nothing a
    // little way back, so it reads as motion rather than a filled pie slice.
    constexpr int SEGMENTS = 18;
    const float trailRadians = std::min(GetSweptRadians(), Max(0.9f, m_arcRadians * 0.6f));
    if (trailRadians <= 0.f) return;

    const float fade = GetFade();
    const float bladeRadians = GetBladeRadians();
    const float innerRadius = m_reach * BLADE_INNER_FRACTION;
    for (int segment = 0; segment < SEGMENTS; ++segment)
    {
        const float nearEdge = static_cast<float>(segment) / SEGMENTS;
        const float farEdge = static_cast<float>(segment + 1) / SEGMENTS;
        const float fromRadians = bladeRadians - m_sweepSign * trailRadians * nearEdge;
        const float toRadians = bladeRadians - m_sweepSign * trailRadians * farEdge;
        const unsigned char alpha = static_cast<unsigned char>(170.f * fade * (1.f - nearEdge) * (1.f - nearEdge));
        const Rgba8 color = m_color.WithAlpha(alpha);

        // The inner edge of the crescent pulls in toward the tail, like a curved slash.
        const float innerFrom = Lerp(innerRadius, m_reach * 0.85f, nearEdge);
        const float innerTo = Lerp(innerRadius, m_reach * 0.85f, farEdge);
        const Vec2 outerA = m_origin + Vec2::MakeFromPolarRadians(fromRadians, m_reach);
        const Vec2 outerB = m_origin + Vec2::MakeFromPolarRadians(toRadians, m_reach);
        const Vec2 innerA = m_origin + Vec2::MakeFromPolarRadians(fromRadians, innerFrom);
        const Vec2 innerB = m_origin + Vec2::MakeFromPolarRadians(toRadians, innerTo);
        g_theRenderer->DrawTriangle(innerA, outerA, outerB, color);
        g_theRenderer->DrawTriangle(innerA, outerB, innerB, color);
    }
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::RenderBlade() const
{
    const Vec2 direction = Vec2::MakeFromPolarRadians(GetBladeRadians());
    const Vec2 hilt = m_origin + direction * (m_reach * BLADE_INNER_FRACTION);
    const Vec2 tip = m_origin + direction * m_reach;
    const Rgba8 steel = Rgba8::Lerp(m_color, Rgba8::WHITE, 0.65f);
    g_theRenderer->DrawLine(hilt, tip, steel, 5.f);
    g_theRenderer->DrawLine(hilt, hilt + direction * 6.f, m_color, 9.f);
    const Vec2 guard = direction.GetRotatedQuarterTurn() * 8.f;
    g_theRenderer->DrawLine(hilt - guard, hilt + guard, m_color, 4.f);
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::RenderThrust() const
{
    // The blade shoots out along the aim and leaves a streak the length of its reach.
    const Vec2 direction = Vec2::MakeFromPolarRadians(m_aimRadians);
    const float extension = Lerp(0.3f, 1.f, ClampZeroToOne(m_elapsedSeconds / m_sweepSeconds));
    const Vec2 tip = m_origin + direction * (m_reach * extension);
    const Vec2 hilt = tip - direction * (m_reach * (1.f - BLADE_INNER_FRACTION) * 0.5f);
    const float fade = GetFade();

    const Vec2 streakStart = m_origin + direction * (m_reach * BLADE_INNER_FRACTION);
    const Vec2 side = direction.GetRotatedQuarterTurn() * 7.f;
    const Rgba8 streak = m_color.WithAlpha(static_cast<unsigned char>(170.f * fade));
    g_theRenderer->DrawTriangle(streakStart - side, tip, streakStart + side, streak);

    if (HasFinishedSweeping()) return;
    const Rgba8 steel = Rgba8::Lerp(m_color, Rgba8::WHITE, 0.65f);
    g_theRenderer->DrawLine(hilt, tip, steel, 5.f);
    const Vec2 guard = direction.GetRotatedQuarterTurn() * 8.f;
    g_theRenderer->DrawLine(hilt - guard, hilt + guard, m_color, 4.f);
}

//-----------------------------------------------------------------------------------------
void MeleeSwing::RenderBurst() const
{
    const float progress = ClampZeroToOne(m_elapsedSeconds / BURST_SECONDS);
    const float radius = m_reach * Lerp(0.35f, 1.f, progress);
    const unsigned char alpha = static_cast<unsigned char>(200.f * (1.f - progress));
    g_theRenderer->DrawDisc(Disc2(m_origin, radius), m_color.WithAlpha(static_cast<unsigned char>(alpha / 4)), 40);
    g_theRenderer->DrawDiscOutline(Disc2(m_origin, radius), m_color.WithAlpha(alpha), 6.f, 40);
}
