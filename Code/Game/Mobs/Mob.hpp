#pragma once

#include "Engine/Math/Disc2.hpp"
#include "Game/Mobs/MobDefinition.hpp"

class Mob
{
public:
    Mob(int id, MobKind kind, const Vec2& position);

    void WalkAlong(const Vec2& direction, float seconds);
    void TakeDamage(float damage, const Vec2& knockbackDirection, float knockbackSpeed);
    void MoveBy(const Vec2& offset);

    int GetId() const;
    MobKind GetKind() const;
    const MobDefinition& GetDefinition() const;
    const Vec2& GetPosition() const;
    Disc2 GetBody() const;
    bool IsDead() const;

    void Render() const;

private:
    static constexpr float HIT_FLASH_SECONDS = 0.1f;
    static constexpr float KNOCKBACK_DRAG_PER_SECOND = 8.f;

    int m_id = 0;
    MobKind m_kind;
    Vec2 m_position;
    Vec2 m_knockbackVelocity;
    float m_health = 0.f;
    float m_hitFlashSeconds = 0.f;
};
