#include <doctest/doctest.h>

#include "Game/Combat/HitTally.hpp"
#include "Game/Combat/ImpactEffects.hpp"
#include "Game/Combat/TravellingWave.hpp"
#include "Game/Combat/WardRing.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Player/ArcaneShield.hpp"

//-----------------------------------------------------------------------------------------
static TravellingWave::Launch MakeWaveToTheRight()
{
    TravellingWave::Launch launch;
    launch.m_direction = Vec2(1.f, 0.f);
    launch.m_startWidth = 60.f;
    launch.m_endWidth = 200.f;
    launch.m_speed = 800.f;
    launch.m_range = 600.f;
    launch.m_damage = 5.f;
    return launch;
}

//-----------------------------------------------------------------------------------------
static void RollToTheEnd(TravellingWave& wave, MobSwarm& mobs, ImpactEffects& impacts, HitTally& tally)
{
    while (!wave.IsFinished())
    {
        wave.Update(1.f / 60.f, mobs, impacts, tally);
    }
}

TEST_CASE("a wave hits each mob in its path once, and misses mobs beside it")
{
    MobSwarm mobs;
    mobs.Spawn(MobKind::Shambler, Vec2(100.f, 0.f));
    mobs.Spawn(MobKind::Shambler, Vec2(500.f, 80.f));
    mobs.Spawn(MobKind::Shambler, Vec2(100.f, 150.f));
    mobs.Spawn(MobKind::Shambler, Vec2(-200.f, 0.f));
    ImpactEffects impacts;
    HitTally tally;

    TravellingWave wave(MakeWaveToTheRight());
    RollToTheEnd(wave, mobs, impacts, tally);

    CHECK(tally.GetHits(AttackSource::Wave) == 2);
    CHECK(tally.GetCrowdedWaves() == 0);
}

TEST_CASE("a wave through a crowd is counted as a crowded wave")
{
    MobSwarm mobs;
    for (int index = 0; index < HitTally::CROWD_SIZE; ++index)
    {
        mobs.Spawn(MobKind::Shambler, Vec2(100.f + 80.f * static_cast<float>(index), 0.f));
    }
    ImpactEffects impacts;
    HitTally tally;

    TravellingWave wave(MakeWaveToTheRight());
    RollToTheEnd(wave, mobs, impacts, tally);

    CHECK(tally.GetCrowdedWaves() == 1);
}

TEST_CASE("wards strike a mob they touch, then wait before striking it again")
{
    MobSwarm mobs;
    mobs.Spawn(MobKind::Shambler, Vec2(80.f, 0.f), MobAlertness::Idle);
    ImpactEffects impacts;
    HitTally tally;

    WardRing::Shape shape;
    shape.m_orbCount = 4;
    shape.m_orbitRadius = 80.f;
    shape.m_orbRadius = 12.f;
    shape.m_radiansPerSecond = 3.f;
    shape.m_damage = 1.f;
    shape.m_seconds = 2.f;
    WardRing wards(shape, Vec2::ZERO);

    wards.Update(1.f / 60.f, mobs, impacts, tally);
    CHECK(tally.GetHits(AttackSource::Wards) == 1);
    wards.Update(0.1f, mobs, impacts, tally);
    CHECK(tally.GetHits(AttackSource::Wards) == 1);

    for (int frame = 0; frame < 120; ++frame)
    {
        wards.Update(1.f / 60.f, mobs, impacts, tally);
    }
    CHECK(tally.GetHits(AttackSource::Wards) > 1);
    CHECK(wards.IsFinished());
}

TEST_CASE("a shield soaks up damage until it is spent")
{
    ArcaneShield shield;
    CHECK(shield.Absorb(10.f) == 0.f);

    shield.Raise(30.f, 5.f);
    CHECK(shield.Absorb(20.f) == 20.f);
    CHECK(shield.Absorb(20.f) == 10.f);
    CHECK_FALSE(shield.IsUp());
}

TEST_CASE("a shield fades when its time runs out")
{
    ArcaneShield shield;
    shield.Raise(30.f, 1.f);
    shield.Tick(1.5f);
    CHECK_FALSE(shield.IsUp());
    CHECK(shield.Absorb(10.f) == 0.f);
}

TEST_CASE("a slowed mob walks slower until the slow wears off")
{
    Mob mob(0, MobKind::Shambler, Vec2::ZERO, MobAlertness::Hunting);
    const float speed = mob.GetDefinition().m_speed;

    mob.Slow(0.5f, 1.f);
    mob.WalkAlong(Vec2(1.f, 0.f), 0.5f);
    CHECK(mob.GetPosition().x == doctest::Approx(speed * 0.25f));

    mob.Idle(1.f);
    CHECK_FALSE(mob.IsSlowed());
}
