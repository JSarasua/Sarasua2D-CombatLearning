#include "Game/Combat/SpinAttack.hpp"

#include <algorithm>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/Disc2.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Combat/HitTally.hpp"
#include "Game/Combat/ImpactEffects.hpp"
#include "Game/Mobs/MobSwarm.hpp"

//-----------------------------------------------------------------------------------------
SpinAttack::SpinAttack(const Shape& shape, const Vec2& center)
    : m_shape(shape)
    , m_center(center)
    , m_secondsLeft(shape.m_seconds)
{
}

//-----------------------------------------------------------------------------------------
void SpinAttack::FollowTo(const Vec2& center)
{
    m_center = center;
}

//-----------------------------------------------------------------------------------------
void SpinAttack::Stop()
{
    m_secondsLeft = 0.f;
}

//-----------------------------------------------------------------------------------------
void SpinAttack::Update(float seconds, MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally)
{
    m_secondsLeft -= seconds;
    for (RecentHit& hit : m_recentHits)
    {
        hit.m_secondsLeft -= seconds;
    }
    std::erase_if(m_recentHits, [](const RecentHit& hit) { return hit.m_secondsLeft <= 0.f; });
    if (IsFinished()) return;

    if (m_shape.m_isRanged)
    {
        m_angleRadians = Wrap(m_angleRadians + VOLLEY_RADIANS_PER_SECOND * seconds, 0.f, TWO_PI);
        m_secondsUntilVolley -= seconds;
        while (m_secondsUntilVolley <= 0.f)
        {
            m_secondsUntilVolley += VOLLEY_SECONDS;
            ++m_volleysDue;
        }
        return;
    }

    m_angleRadians = Wrap(m_angleRadians + RADIANS_PER_SECOND * seconds, 0.f, TWO_PI);
    StrikeMobsInReach(swarm, impacts, tally);
}

//-----------------------------------------------------------------------------------------
std::optional<Vec2> SpinAttack::TakeVolleyDirection()
{
    if (m_volleysDue <= 0) return std::nullopt;
    --m_volleysDue;
    const float spacing = VOLLEY_RADIANS_PER_SECOND * VOLLEY_SECONDS;
    return Vec2::MakeFromPolarRadians(m_angleRadians - spacing * static_cast<float>(m_volleysDue));
}

//-----------------------------------------------------------------------------------------
bool SpinAttack::IsFinished() const
{
    return m_secondsLeft <= 0.f;
}

//-----------------------------------------------------------------------------------------
const Vec2& SpinAttack::GetCenter() const
{
    return m_center;
}

//-----------------------------------------------------------------------------------------
void SpinAttack::Render() const
{
    if (m_shape.m_isRanged)
    {
        g_theRenderer->DrawDiscOutline(Disc2(m_center, 30.f), m_shape.m_color.WithAlpha(160), 3.f, 24);
        return;
    }

    const Disc2 reach(m_center, m_shape.m_radius);
    g_theRenderer->DrawDisc(reach, m_shape.m_color.WithAlpha(28), 40);
    g_theRenderer->DrawDiscOutline(reach, m_shape.m_color.WithAlpha(110), 3.f, 40);

    // Two blades opposite each other, each with a short fading smear behind it.
    constexpr int SMEAR_STEPS = 5;
    for (int blade = 0; blade < 2; ++blade)
    {
        const float bladeRadians = m_angleRadians + PI * static_cast<float>(blade);
        for (int step = SMEAR_STEPS; step >= 0; --step)
        {
            const float radians = bladeRadians - 0.12f * static_cast<float>(step);
            const Vec2 direction = Vec2::MakeFromPolarRadians(radians);
            const float strength = 1.f - static_cast<float>(step) / (SMEAR_STEPS + 1);
            const unsigned char alpha = static_cast<unsigned char>(230.f * strength * strength);
            g_theRenderer->DrawLine(m_center + direction * (m_shape.m_radius * 0.3f),
                                    m_center + direction * m_shape.m_radius,
                                    m_shape.m_color.WithAlpha(alpha), step == 0 ? 6.f : 4.f);
        }
    }
}

//-----------------------------------------------------------------------------------------
void SpinAttack::StrikeMobsInReach(MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally)
{
    for (Mob& mob : swarm.GetMobs())
    {
        if (mob.IsDead() || WasHitRecently(mob.GetId())) continue;
        const Vec2 away = mob.GetPosition() - m_center;
        if (away.GetLength() > m_shape.m_radius + mob.GetBody().radius) continue;

        m_recentHits.push_back(RecentHit{mob.GetId(), REHIT_SECONDS});
        const DamageDealt dealt = mob.TakeDamage(m_shape.m_damage, away, m_shape.m_knockback);
        impacts.AddDamageNumber(mob.GetPosition() - Vec2(0.f, mob.GetBody().radius), m_shape.m_damage,
                                m_shape.m_color);
        tally.CountHit(AttackSource::Ability, m_shape.m_credit, dealt);
    }
}

//-----------------------------------------------------------------------------------------
bool SpinAttack::WasHitRecently(int mobId) const
{
    return std::any_of(m_recentHits.begin(), m_recentHits.end(),
                       [mobId](const RecentHit& hit) { return hit.m_mobId == mobId; });
}
