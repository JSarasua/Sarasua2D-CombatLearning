#include "Game/World/NavigationField.hpp"

#include <cmath>
#include <deque>

#include "Engine/Math/Disc2.hpp"
#include "Game/World/WorldMap.hpp"

//-----------------------------------------------------------------------------------------
void NavigationField::Rebuild(const WorldMap& world, const Vec2& goal)
{
    Rebuild(world, std::vector<Vec2>{goal});
}

//-----------------------------------------------------------------------------------------
void NavigationField::Rebuild(const WorldMap& world, const std::vector<Vec2>& goals)
{
    m_goals = goals;
    m_distances.clear();
    if (goals.empty()) return;

    Vec2 middle;
    for (const Vec2& goal : goals)
    {
        middle += goal;
    }
    middle /= static_cast<float>(goals.size());
    const Vec2 halfSize(WIDTH_IN_CELLS * CELL_SIZE * 0.5f, HEIGHT_IN_CELLS * CELL_SIZE * 0.5f);
    m_origin = Vec2(std::floor((middle.x - halfSize.x) / CELL_SIZE) * CELL_SIZE,
                    std::floor((middle.y - halfSize.y) / CELL_SIZE) * CELL_SIZE);

    const int cellCount = WIDTH_IN_CELLS * HEIGHT_IN_CELLS;
    std::vector<bool> isWalkable(cellCount);
    for (int y = 0; y < HEIGHT_IN_CELLS; ++y)
    {
        for (int x = 0; x < WIDTH_IN_CELLS; ++x)
        {
            const IntVec2 cell(x, y);
            isWalkable[GetIndex(cell)] =
                world.IsWalkable(Disc2(GetCellCenter(cell), CLEARANCE_RADIUS));
        }
    }

    m_distances.assign(cellCount, UNREACHABLE);
    std::deque<IntVec2> frontier;
    for (const Vec2& goal : goals)
    {
        const std::optional<IntVec2> goalCell = GetCellAt(goal);
        if (!goalCell || m_distances[GetIndex(*goalCell)] == 0) continue;
        m_distances[GetIndex(*goalCell)] = 0;
        frontier.push_back(*goalCell);
    }
    const IntVec2 steps[4] = {IntVec2(1, 0), IntVec2(-1, 0), IntVec2(0, 1), IntVec2(0, -1)};
    while (!frontier.empty())
    {
        const IntVec2 cell = frontier.front();
        frontier.pop_front();
        const std::uint16_t nextDistance = static_cast<std::uint16_t>(GetDistance(cell) + 1);
        for (const IntVec2& step : steps)
        {
            const IntVec2 neighbour(cell.x + step.x, cell.y + step.y);
            if (!IsInside(neighbour)) continue;
            const int index = GetIndex(neighbour);
            if (!isWalkable[index] || m_distances[index] != UNREACHABLE) continue;
            m_distances[index] = nextDistance;
            frontier.push_back(neighbour);
        }
    }
}

//-----------------------------------------------------------------------------------------
std::optional<Vec2> NavigationField::GetDirectionToGoal(const Vec2& position) const
{
    const std::optional<IntVec2> cell = GetCellAt(position);
    if (!cell) return std::nullopt;

    const std::uint16_t here = GetDistance(*cell);
    if (here == UNREACHABLE) return std::nullopt;
    if (here <= 1) return (FindNearestGoal(position) - position).GetNormalized();

    std::optional<IntVec2> best;
    std::uint16_t bestDistance = here;
    for (int dy = -1; dy <= 1; ++dy)
    {
        for (int dx = -1; dx <= 1; ++dx)
        {
            if (dx == 0 && dy == 0) continue;
            const IntVec2 neighbour(cell->x + dx, cell->y + dy);
            if (!IsInside(neighbour)) continue;

            // A diagonal step may not cut the corner of a blocked cell.
            const bool isDiagonal = dx != 0 && dy != 0;
            if (isDiagonal && (GetDistance(IntVec2(cell->x + dx, cell->y)) == UNREACHABLE ||
                               GetDistance(IntVec2(cell->x, cell->y + dy)) == UNREACHABLE))
            {
                continue;
            }

            const std::uint16_t distance = GetDistance(neighbour);
            if (distance < bestDistance)
            {
                bestDistance = distance;
                best = neighbour;
            }
        }
    }
    if (!best) return std::nullopt;
    return (GetCellCenter(*best) - position).GetNormalized();
}

//-----------------------------------------------------------------------------------------
Vec2 NavigationField::FindNearestGoal(const Vec2& position) const
{
    Vec2 nearest = m_goals.front();
    for (const Vec2& goal : m_goals)
    {
        if (goal.GetDistanceSquaredTo(position) < nearest.GetDistanceSquaredTo(position)) nearest = goal;
    }
    return nearest;
}

//-----------------------------------------------------------------------------------------
bool NavigationField::CanReachGoal(const Vec2& position) const
{
    const std::optional<IntVec2> cell = GetCellAt(position);
    return cell && GetDistance(*cell) != UNREACHABLE;
}

//-----------------------------------------------------------------------------------------
std::optional<IntVec2> NavigationField::GetCellAt(const Vec2& position) const
{
    if (m_distances.empty()) return std::nullopt;
    const IntVec2 cell(static_cast<int>(std::floor((position.x - m_origin.x) / CELL_SIZE)),
                       static_cast<int>(std::floor((position.y - m_origin.y) / CELL_SIZE)));
    if (!IsInside(cell)) return std::nullopt;
    return cell;
}

//-----------------------------------------------------------------------------------------
Vec2 NavigationField::GetCellCenter(const IntVec2& cell) const
{
    return m_origin + Vec2((cell.x + 0.5f) * CELL_SIZE, (cell.y + 0.5f) * CELL_SIZE);
}

//-----------------------------------------------------------------------------------------
int NavigationField::GetIndex(const IntVec2& cell) const
{
    return cell.y * WIDTH_IN_CELLS + cell.x;
}

//-----------------------------------------------------------------------------------------
bool NavigationField::IsInside(const IntVec2& cell) const
{
    return cell.x >= 0 && cell.y >= 0 && cell.x < WIDTH_IN_CELLS && cell.y < HEIGHT_IN_CELLS;
}

//-----------------------------------------------------------------------------------------
std::uint16_t NavigationField::GetDistance(const IntVec2& cell) const
{
    if (!IsInside(cell)) return UNREACHABLE;
    return m_distances[GetIndex(cell)];
}
