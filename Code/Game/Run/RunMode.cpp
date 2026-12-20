#include "Game/Run/RunMode.hpp"

//-----------------------------------------------------------------------------------------
std::optional<Vec2> RunMode::GetGuidePoint(const Vec2&, const WorldMap&) const
{
    return std::nullopt;
}

//-----------------------------------------------------------------------------------------
void RunMode::RenderGround() const
{
}
