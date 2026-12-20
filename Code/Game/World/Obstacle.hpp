#pragma once

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Disc2.hpp"
#include "Engine/Math/Rect.hpp"

enum class ObstacleKind
{
    Tree,
    Rock,
    Water,        // blocks walking, not shots
    Wall,
    LockedDoor,   // opened by picking its lock
    CrackedWall,  // broken through with enough Strength
};

//-----------------------------------------------------------------------------------------
// Something in the world that is in the way: round (trees, rocks, water) or a box (walls,
// doors). Everything blocks walking; water lets shots fly over it.
//-----------------------------------------------------------------------------------------
class Obstacle
{
public:
    static Obstacle MakeRound(ObstacleKind kind, const Disc2& disc);
    static Obstacle MakeBox(ObstacleKind kind, const Rect& box);
    static Obstacle MakeCrackedWall(const Rect& box, int strengthNeeded);

    ObstacleKind GetKind() const;
    bool BlocksShots() const;
    bool IsInteractable() const;
    int GetStrengthNeeded() const;
    // A barred door stays shut even once its lock is picked.
    bool IsBarred() const;
    void SetBarred(bool isBarred);

    Rect GetBounds() const;
    Vec2 GetCenter() const;
    bool Overlaps(const Disc2& disc) const;
    // Moves the disc out of this obstacle; true if it had to move.
    bool PushOut(Disc2& disc) const;
    float GetDistanceTo(const Vec2& point) const;

    void Render() const;

private:
    Obstacle() = default;

    void RenderTree() const;
    void RenderRock() const;
    void RenderWater() const;
    void RenderWall(const Rgba8& color) const;
    void RenderLockedDoor() const;
    void RenderCrackedWall() const;

    ObstacleKind m_kind = ObstacleKind::Rock;
    bool m_isRound = true;
    Disc2 m_disc;
    Rect m_box;
    int m_strengthNeeded = 0;
    bool m_isBarred = false;
};
