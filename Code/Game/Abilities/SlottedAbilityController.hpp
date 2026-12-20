#pragma once

#include <array>
#include <optional>

#include "Engine/Math/Vec2.hpp"
#include "Game/Abilities/AbilityLoadout.hpp"
#include "Game/Input/ButtonState.hpp"
#include "Game/Weapons/WeaponKind.hpp"

struct PlayerCommand;
class CombatSystem;
class SkillBook;
class WeaponMastery;

struct AbilityContext
{
    WeaponKind m_weapon;
    Vec2 m_origin;
    Vec2 m_aimDirection;
    const AbilityLoadout& m_loadout;
    SkillBook& m_skills;
    WeaponMastery& m_mastery;
    CombatSystem& m_combat;
};

// What an ability did that the player has to apply to itself.
struct AbilityResults
{
    float m_healing = 0.f;
};

//-----------------------------------------------------------------------------------------
// Fires whatever is equipped on right click, Q, E and R: instantly on press, or, for an
// ability with a charge time, on release once charged. Each ability has its own cooldown.
// Sprint lives on the movement slot and is handled by the player's movement instead.
//-----------------------------------------------------------------------------------------
class SlottedAbilityController
{
public:
    AbilityResults Tick(const PlayerCommand& command, float seconds, const AbilityContext& context);

    // 1 the moment it is used, falling to 0 when it is ready again.
    float GetCooldownFraction(SkillId skill) const;
    float GetChargeFraction() const;

private:
    void TickSlot(AbilitySlot slot, const ButtonState& button, float seconds,
                  const AbilityContext& context, AbilityResults& results);
    void Activate(SkillId skill, const AbilityContext& context, AbilityResults& results);

    static void PerformHeavyAttack(const AbilityContext& context);
    static void PerformWhirlwind(const AbilityContext& context);
    static void PerformShockwave(const AbilityContext& context);
    static float GetSecondWindHealing(const AbilityContext& context);

    std::array<float, SKILL_COUNT> m_cooldownSeconds = {};
    std::optional<AbilitySlot> m_chargingSlot;
    SkillId m_chargingSkill = SkillId::HeavyAttack;
    float m_chargedSeconds = 0.f;
};
