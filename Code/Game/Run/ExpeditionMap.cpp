#include "Game/Run/ExpeditionMap.hpp"

#include <algorithm>
#include <cmath>

#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Game/World/WorldMap.hpp"

//-----------------------------------------------------------------------------------------
ExpeditionMap ExpeditionMap::Build(WorldMap& world, RandomNumberGenerator& rng)
{
    ExpeditionMap map;
    map.BuildRoute(rng);
    map.BuildGates(world, rng);
    map.BuildSideRooms(world, rng);
    map.BuildEdges(world, rng);
    map.BuildCover(world, rng);
    map.BuildDecor(world, rng);
    return map;
}

//-----------------------------------------------------------------------------------------
float ExpeditionMap::GetLength() const
{
    return START_LENGTH + SEGMENT_COUNT * SEGMENT_LENGTH + EXIT_LENGTH;
}

//-----------------------------------------------------------------------------------------
float ExpeditionMap::GetCenterY(float x) const
{
    return Interpolate(m_centerYs, x);
}

//-----------------------------------------------------------------------------------------
float ExpeditionMap::GetHalfWidth(float x) const
{
    return Interpolate(m_halfWidths, x);
}

//-----------------------------------------------------------------------------------------
Vec2 ExpeditionMap::GetRoutePoint(float x) const
{
    return Vec2(x, GetCenterY(x));
}

//-----------------------------------------------------------------------------------------
int ExpeditionMap::GetSegmentIndex(float x) const
{
    const int index = static_cast<int>(std::floor((x - START_LENGTH) / SEGMENT_LENGTH));
    return std::clamp(index, 0, SEGMENT_COUNT - 1);
}

//-----------------------------------------------------------------------------------------
float ExpeditionMap::GetSegmentStart(int segmentIndex) const
{
    return START_LENGTH + segmentIndex * SEGMENT_LENGTH;
}

//-----------------------------------------------------------------------------------------
Vec2 ExpeditionMap::GetStartPosition() const
{
    return GetRoutePoint(120.f);
}

//-----------------------------------------------------------------------------------------
const Rect& ExpeditionMap::GetExitZone() const
{
    return m_exitZone;
}

//-----------------------------------------------------------------------------------------
const std::vector<ExpeditionGate>& ExpeditionMap::GetGates() const
{
    return m_gates;
}

//-----------------------------------------------------------------------------------------
const std::vector<Vec2>& ExpeditionMap::GetTreasureSpots() const
{
    return m_treasureSpots;
}

//-----------------------------------------------------------------------------------------
void ExpeditionMap::BuildRoute(RandomNumberGenerator& rng)
{
    const int controlPointCount = static_cast<int>(GetLength() / CONTROL_POINT_SPACING) + 4;
    float y = 0.f;
    for (int index = 0; index < controlPointCount; ++index)
    {
        m_centerYs.push_back(y);
        y = std::clamp(y + rng.RollInRange(-150.f, 150.f), -550.f, 550.f);
        m_halfWidths.push_back(rng.RollInRange(210.f, 300.f));
    }

    const float exitLeft = GetLength() - EXIT_LENGTH + 80.f;
    const float exitCenterY = GetCenterY(exitLeft + 140.f);
    const float exitHalfHeight = GetHalfWidth(exitLeft + 140.f) - 30.f;
    m_exitZone = Rect(exitLeft, exitCenterY - exitHalfHeight, 260.f, exitHalfHeight * 2.f);
}

