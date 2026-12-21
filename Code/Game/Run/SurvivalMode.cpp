#include "Game/Run/SurvivalMode.hpp"

#include <cmath>

#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Game/Run/Challenge.hpp"
#include "Game/Run/Party.hpp"
#include "Game/UI/Hud.hpp"
#include "Game/World/WorldMap.hpp"

//-----------------------------------------------------------------------------------------
SurvivalMode::SurvivalMode(unsigned int seed)
    : m_seed(seed)
{
}

//-----------------------------------------------------------------------------------------
Vec2 SurvivalMode::GetStartPosition() const
{
    return Vec2::ZERO;
}

//-----------------------------------------------------------------------------------------
void SurvivalMode::Tick(float seconds, RunModeContext& context)
{
    ScatterLandAround(context.m_party.GetCenter(), context.m_world);
    m_waves.Update(seconds, context.m_party.GetCenter(), context.m_mobs, context.m_rng, context.m_challenge);
}

//-----------------------------------------------------------------------------------------
bool SurvivalMode::IsWon(const Party&, float elapsedSeconds) const
{
    return elapsedSeconds >= RUN_LENGTH_SECONDS;
}

//-----------------------------------------------------------------------------------------
String SurvivalMode::DescribeStatus(const Party&, float elapsedSeconds) const
{
    return String::Format("%s / %s   Wave %d", Hud::FormatClock(elapsedSeconds).c_str(),
                          Hud::FormatClock(RUN_LENGTH_SECONDS).c_str(), m_waves.GetWaveNumber());
}

//-----------------------------------------------------------------------------------------
const char* SurvivalMode::GetVictoryTitle() const
{
    return "You survived";
}

//-----------------------------------------------------------------------------------------
int SurvivalMode::GetWaveNumber() const
{
    return m_waves.GetWaveNumber();
}

//-----------------------------------------------------------------------------------------
void SurvivalMode::ScatterLandAround(const Vec2& center, WorldMap& world)
{
    const int centerX = static_cast<int>(std::floor(center.x / CHUNK_SIZE));
    const int centerY = static_cast<int>(std::floor(center.y / CHUNK_SIZE));
    for (int y = centerY - CHUNKS_AROUND_PLAYER; y <= centerY + CHUNKS_AROUND_PLAYER; ++y)
    {
        for (int x = centerX - CHUNKS_AROUND_PLAYER; x <= centerX + CHUNKS_AROUND_PLAYER; ++x)
        {
            if (!m_scatteredChunks.insert({x, y}).second) continue;
            ScatterChunk(x, y, world);
        }
    }
}

//-----------------------------------------------------------------------------------------
void SurvivalMode::ScatterChunk(int chunkX, int chunkY, WorldMap& world) const
{
    // Each chunk has its own generator, so the land is the same whatever order it is found in.
    const unsigned int chunkSeed = m_seed * 2654435761u ^ static_cast<unsigned int>(chunkX) * 40503u ^
                                   static_cast<unsigned int>(chunkY) * 2246822519u;
    RandomNumberGenerator rng(chunkSeed | 1u);
    const Vec2 corner(chunkX * CHUNK_SIZE, chunkY * CHUNK_SIZE);
    const auto rollPoint = [&rng, &corner]() {
        // Each roll is its own statement: compilers may evaluate a call's arguments in any
        // order, and two machines must draw the same numbers for the same things.
        const float x = rng.RollInRange(0.f, CHUNK_SIZE);
        const float y = rng.RollInRange(0.f, CHUNK_SIZE);
        return corner + Vec2(x, y);
    };
    const auto isNearStart = [](const Vec2& point, float radius) {
        return point.GetLength() < CLEAR_RADIUS_AT_START + radius;
    };

    // Trees grow in small groves.
    const int groveCount = rng.RollInRange(0, 2);
    for (int grove = 0; grove < groveCount; ++grove)
    {
        const Vec2 groveCenter = rollPoint();
        const int treeCount = rng.RollInRange(2, 6);
        for (int tree = 0; tree < treeCount; ++tree)
        {
            const Vec2 direction = rng.RollDirection();
            const Vec2 position = groveCenter + direction * rng.RollInRange(0.f, 90.f);
            const float radius = rng.RollInRange(18.f, 28.f);
            if (isNearStart(position, radius)) continue;
            world.AddObstacle(Obstacle::MakeRound(ObstacleKind::Tree, Disc2(position, radius)));
        }
    }

    const int rockCount = rng.RollInRange(0, 2);
    for (int rock = 0; rock < rockCount; ++rock)
    {
        const Vec2 position = rollPoint();
        const float radius = rng.RollInRange(12.f, 24.f);
        if (isNearStart(position, radius)) continue;
        world.AddObstacle(Obstacle::MakeRound(ObstacleKind::Rock, Disc2(position, radius)));
    }

    if (rng.RollChance(0.12f))
    {
        const Vec2 pondCenter = rollPoint();
        const int lobes = rng.RollInRange(3, 5);
        for (int lobe = 0; lobe < lobes; ++lobe)
        {
            const Vec2 direction = rng.RollDirection();
            const Vec2 position = pondCenter + direction * rng.RollInRange(0.f, 55.f);
            const float radius = rng.RollInRange(40.f, 65.f);
            if (isNearStart(position, radius)) continue;
            world.AddObstacle(Obstacle::MakeRound(ObstacleKind::Water, Disc2(position, radius)));
        }
    }

    for (int tuft = 0; tuft < 18; ++tuft)
    {
        world.AddDecor({GroundDecorKind::GrassTuft, rollPoint(), rng.RollInRange(0.7f, 1.2f),
                        Rgba8::FromHex(0x3E5A36FF)});
    }
    const Rgba8 flowerColors[3] = {Rgba8::FromHex(0xD86A8AFF), Rgba8::FromHex(0xE8E2D0FF),
                                   Rgba8::FromHex(0x8A7FD8FF)};
    for (int flower = 0; flower < 5; ++flower)
    {
        world.AddDecor({GroundDecorKind::Flower, rollPoint(), 1.f, flowerColors[rng.RollLessThan(3)]});
    }
    if (rng.RollChance(0.35f))
    {
        world.AddDecor({GroundDecorKind::DirtPatch, rollPoint(), rng.RollInRange(0.8f, 1.5f),
                        Rgba8::FromHex(0x2B2A22FF)});
    }
}
