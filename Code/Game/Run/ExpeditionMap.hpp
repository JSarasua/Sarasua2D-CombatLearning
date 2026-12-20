#pragma once

#include <vector>

#include "Engine/Math/Rect.hpp"
#include "Engine/Math/Vec2.hpp"

class RandomNumberGenerator;
class WorldMap;

// A wall across the route with two ways through: a locked door and a cracked wall.
struct ExpeditionGate
{
    float m_x = 0.f;
    int m_doorId = 0;
    Vec2 m_doorCenter;
    int m_crackedWallId = 0;
    Vec2 m_crackedWallCenter;
};

//-----------------------------------------------------------------------------------------
// The shape of one expedition: a winding route from A to B through forest walls, broken into
// segments by gates, with side rooms worth picking open. Built into a WorldMap by Build; what
// stays here is what the mode needs to direct the run.
//-----------------------------------------------------------------------------------------
class ExpeditionMap
{
public:
    static constexpr int SEGMENT_COUNT = 6;
    static constexpr float SEGMENT_LENGTH = 3000.f;
    static constexpr float START_LENGTH = 500.f;
    static constexpr float EXIT_LENGTH = 400.f;

    static ExpeditionMap Build(WorldMap& world, RandomNumberGenerator& rng);

    float GetLength() const;
    float GetCenterY(float x) const;
    float GetHalfWidth(float x) const;
    Vec2 GetRoutePoint(float x) const;
    int GetSegmentIndex(float x) const;
    float GetSegmentStart(int segmentIndex) const;

    Vec2 GetStartPosition() const;
    const Rect& GetExitZone() const;
    const std::vector<ExpeditionGate>& GetGates() const;
    const std::vector<Vec2>& GetTreasureSpots() const;

private:
    void BuildRoute(RandomNumberGenerator& rng);
    void BuildEdges(WorldMap& world, RandomNumberGenerator& rng) const;
    void BuildGates(WorldMap& world, RandomNumberGenerator& rng);
    void BuildSideRooms(WorldMap& world, RandomNumberGenerator& rng);
    void BuildCover(WorldMap& world, RandomNumberGenerator& rng) const;
    void BuildDecor(WorldMap& world, RandomNumberGenerator& rng) const;

    bool IsReserved(const Rect& area) const;
    static float Interpolate(const std::vector<float>& controlPoints, float x);

    static constexpr float CONTROL_POINT_SPACING = 300.f;
    static constexpr float EDGE_MARGIN = 60.f;
    static constexpr float DOOR_SIZE = 84.f;
    static constexpr float WALL_THICKNESS = 36.f;

    std::vector<float> m_centerYs;
    std::vector<float> m_halfWidths;
    std::vector<ExpeditionGate> m_gates;
    std::vector<Vec2> m_treasureSpots;
    std::vector<Rect> m_reservedAreas;
    Rect m_exitZone;
};
