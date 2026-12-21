#pragma once

#include "Game/Mobs/DamageDealt.hpp"

#include "Engine/Math/Disc2.hpp"
#include "Game/Mobs/MobDefinition.hpp"

// An idle mob stands where it was placed until it notices the player or is hurt; a hunting
// mob comes straight for them.
enum class MobAlertness
{
    Idle,
    Hunting
};

class Mob
{
public:
    // healthScale makes this one tougher than its kind's usual.
    Mob(int id, MobKind kind, const Vec2& position, MobAlertness alertness, float healthScale = 1.f);

    void WalkAlong(const Vec2& direction, float seconds);
    DamageDealt TakeDamage(float damage, const Vec2& knockbackDirection, float knockbackSpeed);
    void MoveBy(const Vec2& offset);
    void StartHunting();
    // Walks at (1 - fraction) of its speed for a while; a stronger slow replaces a weaker one.
    void Slow(float fraction, float seconds);
    // An idle mob only drifts with knockback and lets its hit flash fade.
    void Idle(float seconds);

    int GetId() const;
    MobKind GetKind() const;
    const MobDefinition& GetDefinition() const;
    const Vec2& GetPosition() const;
    Disc2 GetBody() const;
    bool IsDead() const;
    bool IsHunting() const;
    bool IsSlowed() const;

    void Render() const;

private:
    static constexpr float HIT_FLASH_SECONDS = 0.1f;
    static constexpr float KNOCKBACK_DRAG_PER_SECOND = 8.f;

    int m_id = 0;
    MobKind m_kind;
    MobAlertness m_alertness = MobAlertness::Hunting;
    Vec2 m_position;
    Vec2 m_knockbackVelocity;
    float m_health = 0.f;
    float m_hitFlashSeconds = 0.f;
    float m_slowFraction = 0.f;
    float m_slowSeconds = 0.f;
};
