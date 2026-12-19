#pragma once

enum class WeaponKind : int
{
    Greatsword,  // two-handed, heavy
    Shortsword,  // one-handed, fast
    Bow,
    Staff,
    Count
};

constexpr int WEAPON_KIND_COUNT = static_cast<int>(WeaponKind::Count);
