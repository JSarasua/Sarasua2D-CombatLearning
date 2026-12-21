#pragma once

#include <optional>
#include <vector>

#include "Engine/Math/Vec2.hpp"
#include "Game/Combat/AttackModifiers.hpp"
#include "Game/Combat/AttackSource.hpp"
#include "Game/Combat/DelayedBlast.hpp"
#include "Game/Combat/HitTally.hpp"
#include "Game/Combat/ImpactEffects.hpp"
#include "Game/Combat/MeleeSwing.hpp"
#include "Game/Combat/Projectile.hpp"
#include "Game/Combat/SpinAttack.hpp"
#include "Game/Combat/TravellingWave.hpp"
#include "Game/Combat/WardRing.hpp"

struct WeaponDefinition;
class MobSwarm;
class WorldMap;

//-----------------------------------------------------------------------------------------
// Owns every attack in flight and resolves what they hit.
//-----------------------------------------------------------------------------------------
class CombatSystem
{
public:
    // While one is alive, every attack the combat system starts is credited to it; the credit
    // before it comes back when it goes.
    class CreditScope
    {
    public:
        CreditScope(CombatSystem& combat, const DamageCredit& credit);
        ~CreditScope();
        CreditScope(const CreditScope&) = delete;
        CreditScope& operator=(const CreditScope&) = delete;

    private:
        CombatSystem& m_combat;
        DamageCredit m_previousCredit;
    };

    void PerformAttack(const WeaponDefinition& weapon, const Vec2& origin,
                       const Vec2& aimDirection, const AttackModifiers& modifiers,
                       AttackSource source);

    // A hit in every direction that belongs to no weapon. It can also slow what it hits.
    void PerformBurst(const Vec2& origin, float radius, float damage, float knockback,
                      const Rgba8& color, float slowFraction = 0.f, float slowSeconds = 0.f);
    void CallDownBlast(const DelayedBlast::Shape& shape);

    // A spin follows wherever FollowPlayerTo puts it until StopSpin or its time runs out. A
    // ranged spin fires the held weapon's shots, with these modifiers, in a spiral.
    void StartSpin(const SpinAttack::Shape& shape, const Vec2& center, const WeaponDefinition& weapon,
                   const AttackModifiers& modifiers);
    void StopSpin();
    bool IsSpinning() const;

    void LaunchWave(const TravellingWave::Launch& launch);

    // Replaces any wards already up. They follow wherever MoveWardsTo puts them.
    void RaiseWards(const WardRing::Shape& shape, const Vec2& center);
    // Wards and spins move with the player.
    void FollowPlayerTo(const Vec2& center);
    bool AreWardsUp() const;

    // What the player's attacks have hit since the last call.
    HitTally TakeHitTally();

    void Update(float seconds, MobSwarm& swarm, const WorldMap& world);
    void Render() const;

private:
    void UpdateSpin(float seconds, MobSwarm& swarm);
    void LandDelayedBlasts(float seconds);
    void LaunchProjectileFan(const WeaponDefinition& weapon, const Vec2& origin,
                             const Vec2& aimDirection, const AttackModifiers& modifiers,
                             AttackSource source);
    void LaunchProjectileRing(const WeaponDefinition& weapon, const Vec2& origin,
                              const AttackModifiers& modifiers, AttackSource source);
    void LaunchProjectile(const WeaponDefinition& weapon, const Vec2& origin,
                          const Vec2& direction, const AttackModifiers& modifiers,
                          AttackSource source);

    static constexpr float EXTRA_PROJECTILE_SPREAD_RADIANS = 0.18f;

    std::vector<MeleeSwing> m_swings;
    float m_nextSweepSign = 1.f;
    std::vector<Projectile> m_projectiles;
    std::vector<TravellingWave> m_waves;
    std::optional<WardRing> m_wards;
    std::vector<DelayedBlast> m_delayedBlasts;
    std::optional<SpinAttack> m_spin;
    const WeaponDefinition* m_spinWeapon = nullptr;
    AttackModifiers m_spinModifiers;
    DamageCredit m_credit;
    DamageCredit m_spinCredit;
    HitTally m_hitTally;
    ImpactEffects m_impacts;
};