//-----------------------------------------------------------------------------------------
void ExpeditionMap::BuildEdges(WorldMap& world, RandomNumberGenerator& rng) const
{
    constexpr float CLIFF_STEP = 100.f;
    constexpr float CLIFF_DEPTH = 700.f;
    const float length = GetLength();

    // Cliffs behind the trees make the edge solid however the trees fall.
    for (float x = -500.f; x < length + 500.f; x += CLIFF_STEP)
    {
        const float middle = x + CLIFF_STEP * 0.5f;
        const float top = GetCenterY(middle) - GetHalfWidth(middle) - EDGE_MARGIN;
        const float bottom = GetCenterY(middle) + GetHalfWidth(middle) + EDGE_MARGIN;
        world.AddObstacle(Obstacle::MakeBox(ObstacleKind::Wall, Rect(x, top - CLIFF_DEPTH, CLIFF_STEP, CLIFF_DEPTH)));
        world.AddObstacle(Obstacle::MakeBox(ObstacleKind::Wall, Rect(x, bottom, CLIFF_STEP, CLIFF_DEPTH)));
    }
    for (float endX : {-420.f, length + 300.f})
    {
        const float centerY = GetCenterY(std::clamp(endX, 0.f, length));
        world.AddObstacle(Obstacle::MakeBox(ObstacleKind::Wall, Rect(endX, centerY - 1200.f, 120.f, 2400.f)));
    }

    for (float x = -400.f; x < length + 300.f; x += 30.f)
    {
        for (float side : {-1.f, 1.f})
        {
            for (int row = 0; row < 2; ++row)
            {
                const float treeX = x + rng.RollInRange(-10.f, 10.f);
                const float edgeY = GetCenterY(treeX) + side * GetHalfWidth(treeX);
                const float depth = row * 42.f + rng.RollInRange(0.f, 30.f);
                const float radius = rng.RollInRange(20.f, 30.f);
                const Vec2 position(treeX, edgeY + side * depth);
                const Rect treeBounds(position.x - radius, position.y - radius, radius * 2.f, radius * 2.f);
                if (IsReserved(treeBounds)) continue;
                world.AddObstacle(Obstacle::MakeRound(ObstacleKind::Tree, Disc2(position, radius)));
            }
        }
    }
}

//-----------------------------------------------------------------------------------------
void ExpeditionMap::BuildGates(WorldMap& world, RandomNumberGenerator& rng)
{
    for (int gateIndex = 1; gateIndex < SEGMENT_COUNT; ++gateIndex)
    {
        const float x = GetSegmentStart(gateIndex);
        const float centerY = GetCenterY(x);
        const float halfWidth = GetHalfWidth(x);
        const float top = centerY - halfWidth - EDGE_MARGIN - 40.f;
        const float bottom = centerY + halfWidth + EDGE_MARGIN + 40.f;
        const float wallLeft = x - WALL_THICKNESS * 0.5f;

        const float doorTop = centerY - DOOR_SIZE * 0.5f;
        const float crackSide = rng.RollChance(0.5f) ? -1.f : 1.f;
        const float crackCenterY = centerY + crackSide * halfWidth * 0.6f;
        const float crackTop = crackCenterY - DOOR_SIZE * 0.5f;

        ExpeditionGate gate;
        gate.m_x = x;
        gate.m_doorCenter = Vec2(x, centerY);
        gate.m_crackedWallCenter = Vec2(x, crackCenterY);
        gate.m_doorId = world.AddObstacle(Obstacle::MakeBox(
            ObstacleKind::LockedDoor, Rect(wallLeft, doorTop, WALL_THICKNESS, DOOR_SIZE)));
        gate.m_crackedWallId = world.AddObstacle(Obstacle::MakeCrackedWall(
            Rect(wallLeft, crackTop, WALL_THICKNESS, DOOR_SIZE), Min(gateIndex, 3)));
        m_gates.push_back(gate);

        // Solid wall everywhere else along the line.
        std::vector<std::pair<float, float>> openings = {{doorTop, doorTop + DOOR_SIZE},
                                                         {crackTop, crackTop + DOOR_SIZE}};
        std::sort(openings.begin(), openings.end());
        float pieceTop = top;
        for (const auto& [openingTop, openingBottom] : openings)
        {
            world.AddObstacle(Obstacle::MakeBox(
                ObstacleKind::Wall, Rect(wallLeft, pieceTop, WALL_THICKNESS, openingTop - pieceTop)));
            pieceTop = openingBottom;
        }
        world.AddObstacle(Obstacle::MakeBox(
            ObstacleKind::Wall, Rect(wallLeft, pieceTop, WALL_THICKNESS, bottom - pieceTop)));

        m_reservedAreas.push_back(Rect(x - 150.f, top, 300.f, bottom - top));
    }
}

