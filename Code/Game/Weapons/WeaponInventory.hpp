#pragma once

#include <vector>

#include "Game/Weapons/WeaponKind.hpp"

class WeaponInventory
{
public:
    explicit WeaponInventory(WeaponKind startingWeapon);

    bool Has(WeaponKind kind) const;
    bool HasEveryWeapon() const;
    void Add(WeaponKind kind);

    // Positive steps go forward through the list, negative go back; both wrap around.
    void CycleBy(int steps);

    WeaponKind GetHeld() const;
    int GetHeldIndex() const;
    int GetCount() const;
    const std::vector<WeaponKind>& GetWeapons() const;

private:
    std::vector<WeaponKind> m_weapons;
    int m_heldIndex = 0;
};
