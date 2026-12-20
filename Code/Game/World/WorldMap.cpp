#include "Game/World/WorldMap.hpp"

#include <algorithm>
#include <cmath>

//-----------------------------------------------------------------------------------------
int WorldMap::AddObstacle(const Obstacle& obstacle)
{
    const int id = m_nextObstacleId++;
    m_obstacles.emplace(id, obstacle);
    for (BucketKey key : GetBucketKeys(obstacle.GetBounds()))
    {
        m_obstacleBuckets[key].push_back(id);
    }
    return id;
}

//-----------------------------------------------------------------------------------------
void WorldMap::RemoveObstacle(int obstacleId)
{
    const auto found = m_obstacles.find(obstacleId);
    if (found == m_obstacles.end()) return;

    for (BucketKey key : GetBucketKeys(found->second.GetBounds()))
    {
        std::erase(m_obstacleBuckets[key], obstacleId);
    }
    m_obstacles.erase(found);
}

//-----------------------------------------------------------------------------------------
void WorldMap::AddDecor(const GroundDecor& decor)
{
    const int bucketX = static_cast<int>(std::floor(decor.m_position.x / BUCKET_SIZE));
    const int bucketY = static_cast<int>(std::floor(decor.m_position.y / BUCKET_SIZE));
    m_decorBuckets[MakeBucketKey(bucketX, bucketY)].push_back(decor);
}

//-----------------------------------------------------------------------------------------
void WorldMap::SetBarred(int obstacleId, bool isBarred)
{
    const auto found = m_obstacles.find(obstacleId);
    if (found != m_obstacles.end()) found->second.SetBarred(isBarred);
}

//-----------------------------------------------------------------------------------------
const Obstacle* WorldMap::FindObstacle(int obstacleId) const
{
    const auto found = m_obstacles.find(obstacleId);
    return found == m_obstacles.end() ? nullptr : &found->second;
}

//-----------------------------------------------------------------------------------------
bool WorldMap::PushOut(Disc2& body) const
{
    bool hasMoved = false;
    // Twice, because leaving one obstacle can put the disc into its neighbour.
    for (int pass = 0; pass < 2; ++pass)
    {
        for (int id : GatherObstacleIds(body.GetBounds()))
        {
            hasMoved = m_obstacles.at(id).PushOut(body) || hasMoved;
        }
    }
    return hasMoved;
}

//-----------------------------------------------------------------------------------------
bool WorldMap::IsWalkable(const Disc2& body) const
{
    for (int id : GatherObstacleIds(body.GetBounds()))
    {
        if (m_obstacles.at(id).Overlaps(body)) return false;
    }
    return true;
}

//-----------------------------------------------------------------------------------------
bool WorldMap::BlocksShot(const Disc2& shot) const
{
    for (int id : GatherObstacleIds(shot.GetBounds()))
    {
        const Obstacle& obstacle = m_obstacles.at(id);
        if (obstacle.BlocksShots() && obstacle.Overlaps(shot)) return true;
    }
    return false;
}

//-----------------------------------------------------------------------------------------
int WorldMap::FindNearestInteractable(const Vec2& point, float reach) const
{
    int nearestId = 0;
    float nearestDistance = reach;
    const Rect area(point.x - reach, point.y - reach, reach * 2.f, reach * 2.f);
    for (int id : GatherObstacleIds(area))
    {
        const Obstacle& obstacle = m_obstacles.at(id);
        if (!obstacle.IsInteractable()) continue;
        const float distance = obstacle.GetDistanceTo(point);
        if (distance <= nearestDistance)
        {
            nearestDistance = distance;
            nearestId = id;
        }
    }
    return nearestId;
}

//-----------------------------------------------------------------------------------------
void WorldMap::Render(const Rect& visibleWorld) const
{
    const Rect paddedView = visibleWorld.GetExpanded(80.f);
    for (BucketKey key : GetBucketKeys(paddedView))
    {
        const auto found = m_decorBuckets.find(key);
        if (found == m_decorBuckets.end()) continue;
        for (const GroundDecor& decor : found->second)
        {
            decor.Render();
        }
    }

    // Water first, so trees on a pond's edge stand over it.
    const std::vector<int> visibleIds = GatherObstacleIds(paddedView);
    for (int id : visibleIds)
    {
        if (m_obstacles.at(id).GetKind() == ObstacleKind::Water) m_obstacles.at(id).Render();
    }
    for (int id : visibleIds)
    {
        if (m_obstacles.at(id).GetKind() != ObstacleKind::Water) m_obstacles.at(id).Render();
    }
}

//-----------------------------------------------------------------------------------------
WorldMap::BucketKey WorldMap::MakeBucketKey(int bucketX, int bucketY)
{
    return (static_cast<BucketKey>(bucketX) << 32) ^ static_cast<unsigned int>(bucketY);
}

//-----------------------------------------------------------------------------------------
std::vector<int> WorldMap::GatherObstacleIds(const Rect& area) const
{
    std::vector<int> ids;
    for (BucketKey key : GetBucketKeys(area))
    {
        const auto found = m_obstacleBuckets.find(key);
        if (found == m_obstacleBuckets.end()) continue;
        ids.insert(ids.end(), found->second.begin(), found->second.end());
    }
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    return ids;
}

//-----------------------------------------------------------------------------------------
std::vector<WorldMap::BucketKey> WorldMap::GetBucketKeys(const Rect& area) const
{
    const int minX = static_cast<int>(std::floor(area.GetLeft() / BUCKET_SIZE));
    const int maxX = static_cast<int>(std::floor(area.GetRight() / BUCKET_SIZE));
    const int minY = static_cast<int>(std::floor(area.GetTop() / BUCKET_SIZE));
    const int maxY = static_cast<int>(std::floor(area.GetBottom() / BUCKET_SIZE));

    std::vector<BucketKey> keys;
    for (int y = minY; y <= maxY; ++y)
    {
        for (int x = minX; x <= maxX; ++x)
        {
            keys.push_back(MakeBucketKey(x, y));
        }
    }
    return keys;
}
