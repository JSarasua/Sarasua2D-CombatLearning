#pragma once

#include <array>
#include <optional>

#include "Engine/Math/Vec2.hpp"
#include "Game/Abilities/AbilityLoadout.hpp"
#include "Game/Input/ButtonState.hpp"
#include "Game/Run/CombatStyle.hpp"
#include "Game/Weapons/WeaponKind.hpp"

struct PlayerCommand;
class ActionRecorder;
class CombatSystem;
class FollowUpWindow;
class RotationResources;
class SkillBook;
class WeaponMastery;

struct AbilityContext
{
    WeaponKind m_weapon;
    Vec2 m_origin;
    Vec2 m_aimDirection;
    Vec2 m_aimPoint;
    Vec2 m_moveDirection;
    float m_walkSpeed;
    const AbilityLoadout& m_loadout;
    ActionRecorder& m_recorder;
    SkillBook& m_skills;
    WeaponMastery& m_mastery;
    CombatSystem& m_combat;
    FollowUpWindow& m_followUp;
    RotationResources& m_rotation;
};

// What an ability did that the player has to apply to itself.
struct AbilityResults
{
    float m_healing = 0.f;
    float m_shieldAmount = 0.f;
    float m_shieldSeconds = 0.f;
};

//-----------------------------------------------------------------------------------------
// Fires whatever is equipped on right click, Q, E, R and shift: on press; or, for an ability
// with a charge time, the moment the charge is full; or, for one with a cast time, that long
// after the press. A spin lasts while its button is held. Each ability has its own cooldown,
// which shortens as the ability levels up. In the Rotation style every ability but a dash or
// roll also starts a short global cooldown that holds back all the others, so they come one at
// a time. While casting nothing else can be used, and a dash or roll cancels the cast. A dash,
// roll, leap or rush is a burst of movement the player reads back while it lasts.
//-----------------------------------------------------------------------------------------
class SlottedAbilityController
{
public:
    static constexpr float GLOBAL_COOLDOWN_SECONDS = 1.f;
    static constexpr float CASTING_WALK_FRACTION = 0.4f;

    explicit SlottedAbilityController(CombatStyle style);

    AbilityResults Tick(const PlayerCommand& command, float seconds, const AbilityContext& context);

    // Basic attacks that land buy back time on every ability.
    void ShortenCooldowns(float seconds);
    void ResetCooldown(SkillId skill);

    // Off cooldown (its own and the global one), not held back by a cast, and the Rotation
    // style's resources allow it.
    bool IsUsable(SkillId skill, const RotationResources& rotation) const;

    // 1 the moment it is used, falling to 0 when it is ready again; the global cooldown counts.
    float GetCooldownFraction(SkillId skill) const;
    float GetChargeFraction() const;

    bool IsCasting() const;
    std::optional<SkillId> GetCastingSkill() const;
    // 0 when the cast starts, 1 when it fires.
    float GetCastFraction() const;

    bool IsMovementBurstActive() const;
    Vec2 GetMovementBurstVelocity() const;
    // Rolling, leaping or rushing: nothing can hurt the player.
    bool IsUntouchable() const;
    bool IsSpinning() const;

private:
    struct Cast
    {
        SkillId m_skill = SkillId::Dash;
        AbilitySlot m_slot = AbilitySlot::Q;
        float m_elapsedSeconds = 0.f;
    };

    struct MovementBurst
    {
        SkillEffect m_effect = SkillEffect::Dash;
        Vec2 m_velocity;
        float m_secondsLeft = 0.f;
    };

    void TickSlot(AbilitySlot slot, const ButtonState& button, float seconds,
                  const AbilityContext& context, AbilityResults& results);
    void Activate(SkillId skill, const AbilityContext& context, AbilityResults& results);
    void StartCast(SkillId skill, AbilitySlot slot, const AbilityContext& context);
    void TickCast(float seconds, const AbilityContext& context, AbilityResults& results);
    void StartGlobalCooldown(const SkillDefinition& skill, const AbilityContext& context);
    bool IsOnGlobalCooldown(const SkillDefinition& skill) const;
    static bool IsMovementAbility(const SkillDefinition& skill);
    void StartMovementBurst(const SkillDefinition& skill, const AbilityContext& context);
    void StartMovementBurst(SkillEffect effect, const Vec2& velocity, float seconds);
    void TickSpin(AbilitySlot slot, SkillId skill, const ButtonState& button, const AbilityContext& context);
    void StartSpin(const SkillDefinition& skill, AbilitySlot slot, const AbilityContext& context);
    void StartCooldown(const SkillDefinition& skill, const SkillBook& skills);
    void LeapAndSlam(const SkillDefinition& skill, const AbilityContext& context);
    void RushThrough(const SkillDefinition& skill, const AbilityContext& context);
    // Where an ability aimed at a spot lands: the aim point, but no further than its range.
    static Vec2 GetTargetInRange(const SkillDefinition& skill, const AbilityContext& context);
    static void CallDownMeteor(const SkillDefinition& skill, const AbilityContext& context);

    static void PerformWeaponAttack(const SkillDefinition& skill, const AbilityContext& context);
    static void LaunchWave(const SkillDefinition& skill, const AbilityContext& context);
    static void RaiseWards(const SkillDefinition& skill, const AbilityContext& context);
    static void CastFrostNova(const SkillDefinition& skill, const AbilityContext& context);
    // The held weapon's damage, as mastery has grown it, times the skill's level.
    static float GetStrikeDamage(const SkillDefinition& skill, const AbilityContext& context);
    static float GetCooldownSeconds(const SkillDefinition& skill, const SkillBook& skills);

    bool m_hasGlobalCooldown = false;
    float m_globalCooldownSeconds = 0.f;
    float m_fullGlobalCooldownSeconds = GLOBAL_COOLDOWN_SECONDS;
    std::optional<Cast> m_cast;
    std::array<float, SKILL_COUNT> m_cooldownSeconds = {};
    std::array<float, SKILL_COUNT> m_fullCooldownSeconds = {};
    std::optional<AbilitySlot> m_chargingSlot;
    SkillId m_chargingSkill = SkillId::Dash;
    float m_chargedSeconds = 0.f;
    std::optional<MovementBurst> m_movementBurst;
    std::optional<AbilitySlot> m_spinningSlot;
};
