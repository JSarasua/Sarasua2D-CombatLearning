#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/Vec2.hpp"

class WorldMap;

//-----------------------------------------------------------------------------------------
// Which way to walk to reach the nearest of some goals, from anywhere in a grid around them.
//
// Rebuilt from scratch every so often: a breadth-first fill outward from the goals over the
// cells something of CLEARANCE_RADIUS can stand in. Any number of walkers then read a
// direction from it for the price of looking at eight neighbours, so a horde finds its way
// around a wall without each mob searching on its own.
//-----------------------------------------------------------------------------------------
class NavigationField
{
public:
    static constexpr float CELL_SIZE = 32.f;
    static constexpr int WIDTH_IN_CELLS = 120;
    static constexpr int HEIGHT_IN_CELLS = 80;
    static constexpr float CLEARANCE_RADIUS = 12.f;

    // The grid is centred on the middle of the goals. With no goals, nothing can be reached.
    void Rebuild(const WorldMap& world, const std::vector<Vec2>& goals);
    void Rebuild(const WorldMap& world, const Vec2& goal);

    // Nothing when the point is off the grid or cannot reach the goal: walk straight then.
    std::optional<Vec2> GetDirectionToGoal(const Vec2& position) const;
    bool CanReachGoal(const Vec2& position) const;

private:
    static constexpr std::uint16_t UNREACHABLE = 0xFFFF;

    std::optional<IntVec2> GetCellAt(const Vec2& position) const;
    Vec2 GetCellCenter(const IntVec2& cell) const;
    int GetIndex(const IntVec2& cell) const;
    bool IsInside(const IntVec2& cell) const;
    std::uint16_t GetDistance(const IntVec2& cell) const;

    Vec2 FindNearestGoal(const Vec2& position) const;

    Vec2 m_origin;
    std::vector<Vec2> m_goals;
    std::vector<std::uint16_t> m_distances;
};
