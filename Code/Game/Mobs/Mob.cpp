#include "Game/Mobs/Mob.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"

//-----------------------------------------------------------------------------------------
Mob::Mob(int id, MobKind kind, const Vec2& position)
    : m_id(id)
    , m_kind(kind)
    , m_position(position)
    , m_health(MobDefinition::Get(kind).m_maxHealth)
{
}

//-----------------------------------------------------------------------------------------
void Mob::ChaseToward(const Vec2& target, float seconds)
{
    const MobDefinition& definition = GetDefinition();
    const Vec2 towardTarget = (target - m_position).GetNormalized();
    m_position += towardTarget * (definition.m_speed * seconds);

    m_position += m_knockbackVelocity * seconds;
    m_knockbackVelocity *= Max(0.f, 1.f - KNOCKBACK_DRAG_PER_SECOND * seconds);

    m_hitFlashSeconds = Max(0.f, m_hitFlashSeconds - seconds);
}

//-----------------------------------------------------------------------------------------
void Mob::TakeDamage(float damage, const Vec2& knockbackDirection, float knockbackSpeed)
{
    m_health -= damage;
    m_hitFlashSeconds = HIT_FLASH_SECONDS;
    const float knockbackTaken = 1.f - GetDefinition().m_knockbackResistance;
    m_knockbackVelocity += knockbackDirection.GetNormalized() * (knockbackSpeed * knockbackTaken);
}

//-----------------------------------------------------------------------------------------
void Mob::MoveBy(const Vec2& offset)
{
    m_position += offset;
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
    const Rgba8 color = m_hitFlashSeconds > 0.f ? Rgba8::WHITE : definition.m_color;
    g_theRenderer->DrawDisc(GetBody(), color, 16);
    g_theRenderer->DrawDiscOutline(GetBody(), definition.m_color.GetShaded(0.5f), 2.f, 16);
}
