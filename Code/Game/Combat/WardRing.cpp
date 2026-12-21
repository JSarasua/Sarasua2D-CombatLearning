#include "Game/Combat/WardRing.hpp"

#include <algorithm>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Combat/HitTally.hpp"
#include "Game/Combat/ImpactEffects.hpp"
#include "Game/Mobs/MobSwarm.hpp"

//-----------------------------------------------------------------------------------------
WardRing::WardRing(const Shape& shape, const Vec2& center)
    : m_shape(shape)
    , m_center(center)
    , m_secondsLeft(shape.m_seconds)
{
}

//-----------------------------------------------------------------------------------------
void WardRing::FollowTo(const Vec2& center)
{
    m_center = center;
}

//-----------------------------------------------------------------------------------------
void WardRing::Update(float seconds, MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally)
{
    m_secondsLeft -= seconds;
    m_angleRadians = Wrap(m_angleRadians + m_shape.m_radiansPerSecond * seconds, 0.f, TWO_PI);

    for (RecentHit& hit : m_recentHits)
    {
        hit.m_secondsLeft -= seconds;
    }
    std::erase_if(m_recentHits, [](const RecentHit& hit) { return hit.m_secondsLeft <= 0.f; });
    if (IsFinished()) return;

    for (int index = 0; index < m_shape.m_orbCount; ++index)
    {
        const Disc2 orb = GetOrb(index);
        for (Mob& mob : swarm.GetMobs())
        {
            if (mob.IsDead() || WasHitRecently(mob.GetId())) continue;
            if (!orb.Overlaps(mob.GetBody())) continue;

            m_recentHits.push_back(RecentHit{mob.GetId(), REHIT_SECONDS});
            const DamageDealt dealt =
                mob.TakeDamage(m_shape.m_damage, mob.GetPosition() - m_center, m_shape.m_knockback);
            impacts.AddDamageNumber(mob.GetPosition() - Vec2(0.f, mob.GetBody().radius),
                                    m_shape.m_damage, m_shape.m_color);
            tally.CountHit(AttackSource::Wards, m_shape.m_credit, dealt);
        }
    }
}

//-----------------------------------------------------------------------------------------
bool WardRing::IsFinished() const
{
    return m_secondsLeft <= 0.f;
}

//-----------------------------------------------------------------------------------------
void WardRing::Render() const
{
    const float fade = ClampZeroToOne(m_secondsLeft / FADE_SECONDS);
    const unsigned char alpha = static_cast<unsigned char>(255.f * fade);
    g_theRenderer->DrawDiscOutline(Disc2(m_center, m_shape.m_orbitRadius),
                                   m_shape.m_color.WithAlpha(static_cast<unsigned char>(40.f * fade)), 2.f, 40);
    for (int index = 0; index < m_shape.m_orbCount; ++index)
    {
        const Disc2 orb = GetOrb(index);
        g_theRenderer->DrawDisc(Disc2(orb.center, orb.radius + 4.f),
                                m_shape.m_color.WithAlpha(static_cast<unsigned char>(60.f * fade)), 16);
        g_theRenderer->DrawDisc(orb, m_shape.m_color.WithAlpha(alpha), 16);
    }
}

//-----------------------------------------------------------------------------------------
Disc2 WardRing::GetOrb(int index) const
{
    const float spacing = TWO_PI / static_cast<float>(m_shape.m_orbCount);
    const float angle = m_angleRadians + spacing * static_cast<float>(index);
    return Disc2(m_center + Vec2::MakeFromPolarRadians(angle, m_shape.m_orbitRadius), m_shape.m_orbRadius);
}

//-----------------------------------------------------------------------------------------
bool WardRing::WasHitRecently(int mobId) const
{
    return std::any_of(m_recentHits.begin(), m_recentHits.end(),
                       [mobId](const RecentHit& hit) { return hit.m_mobId == mobId; });
}
