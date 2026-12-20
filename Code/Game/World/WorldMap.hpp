#pragma once

#include <map>
#include <vector>

#include "Engine/Math/Disc2.hpp"
#include "Engine/Math/Rect.hpp"
#include "Game/World/GroundDecor.hpp"
#include "Game/World/Obstacle.hpp"

//-----------------------------------------------------------------------------------------
// The ground and everything standing on it. Obstacles are kept in coarse buckets so a
// question about one spot only looks at what is nearby.
//
// Ordered containers on purpose: the same calls in the same order give the same answers on
// every machine, which online play will depend on.
//-----------------------------------------------------------------------------------------
class WorldMap
{
public:
    int AddObstacle(const Obstacle& obstacle);
    void RemoveObstacle(int obstacleId);
    void AddDecor(const GroundDecor& decor);

    const Obstacle* FindObstacle(int obstacleId) const;
    void SetBarred(int obstacleId, bool isBarred);

    // Moves the disc out of everything that blocks walking. True if it had to move.
    bool PushOut(Disc2& body) const;
    bool IsWalkable(const Disc2& body) const;
    bool BlocksShot(const Disc2& shot) const;

    // The interactable obstacle whose edge is closest to the point, within reach.
    int FindNearestInteractable(const Vec2& point, float reach) const;

    void Render(const Rect& visibleWorld) const;

private:
    using BucketKey = long long;

    static BucketKey MakeBucketKey(int bucketX, int bucketY);
    std::vector<int> GatherObstacleIds(const Rect& area) const;
    std::vector<BucketKey> GetBucketKeys(const Rect& area) const;

    static constexpr float BUCKET_SIZE = 256.f;

    std::map<int, Obstacle> m_obstacles;
    std::map<BucketKey, std::vector<int>> m_obstacleBuckets;
    std::map<BucketKey, std::vector<GroundDecor>> m_decorBuckets;
    int m_nextObstacleId = 1;
};
