#include "Game/Combat/TravellingWave.hpp"

#include <algorithm>
#include <cmath>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Combat/HitTally.hpp"
#include "Game/Combat/ImpactEffects.hpp"
#include "Game/Mobs/MobSwarm.hpp"

//-----------------------------------------------------------------------------------------
TravellingWave::TravellingWave(const Launch& launch)
    : m_launch(launch)
{
    m_launch.m_direction = launch.m_direction.GetNormalized();
}

//-----------------------------------------------------------------------------------------
void TravellingWave::Update(float seconds, MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally)
{
    const float travelledBefore = GetTravelled();
    m_elapsedSeconds += seconds;
    const float travelledNow = GetTravelled();
    if (travelledNow <= travelledBefore) return;

    const Vec2 across = m_launch.m_direction.GetRotatedQuarterTurn();
    for (Mob& mob : swarm.GetMobs())
    {
        if (mob.IsDead() || HasAlreadyHit(mob.GetId())) continue;

        const Vec2 toMob = mob.GetPosition() - m_launch.m_origin;
        const float along = toMob.Dot(m_launch.m_direction);
        const float sideways = std::abs(toMob.Dot(across));
        const float mobRadius = mob.GetBody().radius;
        const bool isFrontPassing = along + mobRadius >= travelledBefore && along - mobRadius <= travelledNow;
        if (!isFrontPassing || sideways > GetWidthAt(along) * 0.5f + mobRadius) continue;

        m_hitMobIds.push_back(mob.GetId());
        const DamageDealt dealt = mob.TakeDamage(m_launch.m_damage, m_launch.m_direction, m_launch.m_knockback);
        impacts.AddDamageNumber(mob.GetPosition() - Vec2(0.f, mobRadius), m_launch.m_damage,
                                m_launch.m_color);
        tally.CountHit(AttackSource::Wave, m_launch.m_credit, dealt);
    }

    if (!m_hasReportedCrowd && static_cast<int>(m_hitMobIds.size()) >= HitTally::CROWD_SIZE)
    {
        m_hasReportedCrowd = true;
        tally.CountCrowdedWave();
    }
}

//-----------------------------------------------------------------------------------------
bool TravellingWave::IsFinished() const
{
    return m_elapsedSeconds >= m_launch.m_range / m_launch.m_speed + FADE_SECONDS;
}

//-----------------------------------------------------------------------------------------
void TravellingWave::Render() const
{
    const float travelled = GetTravelled();
    const float fadeStart = m_launch.m_range / m_launch.m_speed;
    const float fade = ClampZeroToOne(1.f - (m_elapsedSeconds - fadeStart) / FADE_SECONDS);
    const Vec2 across = m_launch.m_direction.GetRotatedQuarterTurn();

    // A bright front with a few fading echoes behind it.
    constexpr int ECHOES = 4;
    for (int echo = ECHOES - 1; echo >= 0; --echo)
    {
        const float distance = Max(0.f, travelled - static_cast<float>(echo) * THICKNESS * 1.6f);
        const Vec2 center = m_launch.m_origin + m_launch.m_direction * distance;
        const Vec2 halfWidth = across * (GetWidthAt(distance) * 0.5f);
        const float strength = fade * (1.f - static_cast<float>(echo) / ECHOES);
        const unsigned char alpha = static_cast<unsigned char>(220.f * strength);
        g_theRenderer->DrawLine(center - halfWidth, center + halfWidth, m_launch.m_color.WithAlpha(alpha),
                                echo == 0 ? THICKNESS : THICKNESS * 0.6f);
    }
}

//-----------------------------------------------------------------------------------------
float TravellingWave::GetTravelled() const
{
    return Min(m_launch.m_range, m_launch.m_speed * m_elapsedSeconds);
}

//-----------------------------------------------------------------------------------------
float TravellingWave::GetWidthAt(float travelled) const
{
    return Lerp(m_launch.m_startWidth, m_launch.m_endWidth, ClampZeroToOne(travelled / m_launch.m_range));
}

//-----------------------------------------------------------------------------------------
bool TravellingWave::HasAlreadyHit(int mobId) const
{
    return std::find(m_hitMobIds.begin(), m_hitMobIds.end(), mobId) != m_hitMobIds.end();
}
