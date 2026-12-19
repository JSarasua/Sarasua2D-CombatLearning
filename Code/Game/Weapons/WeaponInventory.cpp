#include "Game/Weapons/WeaponInventory.hpp"

#include <algorithm>

//-----------------------------------------------------------------------------------------
WeaponInventory::WeaponInventory(WeaponKind startingWeapon)
    : m_weapons{startingWeapon}
{
}

//-----------------------------------------------------------------------------------------
bool WeaponInventory::Has(WeaponKind kind) const
{
    return std::find(m_weapons.begin(), m_weapons.end(), kind) != m_weapons.end();
}

//-----------------------------------------------------------------------------------------
bool WeaponInventory::HasEveryWeapon() const
{
    return GetCount() == WEAPON_KIND_COUNT;
}

//-----------------------------------------------------------------------------------------
void WeaponInventory::Add(WeaponKind kind)
{
    if (!Has(kind)) m_weapons.push_back(kind);
}

//-----------------------------------------------------------------------------------------
void WeaponInventory::CycleBy(int steps)
{
    const int count = GetCount();
    m_heldIndex = ((m_heldIndex + steps) % count + count) % count;
}

//-----------------------------------------------------------------------------------------
WeaponKind WeaponInventory::GetHeld() const
{
    return m_weapons[m_heldIndex];
}

//-----------------------------------------------------------------------------------------
int WeaponInventory::GetHeldIndex() const
{
    return m_heldIndex;
}

//-----------------------------------------------------------------------------------------
int WeaponInventory::GetCount() const
{
    return static_cast<int>(m_weapons.size());
}

//-----------------------------------------------------------------------------------------
const std::vector<WeaponKind>& WeaponInventory::GetWeapons() const
{
    return m_weapons;
}
