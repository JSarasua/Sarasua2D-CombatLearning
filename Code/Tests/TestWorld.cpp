#include <doctest/doctest.h>

#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Game/Run/ExpeditionMap.hpp"
#include "Game/Run/SwarmEvent.hpp"
#include "Game/World/NavigationField.hpp"
#include "Game/Mobs/MobSwarm.hpp"
#include "Game/Player/Player.hpp"
#include "Game/World/WorldInteractions.hpp"
#include "Game/World/WorldMap.hpp"

TEST_CASE("a disc is pushed out of a tree and a wall")
{
    WorldMap world;
    world.AddObstacle(Obstacle::MakeRound(ObstacleKind::Tree, Disc2(Vec2(0.f, 0.f), 20.f)));
    world.AddObstacle(Obstacle::MakeBox(ObstacleKind::Wall, Rect(100.f, -50.f, 40.f, 100.f)));

    Disc2 nearTree(Vec2(25.f, 0.f), 10.f);
    CHECK(world.PushOut(nearTree));
    CHECK(world.IsWalkable(nearTree));

    Disc2 inWall(Vec2(105.f, 0.f), 10.f);
    CHECK(world.PushOut(inWall));
    CHECK(world.IsWalkable(inWall));
}

TEST_CASE("water stops walkers but not shots")
{
    WorldMap world;
    world.AddObstacle(Obstacle::MakeRound(ObstacleKind::Water, Disc2(Vec2::ZERO, 40.f)));
    CHECK_FALSE(world.IsWalkable(Disc2(Vec2::ZERO, 5.f)));
    CHECK_FALSE(world.BlocksShot(Disc2(Vec2::ZERO, 5.f)));
}

TEST_CASE("a removed obstacle stops blocking")
{
    WorldMap world;
    const int door = world.AddObstacle(Obstacle::MakeBox(ObstacleKind::LockedDoor, Rect(0.f, 0.f, 40.f, 80.f)));
    CHECK(world.FindNearestInteractable(Vec2(-20.f, 40.f), 30.f) == door);
    world.RemoveObstacle(door);
    CHECK(world.IsWalkable(Disc2(Vec2(20.f, 40.f), 10.f)));
    CHECK(world.FindNearestInteractable(Vec2(-20.f, 40.f), 30.f) == 0);
}

TEST_CASE("the navigation field leads around a wall, not into it")
{
    WorldMap world;
    world.AddObstacle(Obstacle::MakeBox(ObstacleKind::Wall, Rect(-20.f, -300.f, 40.f, 500.f)));
    NavigationField field;
    field.Rebuild(world, Vec2(200.f, 0.f));

    const Vec2 behindWall(-200.f, 0.f);
    CHECK(field.CanReachGoal(behindWall));
    const std::optional<Vec2> direction = field.GetDirectionToGoal(behindWall);
    REQUIRE(direction.has_value());
    // The wall's gap is below (positive y), so the way round heads down, not straight right.
    CHECK(direction->y > 0.f);
}

TEST_CASE("a closed room cannot be reached")
{
    WorldMap world;
    world.AddObstacle(Obstacle::MakeBox(ObstacleKind::Wall, Rect(-100.f, -100.f, 200.f, 20.f)));
    world.AddObstacle(Obstacle::MakeBox(ObstacleKind::Wall, Rect(-100.f, 80.f, 200.f, 20.f)));
    world.AddObstacle(Obstacle::MakeBox(ObstacleKind::Wall, Rect(-100.f, -100.f, 20.f, 200.f)));
    world.AddObstacle(Obstacle::MakeBox(ObstacleKind::Wall, Rect(80.f, -100.f, 20.f, 200.f)));
    NavigationField field;
    field.Rebuild(world, Vec2(400.f, 0.f));
    CHECK_FALSE(field.CanReachGoal(Vec2::ZERO));
}

TEST_CASE("every expedition gate blocks the route until its door or wall is opened")
{
    WorldMap world;
    RandomNumberGenerator rng(11);
    const ExpeditionMap map = ExpeditionMap::Build(world, rng);
    REQUIRE(map.GetGates().size() == ExpeditionMap::SEGMENT_COUNT - 1);

    for (const ExpeditionGate& gate : map.GetGates())
    {
        const Vec2 beyond = map.GetRoutePoint(gate.m_x + 200.f);
        const Vec2 before = map.GetRoutePoint(gate.m_x - 200.f);

        NavigationField field;
        field.Rebuild(world, beyond);
        CHECK_FALSE(field.CanReachGoal(before));

        world.RemoveObstacle(gate.m_doorId);
        field.Rebuild(world, beyond);
        CHECK(field.CanReachGoal(before));
    }
}

