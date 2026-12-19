#pragma once

enum class AbilitySlot : int
{
    PrimaryAttack,    // left mouse
    SecondaryAttack,  // right mouse
    Q,
    E,
    R,
    Movement,         // shift
    Count
};

constexpr int ABILITY_SLOT_COUNT = static_cast<int>(AbilitySlot::Count);
