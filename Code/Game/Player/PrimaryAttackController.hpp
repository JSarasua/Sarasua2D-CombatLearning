#pragma once

#include "Engine/Math/Vec2.hpp"
#include "Game/Combat/AttackModifiers.hpp"
#include "Game/Input/ButtonState.hpp"
#include "Game/Weapons/WeaponKind.hpp"

class ActionRecorder;
class CombatSystem;
class SkillBook;
class WeaponMastery;

struct AttackContext
{
    WeaponKind m_weapon;
    Vec2 m_origin;
    Vec2 m_aimDirection;
    ActionRecorder& m_recorder;
    SkillBook& m_skills;
    WeaponMastery& m_mastery;
    CombatSystem& m_combat;
};

//-----------------------------------------------------------------------------------------
// Everything the left mouse button does.
//
// A click attacks, or is remembered and attacks as soon as the weapon is ready. Holding the
// button repeats the basic attack, until Heavy Attack is learned; after that, holding charges
// it and releasing lets it go. Clicks that land soon after the previous attack chain into the
// combo skills the player knows.
//-----------------------------------------------------------------------------------------
class PrimaryAttackController
{
public:
    void Tick(const ButtonState& button, float seconds, const AttackContext& context);

    float GetHeavyChargeFraction() const;
    int GetComboStep() const;

private:
    void OnPressed(const AttackContext& context);
    void OnHeld(float seconds, const AttackContext& context);
    void OnReleased(const AttackContext& context);

    void PerformBasicAttack(const AttackContext& context, bool canChainCombo);
    void PerformHeavyAttack(const AttackContext& context);
    void ApplyNextComboStep(const AttackContext& context, AttackModifiers& modifiers);

    static constexpr float RAPID_CLICK_WINDOW_SECONDS = 0.45f;
    static constexpr float HOLD_STARTS_AFTER_SECONDS = 0.3f;
    static constexpr float HEAVY_CHARGE_SECONDS = 0.7f;
    static constexpr float COMBO_GRACE_SECONDS = 0.35f;

    float m_cooldownSeconds = 0.f;
    float m_secondsSinceLastClick = 1000.f;
    float m_secondsSinceLastAttack = 1000.f;
    float m_heldSeconds = 0.f;
    bool m_isChargingHeavy = false;
    bool m_hasBufferedClick = false;
    int m_comboStep = 0;
};
