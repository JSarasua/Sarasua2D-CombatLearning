#pragma once

#include "Engine/Core/Rgba8.hpp"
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
    bool m_isMoving;
    ActionRecorder& m_recorder;
    SkillBook& m_skills;
    WeaponMastery& m_mastery;
    CombatSystem& m_combat;
};

//-----------------------------------------------------------------------------------------
// Everything the left mouse button does.
//
// A click attacks, or is remembered and attacks as soon as the weapon is ready. Holding the
// button keeps attacking. Each attack that follows soon after the last continues the chain,
// so once the combo skills are learned, clicking or holding both walk through the combo.
//-----------------------------------------------------------------------------------------
class PrimaryAttackController
{
public:
    void Tick(const ButtonState& button, float seconds, const AttackContext& context);

    int GetComboStep() const;

    static Rgba8 GetComboStepColor(int comboStep);

private:
    void OnPressed(const AttackContext& context);
    void OnHeld(float seconds, const AttackContext& context);

    void PerformBasicAttack(const AttackContext& context);
    void ApplyNextComboStep(const AttackContext& context, AttackModifiers& modifiers);

    static constexpr float RAPID_CLICK_WINDOW_SECONDS = 0.45f;
    static constexpr float HOLD_STARTS_AFTER_SECONDS = 0.3f;
    static constexpr float COMBO_GRACE_SECONDS = 0.35f;

    float m_cooldownSeconds = 0.f;
    float m_secondsSinceLastClick = 1000.f;
    float m_secondsSinceLastAttack = 1000.f;
    float m_heldSeconds = 0.f;
    bool m_hasBufferedClick = false;
    int m_comboStep = 0;
};