//-----------------------------------------------------------------------------------------
void ExpeditionMap::BuildSideRooms(WorldMap& world, RandomNumberGenerator& rng)
{
    constexpr float ROOM_WIDTH = 240.f;
    constexpr float ROOM_DEPTH = 170.f;
    constexpr float THICKNESS = 20.f;

    for (int segmentIndex : {0, 2, 4})
    {
        const float left = GetSegmentStart(segmentIndex) + rng.RollInRange(500.f, 900.f);
        const float middleX = left + ROOM_WIDTH * 0.5f;
        const float side = rng.RollChance(0.5f) ? -1.f : 1.f;
        const float edgeY = GetCenterY(middleX) + side * GetHalfWidth(middleX);

        // The room backs onto the forest edge; its door faces the route.
        const float roomTop = side < 0.f ? edgeY - 20.f : edgeY - ROOM_DEPTH + 20.f;
        const Rect room(left, roomTop, ROOM_WIDTH, ROOM_DEPTH);
        const float doorLeft = middleX - DOOR_SIZE * 0.5f;
        const float frontY = side < 0.f ? room.GetBottom() - THICKNESS : room.GetTop();
        const float backY = side < 0.f ? room.GetTop() : room.GetBottom() - THICKNESS;

        world.AddObstacle(Obstacle::MakeBox(ObstacleKind::Wall, Rect(left, backY, ROOM_WIDTH, THICKNESS)));
        world.AddObstacle(Obstacle::MakeBox(ObstacleKind::Wall, Rect(left, room.GetTop(), THICKNESS, ROOM_DEPTH)));
        world.AddObstacle(Obstacle::MakeBox(
            ObstacleKind::Wall, Rect(room.GetRight() - THICKNESS, room.GetTop(), THICKNESS, ROOM_DEPTH)));
        world.AddObstacle(Obstacle::MakeBox(ObstacleKind::Wall, Rect(left, frontY, doorLeft - left, THICKNESS)));
        world.AddObstacle(Obstacle::MakeBox(
            ObstacleKind::Wall,
            Rect(doorLeft + DOOR_SIZE, frontY, room.GetRight() - doorLeft - DOOR_SIZE, THICKNESS)));
        world.AddObstacle(Obstacle::MakeBox(ObstacleKind::LockedDoor, Rect(doorLeft, frontY, DOOR_SIZE, THICKNESS)));

        m_treasureSpots.push_back(room.GetCenter());
        m_reservedAreas.push_back(room.GetExpanded(30.f));
    }
}

