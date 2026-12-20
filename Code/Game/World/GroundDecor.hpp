#pragma once

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Vec2.hpp"

enum class GroundDecorKind
{
    GrassTuft,
    Flower,
    DirtPatch,
};

//-----------------------------------------------------------------------------------------
// Something on the ground that is only there to look at: grass, flowers, worn earth.
//-----------------------------------------------------------------------------------------
struct GroundDecor
{
    GroundDecorKind m_kind = GroundDecorKind::GrassTuft;
    Vec2 m_position;
    float m_size = 1.f;
    Rgba8 m_color;

    void Render() const;
};