TEST_CASE("the expedition starts on open ground")
{
    WorldMap world;
    RandomNumberGenerator rng(3);
    const ExpeditionMap map = ExpeditionMap::Build(world, rng);
    CHECK(world.IsWalkable(Disc2(map.GetStartPosition(), 16.f)));
    CHECK(world.IsWalkable(Disc2(map.GetExitZone().GetCenter(), 16.f)));
}

TEST_CASE("holding F at a locked door picks it open, loudly")
{
    WorldMap world;
    const int door = world.AddObstacle(Obstacle::MakeBox(ObstacleKind::LockedDoor, Rect(20.f, -40.f, 30.f, 80.f)));
    Player player(WeaponKind::Greatsword, Vec2(0.f, 0.f), CombatStyle::LearnByUse);
    WorldInteractions interactions;
    std::vector<String> announcements;
    ButtonState held;
    held.isDown = true;

    interactions.Tick(held, player, world, 1.f / 60.f, announcements);
    REQUIRE(interactions.GetPrompt().has_value());
    CHECK(interactions.IsMakingNoise());

    for (int tick = 0; tick < 60 * 10 && world.FindObstacle(door); ++tick)
    {
        interactions.Tick(held, player, world, 1.f / 60.f, announcements);
    }
    CHECK(world.FindObstacle(door) == nullptr);
    CHECK_FALSE(interactions.IsMakingNoise());
}

TEST_CASE("a cracked wall will not move without enough Strength")
{
    WorldMap world;
    const int wall = world.AddObstacle(Obstacle::MakeCrackedWall(Rect(20.f, -40.f, 30.f, 80.f), 1));
    Player player(WeaponKind::Greatsword, Vec2(0.f, 0.f), CombatStyle::LearnByUse);
    WorldInteractions interactions;
    std::vector<String> announcements;
    ButtonState held;
    held.isDown = true;

    for (int tick = 0; tick < 60 * 3; ++tick)
    {
        interactions.Tick(held, player, world, 1.f / 60.f, announcements);
    }
    REQUIRE(interactions.GetPrompt().has_value());
    CHECK_FALSE(interactions.GetPrompt()->m_canProceed);
    CHECK(world.FindObstacle(wall) != nullptr);
}

TEST_CASE("a barred door stays shut after its lock is picked, until it is unbarred")
{
    WorldMap world;
    const int door = world.AddObstacle(Obstacle::MakeBox(ObstacleKind::LockedDoor, Rect(20.f, -40.f, 30.f, 80.f)));
    world.SetBarred(door, true);
    Player player(WeaponKind::Greatsword, Vec2(0.f, 0.f), CombatStyle::LearnByUse);
    WorldInteractions interactions;
    std::vector<String> announcements;
    ButtonState held;
    held.isDown = true;

    for (int tick = 0; tick < 60 * 10; ++tick)
    {
        interactions.Tick(held, player, world, 1.f / 60.f, announcements);
    }
    CHECK(world.FindObstacle(door) != nullptr);
    REQUIRE(interactions.GetPrompt().has_value());
    CHECK_FALSE(interactions.GetPrompt()->m_canProceed);

    world.SetBarred(door, false);
    interactions.Tick(held, player, world, 1.f / 60.f, announcements);
    CHECK(world.FindObstacle(door) == nullptr);
}

TEST_CASE("a swarm sends its waves, then ends once the hunters are nearly all dead")
{
    SwarmEvent swarm(2, 10, 5.f);
    int sent = 0;
    for (int tick = 0; tick < 60 * 12; ++tick)
    {
        sent += swarm.Tick(1.f / 60.f, 30);
    }
    CHECK(sent == 20);
    CHECK_FALSE(swarm.IsOver());

    swarm.Tick(1.f / 60.f, 2);
    CHECK(swarm.IsOver());
}

TEST_CASE("idle mobs wait until the player comes near, and wake their pack")
{
    MobSwarm mobs;
    WorldMap world;
    NavigationField field;
    const Vec2 player(0.f, 0.f);
    field.Rebuild(world, player);
    mobs.Spawn(MobKind::Shambler, Vec2(600.f, 0.f), MobAlertness::Idle);
    mobs.Spawn(MobKind::Shambler, Vec2(740.f, 0.f), MobAlertness::Idle);

    mobs.Update(1.f / 60.f, player, field, world);
    CHECK(mobs.GetHuntingCount() == 0);

    mobs.Update(1.f / 60.f, Vec2(300.f, 0.f), field, world);
    CHECK(mobs.GetHuntingCount() == 2);
}