//-----------------------------------------------------------------------------------------
void ExpeditionMap::BuildCover(WorldMap& world, RandomNumberGenerator& rng) const
{
    constexpr float CENTER_KEEP_CLEAR = 110.f;
    for (int segmentIndex = 0; segmentIndex < SEGMENT_COUNT; ++segmentIndex)
    {
        const float segmentStart = GetSegmentStart(segmentIndex);
        const int coverCount = rng.RollInRange(5, 8);
        for (int cover = 0; cover < coverCount; ++cover)
        {
            const float x = segmentStart + rng.RollInRange(180.f, SEGMENT_LENGTH - 180.f);
            const float halfWidth = GetHalfWidth(x);
            const float side = rng.RollChance(0.5f) ? -1.f : 1.f;
            const float offset = rng.RollInRange(CENTER_KEEP_CLEAR, Max(CENTER_KEEP_CLEAR, halfWidth - 50.f));
            const Vec2 position(x, GetCenterY(x) + side * offset);
            const bool isTree = rng.RollChance(0.5f);
            const float radius = isTree ? rng.RollInRange(18.f, 26.f) : rng.RollInRange(14.f, 24.f);
            if (IsReserved(Rect(position.x - radius, position.y - radius, radius * 2.f, radius * 2.f))) continue;
            world.AddObstacle(Obstacle::MakeRound(isTree ? ObstacleKind::Tree : ObstacleKind::Rock,
                                                  Disc2(position, radius)));
        }

        if (!rng.RollChance(0.6f)) continue;
        const float pondX = segmentStart + SEGMENT_LENGTH * 0.5f + rng.RollInRange(-350.f, 350.f);
        const float side = rng.RollChance(0.5f) ? -1.f : 1.f;
        const Vec2 pondCenter(pondX, GetCenterY(pondX) + side * GetHalfWidth(pondX) * 0.6f);
        for (int lobe = 0; lobe < 3; ++lobe)
        {
            const float offsetX = rng.RollInRange(-40.f, 40.f);
            const float offsetY = rng.RollInRange(-20.f, 20.f);
            const Vec2 position = pondCenter + Vec2(offsetX, offsetY);
            const float radius = rng.RollInRange(30.f, 42.f);
            if (IsReserved(Rect(position.x - radius, position.y - radius, radius * 2.f, radius * 2.f))) continue;
            world.AddObstacle(Obstacle::MakeRound(ObstacleKind::Water, Disc2(position, radius)));
        }
    }
}

//-----------------------------------------------------------------------------------------
void ExpeditionMap::BuildDecor(WorldMap& world, RandomNumberGenerator& rng) const
{
    const Rgba8 flowerColors[3] = {Rgba8::FromHex(0xD86A8AFF), Rgba8::FromHex(0xE8E2D0FF),
                                   Rgba8::FromHex(0x8A7FD8FF)};
    for (float x = 0.f; x < GetLength(); x += 40.f)
    {
        const float centerY = GetCenterY(x);
        const float halfWidth = GetHalfWidth(x);
        const float tuftX = x + rng.RollInRange(-20.f, 20.f);
        const float tuftY = centerY + rng.RollInRange(-halfWidth, halfWidth);
        const Vec2 tuft(tuftX, tuftY);
        world.AddDecor({GroundDecorKind::GrassTuft, tuft, rng.RollInRange(0.7f, 1.2f), Rgba8::FromHex(0x3E5A36FF)});
        if (rng.RollChance(0.25f))
        {
            const Vec2 flower(x, centerY + rng.RollInRange(-halfWidth, halfWidth));
            world.AddDecor({GroundDecorKind::Flower, flower, 1.f, flowerColors[rng.RollLessThan(3)]});
        }
        // A worn path down the middle.
        if (rng.RollChance(0.3f))
        {
            const Vec2 path(x, centerY + rng.RollInRange(-40.f, 40.f));
            world.AddDecor({GroundDecorKind::DirtPatch, path, rng.RollInRange(0.6f, 1.f), Rgba8::FromHex(0x2B2A22FF)});
        }
    }
}

//-----------------------------------------------------------------------------------------
bool ExpeditionMap::IsReserved(const Rect& area) const
{
    return std::any_of(m_reservedAreas.begin(), m_reservedAreas.end(),
                       [&area](const Rect& reserved) { return reserved.Overlaps(area); });
}

//-----------------------------------------------------------------------------------------
float ExpeditionMap::Interpolate(const std::vector<float>& controlPoints, float x)
{
    const float position = Max(0.f, x) / CONTROL_POINT_SPACING;
    const int index = std::min(static_cast<int>(position), static_cast<int>(controlPoints.size()) - 2);
    const float t = ClampZeroToOne(position - static_cast<float>(index));
    return Lerp(controlPoints[index], controlPoints[index + 1], t);
}
