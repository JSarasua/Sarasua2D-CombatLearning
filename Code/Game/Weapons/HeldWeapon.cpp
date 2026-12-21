#include "Game/Weapons/HeldWeapon.hpp"

#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
HeldWeapon::HeldWeapon(WeaponKind kind)
    : m_kind(kind)
{
}

//-----------------------------------------------------------------------------------------
WeaponKind HeldWeapon::GetKind() const
{
    return m_kind;
}

//-----------------------------------------------------------------------------------------
const WeaponDefinition& HeldWeapon::GetDefinition() const
{
    return WeaponDefinition::Get(m_kind);
}

//-----------------------------------------------------------------------------------------
std::optional<WeaponUpgradeId> HeldWeapon::GetUpgrade() const
{
    return m_upgrade;
}

//-----------------------------------------------------------------------------------------
const char* HeldWeapon::GetName() const
{
    return m_upgrade ? WeaponUpgrade::Get(*m_upgrade).m_name : GetDefinition().m_name;
}

//-----------------------------------------------------------------------------------------
bool HeldWeapon::CanTake(WeaponUpgradeId upgrade) const
{
    return WeaponUpgrade::Get(upgrade).m_weapon == m_kind && m_upgrade != upgrade;
}

//-----------------------------------------------------------------------------------------
std::optional<WeaponUpgradeId> HeldWeapon::Take(WeaponUpgradeId upgrade)
{
    const std::optional<WeaponUpgradeId> replaced = m_upgrade;
    m_upgrade = upgrade;
    return replaced;
}

//-----------------------------------------------------------------------------------------
AttackModifiers HeldWeapon::GetBasicAttackModifiers() const
{
    return m_upgrade ? WeaponUpgrade::Get(*m_upgrade).m_basicAttack : AttackModifiers();
}

//-----------------------------------------------------------------------------------------
bool HeldWeapon::SpinsWhileHeld() const
{
    return m_upgrade && WeaponUpgrade::Get(*m_upgrade).m_spinsWhileHeld;
}
