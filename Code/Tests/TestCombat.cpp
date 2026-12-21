#include <doctest/doctest.h>

#include <string>

#include "Game/Combat/DelayedBlast.hpp"
#include "Game/Combat/HitTally.hpp"
#include "Game/Combat/ImpactEffects.hpp"
#include "Game/Combat/Projectile.hpp"
#include "Game/Combat/SpinAttack.hpp"
#include "Game/Combat/TravellingWave.hpp"
#include "Game/Combat/WardRing.hpp"
#include "Game/Input/PlayerCommand.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/PlayData/JsonWriter.hpp"
#include "Game/PlayData/PlayReport.hpp"
#include "Game/Player/ArcaneShield.hpp"
#include "Game/Player/Player.hpp"
#include "Game/Player/RotationResources.hpp"
#include "Game/Run/Run.hpp"
#include "Game/Run/RunStats.hpp"
#include "Game/World/WorldMap.hpp"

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

TEST_CASE("a bouncing shot turns to the nearest enemy it has not hit, harder each time")
{
    MobSwarm mobs;
    mobs.Spawn(MobKind::Shambler, Vec2(60.f, 0.f), MobAlertness::Idle);
    mobs.Spawn(MobKind::Shambler, Vec2(60.f, 200.f), MobAlertness::Idle);
    mobs.Spawn(MobKind::Shambler, Vec2(260.f, 200.f), MobAlertness::Idle);
    ImpactEffects impacts;
    HitTally tally;
    const WorldMap world;

    Projectile::Launch launch;
    launch.m_direction = Vec2(1.f, 0.f);
    launch.m_speed = 600.f;
    launch.m_range = 400.f;
    launch.m_radius = 6.f;
    launch.m_damage = 1.f;
    launch.m_bounceCount = 5;
    Projectile arrow(launch);
    for (int frame = 0; frame < 240 && !arrow.IsSpent(); ++frame)
    {
        arrow.Update(1.f / 60.f, mobs, impacts, tally, world);
    }

    CHECK(tally.GetHits(AttackSource::BasicAttack) == 3);
}

TEST_CASE("a blade spin strikes each mob in reach again and again until it is stopped")
{
    MobSwarm mobs;
    mobs.Spawn(MobKind::Brute, Vec2(50.f, 0.f), MobAlertness::Idle);
    ImpactEffects impacts;
    HitTally tally;

    SpinAttack::Shape shape;
    shape.m_radius = 100.f;
    shape.m_damage = 1.f;
    shape.m_seconds = 3.f;
    SpinAttack spin(shape, Vec2::ZERO);
    for (int frame = 0; frame < 60; ++frame)
    {
        spin.Update(1.f / 60.f, mobs, impacts, tally);
    }
    CHECK(tally.GetHits(AttackSource::Ability) >= 3);

    spin.Stop();
    CHECK(spin.IsFinished());
}

TEST_CASE("a ranged spin hands out one shot direction per volley")
{
    MobSwarm mobs;
    ImpactEffects impacts;
    HitTally tally;
    SpinAttack::Shape shape;
    shape.m_isRanged = true;
    shape.m_seconds = 3.f;
    SpinAttack spin(shape, Vec2::ZERO);

    spin.Update(SpinAttack::VOLLEY_SECONDS * 3.5f, mobs, impacts, tally);
    int shots = 0;
    while (spin.TakeVolleyDirection())
    {
        ++shots;
    }
    CHECK(shots == 4);
}

TEST_CASE("a delayed blast lands only once its wait is over")
{
    DelayedBlast::Shape shape;
    shape.m_delaySeconds = 0.5f;
    DelayedBlast blast(shape);
    blast.Update(0.3f);
    CHECK_FALSE(blast.HasLanded());
    blast.Update(0.3f);
    CHECK(blast.HasLanded());
}

TEST_CASE("landed attacks build Momentum up to the cap, and a finisher spends all of it")
{
    RotationResources rotation;
    for (int hit = 0; hit < RotationResources::MAX_MOMENTUM + 3; ++hit)
    {
        rotation.OnBasicAttackLanded();
    }
    CHECK(rotation.GetMomentum() == RotationResources::MAX_MOMENTUM);
    CHECK(rotation.SpendAllMomentum() == RotationResources::MAX_MOMENTUM);
    CHECK(rotation.GetMomentum() == 0);
}

TEST_CASE("Fury makes attacks hit harder and faster until it runs out")
{
    RotationResources rotation;
    CHECK(rotation.GetDamageMultiplier() == 1.f);
    rotation.StartFury(2.f);
    CHECK(rotation.GetDamageMultiplier() > 1.f);
    CHECK(rotation.GetAttackCooldownMultiplier() < 1.f);
    rotation.Tick(2.5f);
    CHECK_FALSE(rotation.IsFurious());
}

TEST_CASE("an Opportunity opens now and then from landed attacks and closes after a while")
{
    RotationResources rotation;
    int attacksUntilOpportunity = 0;
    while (!rotation.HasOpportunity() && attacksUntilOpportunity < 200)
    {
        rotation.OnBasicAttackLanded();
        ++attacksUntilOpportunity;
    }
    CHECK(rotation.HasOpportunity());
    rotation.Tick(RotationResources::OPPORTUNITY_SECONDS + 0.1f);
    CHECK_FALSE(rotation.HasOpportunity());
}

