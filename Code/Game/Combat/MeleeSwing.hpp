#pragma once

#include <vector>

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Vec2.hpp"
#include "Game/Combat/AttackSource.hpp"
#include "Game/Combat/DamageCredit.hpp"

class HitTally;
class ImpactEffects;
class MobSwarm;

//-----------------------------------------------------------------------------------------
// One melee strike.
//
// A blade sweeps across its arc over a short time, hitting each mob as the edge reaches it,
// and leaves a fading trail behind the edge; a full-circle arc is a spin. Narrow arcs are
// quick flicks, wide ones take a little longer. A burst is a ring that goes off all at once.
//-----------------------------------------------------------------------------------------
class MeleeSwing
{
public:
    // sweepSign +1 sweeps counter-clockwise, -1 clockwise; alternating them reads as
    // swinging back and forth.
    static MeleeSwing MakeBlade(const Vec2& origin, const Vec2& aimDirection, float reach, float arcRadians,
                                float damage, float knockback, const Rgba8& color, float sweepSign,
                                AttackSource source);
    // A burst also slows what it hits by slowFraction for slowSeconds; 1 stops it dead.
    static MeleeSwing MakeBurst(const Vec2& origin, float radius, float damage, float knockback,
                                const Rgba8& color, float slowFraction, float slowSeconds,
                                AttackSource source);

    void CreditTo(const DamageCredit& credit);
    void AlsoSlow(float fraction, float seconds);
    void Update(float seconds, MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally);
    bool IsFinished() const;
    void Render() const;

private:
    enum class Shape
    {
        Blade,
        Burst
    };

    MeleeSwing(Shape shape, const Vec2& origin, float aimRadians, float reach, float arcRadians,
               float damage, float knockback, const Rgba8& color, float sweepSign, AttackSource source);

    float GetSweptRadians() const;
    float GetBladeRadians() const;
    bool HasFinishedSweeping() const;
    float GetFade() const;
    void HitMobsTheEdgeHasReached(MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally);
    void HitEverythingInRange(MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally);
    void Hit(class Mob& mob, ImpactEffects& impacts, HitTally& tally);
    void RenderBladeTrail() const;
    void RenderBlade() const;
    void RenderThrust() const;
    // A swing this narrow is drawn as a straight stab.
    bool IsThrust() const;
    void RenderBurst() const;

    static constexpr float SWEEP_RADIANS_PER_SECOND = 16.f;
    static constexpr float MIN_SWEEP_SECONDS = 0.05f;
    static constexpr float MAX_SWEEP_SECONDS = 0.28f;
    static constexpr float FADE_SECONDS = 0.14f;
    static constexpr float BURST_SECONDS = 0.18f;
    static constexpr float BLADE_INNER_FRACTION = 0.28f;
    static constexpr float THRUST_MAX_ARC_RADIANS = 0.45f;

    Shape m_shape = Shape::Blade;
    Vec2 m_origin;
    float m_aimRadians = 0.f;
    float m_reach = 0.f;
    float m_arcRadians = 0.f;
    float m_damage = 0.f;
    float m_knockback = 0.f;
    Rgba8 m_color;
    float m_sweepSign = 1.f;
    AttackSource m_source = AttackSource::BasicAttack;
    DamageCredit m_credit;
    float m_slowFraction = 0.f;
    float m_slowSeconds = 0.f;
    float m_sweepSeconds = 0.f;
    float m_elapsedSeconds = 0.f;
    std::vector<int> m_hitMobIds;
};
