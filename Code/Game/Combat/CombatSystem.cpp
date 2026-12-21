#include "Game/Combat/CombatSystem.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
CombatSystem::CreditScope::CreditScope(CombatSystem& combat, const DamageCredit& credit)
    : m_combat(combat)
    , m_previousCredit(combat.m_credit)
{
    m_combat.m_credit = credit;
}

//-----------------------------------------------------------------------------------------
CombatSystem::CreditScope::~CreditScope()
{
    m_combat.m_credit = m_previousCredit;
}

//-----------------------------------------------------------------------------------------
void CombatSystem::PerformAttack(const WeaponDefinition& weapon, const Vec2& origin,
                                 const Vec2& aimDirection, const AttackModifiers& modifiers,
                                 AttackSource source)
{
    if (weapon.m_attackStyle == AttackStyle::Projectile)
    {
        if (modifiers.ringProjectileCount > 0)
        {
            LaunchProjectileRing(weapon, origin, modifiers, source);
        }
        else
        {
            LaunchProjectileFan(weapon, origin, aimDirection, modifiers, source);
        }
        return;
    }

    m_swings.push_back(MeleeSwing::MakeBlade(origin, aimDirection, weapon.m_reach * modifiers.reachMultiplier,
                                             modifiers.arcRadians.value_or(weapon.m_arcRadians),
                                             weapon.m_damage * modifiers.damageMultiplier,
                                             weapon.m_knockback * modifiers.knockbackMultiplier,
                                             modifiers.color.value_or(weapon.m_color), m_nextSweepSign,
                                             source));
    m_swings.back().CreditTo(m_credit);
    if (modifiers.slowSeconds > 0.f) m_swings.back().AlsoSlow(modifiers.slowFraction, modifiers.slowSeconds);
    m_nextSweepSign = -m_nextSweepSign;
}

//-----------------------------------------------------------------------------------------
void CombatSystem::PerformBurst(const Vec2& origin, float radius, float damage, float knockback,
                                const Rgba8& color, float slowFraction, float slowSeconds)
{
    m_swings.push_back(MeleeSwing::MakeBurst(origin, radius, damage, knockback, color, slowFraction,
                                             slowSeconds, AttackSource::Ability));
    m_swings.back().CreditTo(m_credit);
}

//-----------------------------------------------------------------------------------------
void CombatSystem::CallDownBlast(const DelayedBlast::Shape& shape)
{
    DelayedBlast::Shape credited = shape;
    credited.m_credit = m_credit;
    m_delayedBlasts.emplace_back(credited);
}

//-----------------------------------------------------------------------------------------
void CombatSystem::StartSpin(const SpinAttack::Shape& shape, const Vec2& center,
                             const WeaponDefinition& weapon, const AttackModifiers& modifiers)
{
    SpinAttack::Shape credited = shape;
    credited.m_credit = m_credit;
    m_spin.emplace(credited, center);
    m_spinCredit = m_credit;
    m_spinWeapon = &weapon;
    m_spinModifiers = modifiers;
}

//-----------------------------------------------------------------------------------------
void CombatSystem::StopSpin()
{
    if (m_spin) m_spin->Stop();
}

