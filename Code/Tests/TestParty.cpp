#include <doctest/doctest.h>

#include <optional>

#include "Game/Input/AutoPilot.hpp"
#include "Game/Input/PlayerCommand.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Run/Run.hpp"
#include "Game/Run/Party.hpp"
#include "Game/Simulation/DeterminismCheck.hpp"
#include "Game/World/NavigationField.hpp"
#include "Game/World/WorldMap.hpp"

//-----------------------------------------------------------------------------------------
static Party MakePairAt(const Vec2& start)
{
    return Party({PlayerSetup{WeaponKind::Greatsword, CombatStyle::LearnByUse},
                  PlayerSetup{WeaponKind::Bow, CombatStyle::LearnByUse}},
                 start);
}

//-----------------------------------------------------------------------------------------
static void KnockDown(Player& player)
{
    player.TakeContactDamage(player.GetMaxHealth() * 10.f);
    REQUIRE(player.IsDead());
}

TEST_CASE("a party is only out when everyone is down")
{
    Party party = MakePairAt(Vec2::ZERO);
    KnockDown(party.GetPlayer(1));
    CHECK_FALSE(party.IsEveryoneDown());
    KnockDown(party.GetPlayer(0));
    CHECK(party.IsEveryoneDown());
}

TEST_CASE("standing next to a downed teammate brings them back up")
{
    Party party = MakePairAt(Vec2::ZERO);
    KnockDown(party.GetPlayer(1));
    party.GetPlayer(0).PlaceAt(party.GetPlayer(1).GetPosition() + Vec2(Party::REVIVE_RADIUS * 0.5f, 0.f));

    std::vector<String> announcements;
    const float step = 1.f / 60.f;
    for (float elapsed = 0.f; elapsed < Party::REVIVE_SECONDS - 0.5f; elapsed += step)
    {
        party.TickRevives(step, announcements);
    }
    CHECK_FALSE(party.GetMember(1).IsStanding());
    CHECK(party.GetMember(1).GetReviveProgress() > 0.5f);

    for (float elapsed = 0.f; elapsed < 1.f; elapsed += step)
    {
        party.TickRevives(step, announcements);
    }
    CHECK(party.GetMember(1).IsStanding());
    CHECK(party.GetPlayer(1).GetHealth() ==
          doctest::Approx(party.GetPlayer(1).GetMaxHealth() * Party::REVIVED_HEALTH_FRACTION));
    CHECK(announcements.size() == 1);
}

TEST_CASE("a revive needs someone standing close")
{
    Party party = MakePairAt(Vec2::ZERO);
    KnockDown(party.GetPlayer(1));
    party.GetPlayer(0).PlaceAt(party.GetPlayer(1).GetPosition() + Vec2(Party::REVIVE_RADIUS * 2.f, 0.f));

    std::vector<String> announcements;
    for (int tick = 0; tick < 600; ++tick)
    {
        party.TickRevives(1.f / 60.f, announcements);
    }
    CHECK_FALSE(party.GetMember(1).IsStanding());
}

TEST_CASE("the party cannot spread further than the screen holds")
{
    Party party = MakePairAt(Vec2::ZERO);
    party.GetPlayer(1).PlaceAt(Vec2(5000.f, 0.f));
    party.KeepTogether();
    for (int seat = 0; seat < party.GetSize(); ++seat)
    {
        CHECK(party.GetPlayer(seat).GetPosition().GetDistanceTo(party.GetCenter()) <=
              Party::MAX_DISTANCE_FROM_CENTER + 0.01f);
    }
}

TEST_CASE("mobs chase whichever player is nearest")
{
    WorldMap world;
    NavigationField field;
    const std::vector<Vec2> players{Vec2(0.f, 0.f), Vec2(400.f, 0.f)};
    field.Rebuild(world, players);
    MobSwarm mobs;
    mobs.Spawn(MobKind::Shambler, Vec2(320.f, 0.f));
    mobs.Spawn(MobKind::Shambler, Vec2(80.f, 0.f));

    for (int tick = 0; tick < 30; ++tick)
    {
        mobs.Update(1.f / 60.f, players, field, world);
    }
    CHECK(mobs.GetMobs()[0].GetPosition().x > 320.f);
    CHECK(mobs.GetMobs()[1].GetPosition().x < 80.f);
}

TEST_CASE("a two-player run played twice is the same world at every checkpoint")
{
    DeterminismCheck::Setup setup;
    setup.m_playerCount = 2;
    setup.m_ticks = 60 * 30;
    setup.m_ticksBetweenCheckpoints = 60;
    const std::vector<DeterminismCheck::Checkpoint> first = DeterminismCheck::Play(setup);
    const std::vector<DeterminismCheck::Checkpoint> second = DeterminismCheck::Play(setup);
    REQUIRE(first.size() == second.size());
    for (size_t index = 0; index < first.size(); ++index)
    {
        INFO("tick " << first[index].m_tick);
        REQUIRE(first[index].m_fingerprint == second[index].m_fingerprint);
    }
}

//-----------------------------------------------------------------------------------------
// Two bots play a run; partway in, seat 0 goes down and lets go of the keys. Reports how long
// the bot in seat 1 takes to get them back up.
static std::optional<float> TimeBotTakesToRevive(GameMode mode, float secondsBeforeFalling)
{
    Run run(mode, {PlayerSetup{WeaponKind::Greatsword, CombatStyle::LearnByUse},
                   PlayerSetup{WeaponKind::Bow, CombatStyle::LearnByUse}},
            1234u);
    AutoPilot fallingBot(0);
    AutoPilot bot(1);
    const float tickSeconds = 1.f / 60.f;
    std::vector<PlayerCommand> commands(2);

    for (float elapsed = 0.f; elapsed < secondsBeforeFalling && !run.IsOver(); elapsed += tickSeconds)
    {
        commands[0] = fallingBot.TakeCommandForTick(run, tickSeconds);
        commands[1] = bot.TakeCommandForTick(run, tickSeconds);
        run.Tick(commands, tickSeconds);
    }
    // A hit can glance off while the player is rolling or just hurt, so keep playing until one lands.
    commands[0] = PlayerCommand();
    for (int tick = 0; tick < 600 && run.GetParty().GetMember(0).IsStanding(); ++tick)
    {
        run.GetPlayer(0).TakeContactDamage(run.GetPlayer(0).GetMaxHealth() * 10.f);
        commands[1] = bot.TakeCommandForTick(run, tickSeconds);
        run.Tick(commands, tickSeconds);
    }
    REQUIRE_FALSE(run.IsOver());
    REQUIRE_FALSE(run.GetParty().GetMember(0).IsStanding());

    for (float waited = 0.f; waited < 30.f && !run.IsOver(); waited += tickSeconds)
    {
        commands[1] = bot.TakeCommandForTick(run, tickSeconds);
        run.Tick(commands, tickSeconds);
        if (run.GetParty().GetMember(0).IsStanding()) return waited;
    }
    return std::nullopt;
}

TEST_CASE("a bot teammate revives a downed player within a few seconds, early and deep into a run")
{
    for (GameMode mode : {GameMode::Survival, GameMode::Expedition})
    {
        for (float secondsBeforeFalling : {5.f, 60.f, 120.f})
        {
            CAPTURE(static_cast<int>(mode));
            CAPTURE(secondsBeforeFalling);
            const std::optional<float> secondsToRevive = TimeBotTakesToRevive(mode, secondsBeforeFalling);
            REQUIRE(secondsToRevive.has_value());
            CHECK(*secondsToRevive < Party::REVIVE_SECONDS + 4.f);
        }
    }
}
