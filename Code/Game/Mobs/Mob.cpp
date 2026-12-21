#include "Game/Mobs/Mob.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"

//-----------------------------------------------------------------------------------------
Mob::Mob(int id, MobKind kind, const Vec2& position, MobAlertness alertness, float healthScale)
    : m_id(id)
    , m_kind(kind)
    , m_alertness(alertness)
    , m_position(position)
    , m_health(MobDefinition::Get(kind).m_maxHealth * healthScale)
{
}

//-----------------------------------------------------------------------------------------
void Mob::WalkAlong(const Vec2& direction, float seconds)
{
    const float slowFactor = IsSlowed() ? 1.f - m_slowFraction : 1.f;
    m_position += direction * (GetDefinition().m_speed * slowFactor * seconds);
    Idle(seconds);
}

//-----------------------------------------------------------------------------------------
void Mob::Idle(float seconds)
{
    m_position += m_knockbackVelocity * seconds;
    m_knockbackVelocity *= Max(0.f, 1.f - KNOCKBACK_DRAG_PER_SECOND * seconds);

    m_hitFlashSeconds = Max(0.f, m_hitFlashSeconds - seconds);
    m_slowSeconds = Max(0.f, m_slowSeconds - seconds);
}

//-----------------------------------------------------------------------------------------
DamageDealt Mob::TakeDamage(float damage, const Vec2& knockbackDirection, float knockbackSpeed)
{
    const float healthBefore = m_health;
    m_health -= damage;
    m_hitFlashSeconds = HIT_FLASH_SECONDS;
    StartHunting();
    const float knockbackTaken = 1.f - GetDefinition().m_knockbackResistance;
    m_knockbackVelocity += knockbackDirection.GetNormalized() * (knockbackSpeed * knockbackTaken);
    return DamageDealt{Clamp(damage, 0.f, Max(0.f, healthBefore)), healthBefore > 0.f && m_health <= 0.f};
}

//-----------------------------------------------------------------------------------------
void Mob::MoveBy(const Vec2& offset)
{
    m_position += offset;
}

//-----------------------------------------------------------------------------------------
void Mob::StartHunting()
{
    m_alertness = MobAlertness::Hunting;
}

//-----------------------------------------------------------------------------------------
void Mob::Slow(float fraction, float seconds)
{
    if (IsSlowed() && fraction < m_slowFraction) return;
    m_slowFraction = fraction;
    m_slowSeconds = Max(m_slowSeconds, seconds);
}

//-----------------------------------------------------------------------------------------
bool Mob::IsSlowed() const
{
    return m_slowSeconds > 0.f;
}

//-----------------------------------------------------------------------------------------
bool Mob::IsHunting() const
{
    return m_alertness == MobAlertness::Hunting;
}

//-----------------------------------------------------------------------------------------
int Mob::GetId() const
{
    return m_id;
}

//-----------------------------------------------------------------------------------------
MobKind Mob::GetKind() const
{
    return m_kind;
}

//-----------------------------------------------------------------------------------------
const MobDefinition& Mob::GetDefinition() const
{
    return MobDefinition::Get(m_kind);
}

//-----------------------------------------------------------------------------------------
const Vec2& Mob::GetPosition() const
{
    return m_position;
}

//-----------------------------------------------------------------------------------------
Disc2 Mob::GetBody() const
{
    return Disc2(m_position, GetDefinition().m_radius);
}

//-----------------------------------------------------------------------------------------
bool Mob::IsDead() const
{
    return m_health <= 0.f;
}

//-----------------------------------------------------------------------------------------
void Mob::Render() const
{
    const MobDefinition& definition = GetDefinition();
    Rgba8 color = definition.m_color;
    if (IsSlowed()) color = Rgba8::Lerp(color, Rgba8::FromHex(0x9FE8FFFF), 0.55f);
    if (m_hitFlashSeconds > 0.f) color = Rgba8::WHITE;
    g_theRenderer->DrawDisc(GetBody(), color, 16);
    g_theRenderer->DrawDiscOutline(GetBody(), definition.m_color.GetShaded(0.5f), 2.f, 16);
}