TEST_CASE("a rotation player starts with the whole kit on its buttons")
{
    Player player(WeaponKind::Bow, Vec2::ZERO, CombatStyle::Rotation);
    const AbilityLoadout& loadout = player.GetLoadout();
    CHECK(loadout.GetEquipped(AbilitySlot::SecondaryAttack) == SkillId::PowerStrike);
    CHECK(loadout.GetEquipped(AbilitySlot::Q) == SkillId::Finisher);
    CHECK(loadout.GetEquipped(AbilitySlot::E) == SkillId::Opportunity);
    CHECK(loadout.GetEquipped(AbilitySlot::R) == SkillId::BattleFury);

    CHECK_FALSE(player.GetSlottedAbilities().IsUsable(SkillId::Finisher, player.GetRotation()));
    CHECK_FALSE(player.GetSlottedAbilities().IsUsable(SkillId::Opportunity, player.GetRotation()));
    CHECK(player.GetSlottedAbilities().IsUsable(SkillId::PowerStrike, player.GetRotation()));
}

TEST_CASE("the JSON writer separates values with commas and escapes text")
{
    JsonWriter json;
    json.BeginObject();
    json.Write("name", "say \"hi\"");
    json.Write("count", 3);
    json.Write("ok", true);
    json.BeginArray("list");
    json.BeginObject();
    json.Write("seconds", 1.5f);
    json.EndObject();
    json.BeginObject();
    json.EndObject();
    json.EndArray();
    json.EndObject();
    CHECK(json.GetText() == String("{\"name\":\"say \\\"hi\\\"\",\"count\":3,\"ok\":true,\"list\":[{\"seconds\":1.50},{}]}"));
}

TEST_CASE("run stats take a snapshot every so often and remember who hit last")
{
    RunStats stats;
    for (int tick = 0; tick < 70 * 60; ++tick)
    {
        stats.Tick(1.f / 60.f, static_cast<float>(tick) / 60.f, WeaponKind::Bow, tick / 60, 100.f, 2);
    }
    CHECK(stats.GetSnapshots().size() == 2);
    CHECK(stats.GetSecondsHeld(WeaponKind::Bow) == doctest::Approx(70.f).epsilon(0.01));

    stats.NoteDamageTaken(MobKind::Runner, 5.f);
    stats.NoteDamageTaken(MobKind::Brute, 20.f);
    CHECK(stats.GetLastAttacker() == MobKind::Brute);
    CHECK(stats.GetDamageTakenFrom(MobKind::Brute) == 20.f);
}

//-----------------------------------------------------------------------------------------
static void HoldAttackFor(Run& run, float seconds, bool isHeld)
{
    PlayerCommand command;
    command.aimWorldPosition = run.GetPlayer(0).GetPosition() + Vec2(100.f, 0.f);
    ButtonState& attack = command.slotButtons[static_cast<int>(AbilitySlot::PrimaryAttack)];
    attack.isDown = isHeld;
    attack.wasPressed = isHeld;
    for (float elapsed = 0.f; elapsed < seconds; elapsed += 1.f / 60.f)
    {
        run.Tick(command, 1.f / 60.f);
        attack.wasPressed = false;
    }
}

TEST_CASE("holding attack spins a Whirling Greatsword until it is let go, and a plain one never spins")
{
    Run plain(GameMode::Survival, CombatStyle::LearnByUse, WeaponKind::Greatsword, 1u);
    HoldAttackFor(plain, 1.f, true);
    CHECK_FALSE(plain.GetPlayer(0).IsSpinning());

    Run whirling(GameMode::Survival, CombatStyle::LearnByUse, WeaponKind::Greatsword, 1u);
    whirling.GetPlayer(0).TakeUpgrade(WeaponUpgradeId::WhirlingGreatsword);
    HoldAttackFor(whirling, 1.f, true);
    CHECK(whirling.GetPlayer(0).IsSpinning());
    HoldAttackFor(whirling, 0.1f, false);
    CHECK_FALSE(whirling.GetPlayer(0).IsSpinning());
}

TEST_CASE("a spin held past its limit stops on its own")
{
    Run run(GameMode::Survival, CombatStyle::LearnByUse, WeaponKind::Greatsword, 1u);
    run.GetPlayer(0).TakeUpgrade(WeaponUpgradeId::WhirlingGreatsword);
    HoldAttackFor(run, 1.f, true);
    REQUIRE(run.GetPlayer(0).IsSpinning());
    HoldAttackFor(run, 3.f, true);
    CHECK_FALSE(run.GetPlayer(0).IsSpinning());
}

TEST_CASE("a play report names the run's choices and how it ended")
{
    Run run(GameMode::Survival, CombatStyle::Rotation, WeaponKind::Bow, 1u);
    PlayerCommand idle;
    for (int tick = 0; tick < 120; ++tick)
    {
        run.Tick(idle, 1.f / 60.f);
    }

    const String report = PlayReport::Build(run, RunOutcome::LeftRun, 0);
    const std::string text = report.c_str();
    CHECK(text.front() == '{');
    CHECK(text.back() == '}');
    CHECK(text.find("\"combatStyle\":\"Rotation\"") != std::string::npos);
    CHECK(text.find("\"startingWeapon\":\"Bow\"") != std::string::npos);
    CHECK(text.find("\"outcome\":\"left run\"") != std::string::npos);
    CHECK(text.find("\"name\":\"Power Strike\"") != std::string::npos);
    CHECK(text.find("\"weaponUpgrade\":\"none\"") != std::string::npos);
}
