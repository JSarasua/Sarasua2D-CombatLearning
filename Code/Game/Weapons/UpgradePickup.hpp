#pragma once

#include "Engine/Math/Disc2.hpp"
#include "Game/Weapons/WeaponUpgrade.hpp"

//-----------------------------------------------------------------------------------------
// A weapon upgrade lying in the world. A player with that kind of weapon takes it by walking
// over it, or, if they already carry an upgrade, by pressing interact while over it.
//-----------------------------------------------------------------------------------------
class UpgradePickup
{
public:
    UpgradePickup(WeaponUpgradeId upgrade, const Vec2& position);

    WeaponUpgradeId GetUpgrade() const;
    Disc2 GetBody() const;

    void Render(float elapsedSeconds) const;

private:
    static constexpr float RADIUS = 18.f;

    WeaponUpgradeId m_upgrade;
    Vec2 m_position;
};
