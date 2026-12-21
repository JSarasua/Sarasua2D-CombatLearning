#include "Game/UI/MomentumStyle.hpp"

#include <cmath>

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------
Rgba8 MomentumStyle::GetBuildingColor()
{
    return Rgba8::FromHex(0xFFC83CFF);
}

//-----------------------------------------------------------------------------------------
Rgba8 MomentumStyle::GetEmptyColor()
{
    return Rgba8::FromHex(0xFFC83C50);
}

//-----------------------------------------------------------------------------------------
Rgba8 MomentumStyle::GetFullColor()
{
    return Rgba8::Lerp(GetBuildingColor(), Rgba8::WHITE, GetPulse());
}

//-----------------------------------------------------------------------------------------
float MomentumStyle::GetPulse()
{
    constexpr float PULSES_PER_SECOND = 2.f;
    return 0.5f + 0.5f * std::sin(g_theEngine->GetElapsedSeconds() * PULSES_PER_SECOND * TWO_PI);
}
