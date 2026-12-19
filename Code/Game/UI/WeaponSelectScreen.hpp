#pragma once

#include <optional>

#include "Game/Weapons/WeaponKind.hpp"

class WeaponSelectScreen
{
public:
    // Draws the screen and returns the weapon picked this frame, by click or number key.
    std::optional<WeaponKind> Show() const;
};