//-----------------------------------------------------------------------------------------
bool CombatSystem::IsSpinning() const
{
    return m_spin && !m_spin->IsFinished();
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LaunchWave(const TravellingWave::Launch& launch)
{
    TravellingWave::Launch credited = launch;
    credited.m_credit = m_credit;
    m_waves.emplace_back(credited);
}

//-----------------------------------------------------------------------------------------
void CombatSystem::RaiseWards(const WardRing::Shape& shape, const Vec2& center)
{
    WardRing::Shape credited = shape;
    credited.m_credit = m_credit;
    m_wards.emplace(credited, center);
}

//-----------------------------------------------------------------------------------------
void CombatSystem::FollowPlayerTo(const Vec2& center)
{
    if (m_wards) m_wards->FollowTo(center);
    if (m_spin) m_spin->FollowTo(center);
}

//-----------------------------------------------------------------------------------------
bool CombatSystem::AreWardsUp() const
{
    return m_wards && !m_wards->IsFinished();
}

//-----------------------------------------------------------------------------------------
HitTally CombatSystem::TakeHitTally()
{
    const HitTally tally = m_hitTally;
    m_hitTally = HitTally();
    return tally;
}

//-----------------------------------------------------------------------------------------
void CombatSystem::Update(float seconds, MobSwarm& swarm, const WorldMap& world)
{
    for (MeleeSwing& swing : m_swings)
    {
        swing.Update(seconds, swarm, m_impacts, m_hitTally);
    }
    for (Projectile& projectile : m_projectiles)
    {
        projectile.Update(seconds, swarm, m_impacts, m_hitTally, world);
    }
    for (TravellingWave& wave : m_waves)
    {
        wave.Update(seconds, swarm, m_impacts, m_hitTally);
    }
    if (m_wards)
    {
        m_wards->Update(seconds, swarm, m_impacts, m_hitTally);
        if (m_wards->IsFinished()) m_wards.reset();
    }
    UpdateSpin(seconds, swarm);
    LandDelayedBlasts(seconds);
    m_impacts.Update(seconds);

    std::erase_if(m_swings, [](const MeleeSwing& swing) { return swing.IsFinished(); });
    std::erase_if(m_projectiles, [](const Projectile& projectile) { return projectile.IsSpent(); });
    std::erase_if(m_waves, [](const TravellingWave& wave) { return wave.IsFinished(); });
}

//-----------------------------------------------------------------------------------------
void CombatSystem::Render() const
{
    for (const MeleeSwing& swing : m_swings)
    {
        swing.Render();
    }
    for (const Projectile& projectile : m_projectiles)
    {
        projectile.Render();
    }
    for (const TravellingWave& wave : m_waves)
    {
        wave.Render();
    }
    for (const DelayedBlast& blast : m_delayedBlasts)
    {
        blast.Render();
    }
    if (m_wards) m_wards->Render();
    if (m_spin) m_spin->Render();
    m_impacts.Render();
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LaunchProjectileFan(const WeaponDefinition& weapon, const Vec2& origin,
                                       const Vec2& aimDirection,
                                       const AttackModifiers& modifiers, AttackSource source)
{
    const int projectileCount = 1 + modifiers.extraProjectiles;
    const float spreadRadians =
        EXTRA_PROJECTILE_SPREAD_RADIANS * static_cast<float>(projectileCount - 1);

    for (int index = 0; index < projectileCount; ++index)
    {
        const float offsetRadians =
            projectileCount == 1
                ? 0.f
                : -spreadRadians * 0.5f +
                      spreadRadians * static_cast<float>(index) /
                          static_cast<float>(projectileCount - 1);
        LaunchProjectile(weapon, origin, aimDirection.GetRotatedRadians(offsetRadians), modifiers, source);
    }
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LaunchProjectileRing(const WeaponDefinition& weapon, const Vec2& origin,
                                        const AttackModifiers& modifiers, AttackSource source)
{
    const float stepRadians = TWO_PI / static_cast<float>(modifiers.ringProjectileCount);
    for (int index = 0; index < modifiers.ringProjectileCount; ++index)
    {
        const Vec2 direction = Vec2::MakeFromPolarRadians(stepRadians * static_cast<float>(index));
        LaunchProjectile(weapon, origin, direction, modifiers, source);
    }
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LaunchProjectile(const WeaponDefinition& weapon, const Vec2& origin,
                                    const Vec2& direction, const AttackModifiers& modifiers,
                                    AttackSource source)
{
    Projectile::Launch launch;
    launch.m_position = origin;
    launch.m_direction = direction;
    launch.m_speed = weapon.m_projectileSpeed * modifiers.projectileSpeedMultiplier;
    launch.m_range = weapon.m_reach * modifiers.reachMultiplier;
    launch.m_radius = weapon.m_projectileRadius * modifiers.reachMultiplier;
    launch.m_damage = weapon.m_damage * modifiers.damageMultiplier;
    launch.m_knockback = weapon.m_knockback * modifiers.knockbackMultiplier;
    launch.m_pierceCount = weapon.m_projectilePierceCount + modifiers.extraPierce;
    launch.m_bounceCount = modifiers.bounces;
    launch.m_explosionRadius = (weapon.m_explosionRadius + modifiers.extraExplosionRadius) * modifiers.reachMultiplier;
    launch.m_slowFraction = modifiers.slowFraction;
    launch.m_slowSeconds = modifiers.slowSeconds;
    launch.m_color = modifiers.color.value_or(weapon.m_color);
    launch.m_source = source;
    launch.m_credit = m_credit;
    m_projectiles.emplace_back(launch);
}

//-----------------------------------------------------------------------------------------
void CombatSystem::UpdateSpin(float seconds, MobSwarm& swarm)
{
    if (!m_spin) return;
    m_spin->Update(seconds, swarm, m_impacts, m_hitTally);
    while (const std::optional<Vec2> direction = m_spin->TakeVolleyDirection())
    {
        const CreditScope spinCredit(*this, m_spinCredit);
        LaunchProjectile(*m_spinWeapon, m_spin->GetCenter(), *direction, m_spinModifiers, AttackSource::Ability);
    }
    if (m_spin->IsFinished()) m_spin.reset();
}

//-----------------------------------------------------------------------------------------
void CombatSystem::LandDelayedBlasts(float seconds)
{
    for (DelayedBlast& blast : m_delayedBlasts)
    {
        blast.Update(seconds);
        if (!blast.HasLanded()) continue;
        const DelayedBlast::Shape& shape = blast.GetShape();
        m_swings.push_back(MeleeSwing::MakeBurst(shape.m_target, shape.m_radius, shape.m_damage,
                                                 shape.m_knockback, shape.m_color, shape.m_slowFraction,
                                                 shape.m_slowSeconds, AttackSource::Ability));
        m_swings.back().CreditTo(shape.m_credit);
    }
    std::erase_if(m_delayedBlasts, [](const DelayedBlast& blast) { return blast.HasLanded(); });
}
