#pragma once

#include <optional>

#include "Engine/Math/Vec2.hpp"
#include "Game/Combat/AttackModifiers.hpp"
#include "Game/Input/ButtonState.hpp"
#include "Game/Learning/SkillDefinition.hpp"
#include "Game/Weapons/WeaponKind.hpp"

class ActionRecorder;
class CombatSystem;
class FollowUpWindow;
class RotationResources;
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
    FollowUpWindow& m_followUp;
    const RotationResources& m_rotation;
};

//-----------------------------------------------------------------------------------------
// Everything the left mouse button does.
//
// A click attacks, or is remembered and attacks as soon as the weapon is ready. Holding the
// button keeps attacking. An attack that follows soon after the last continues the chain.
// Whether you were moving when a chain started picks which of the weapon's two combos it
// uses; once that combo is learned, each hit after the first takes its next step, until the
// steps its level has unlocked run out and the chain starts over.
//-----------------------------------------------------------------------------------------
class PrimaryAttackController
{
public:
    void Tick(const ButtonState& button, float seconds, const AttackContext& context);

    // 0 for a chain's first hit, 1 for the combo's second, and so on.
    int GetComboStep() const;

private:
    void OnPressed(const AttackContext& context);
    void OnHeld(float seconds, const AttackContext& context);

    void PerformBasicAttack(const AttackContext& context);
    AttackModifiers TakeNextComboStep(const AttackContext& context);
    void StartNewChain(const AttackContext& context);

    static int GetUnlockedComboSteps(SkillId combo, const SkillBook& skills);

    static constexpr float HOLD_STARTS_AFTER_SECONDS = 0.3f;
    static constexpr float COMBO_GRACE_SECONDS = 0.35f;

    float m_cooldownSeconds = 0.f;
    float m_lastCooldownSeconds = 0.f;
    float m_secondsSinceLastAttack = 1000.f;
    float m_heldSeconds = 0.f;
    bool m_hasBufferedClick = false;

    int m_comboStep = 0;
    std::optional<SkillId> m_creditedCombo;
    ComboStance m_chainStance = ComboStance::Standing;
    std::optional<WeaponKind> m_chainWeapon;
};
