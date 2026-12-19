#pragma once

#include "Engine/Math/Disc2.hpp"
#include "Game/Weapons/WeaponKind.hpp"

class WeaponPickup
{
public:
    WeaponPickup(WeaponKind kind, const Vec2& position);

    WeaponKind GetKind() const;
    Disc2 GetBody() const;

    void Render(float elapsedSeconds) const;

private:
    static constexpr float RADIUS = 18.f;

    WeaponKind m_kind;
    Vec2 m_position;
};
