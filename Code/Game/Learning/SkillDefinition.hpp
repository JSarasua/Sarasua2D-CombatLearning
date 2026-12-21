#pragma once

#include <optional>
#include <vector>

#include "Game/Abilities/AbilitySlot.hpp"
#include "Game/Combat/AttackModifiers.hpp"
#include "Game/Learning/ActionKind.hpp"
#include "Game/Weapons/WeaponKind.hpp"

enum class SkillId : int
{
    Dash,
    Roll,
    DashStrike,
    RollStrike,
    Whirlwind,
    Shockwave,
    SecondWind,

    GreatswordHeavy,
    GreatswordCleave,
    GreatswordRush,

    ShortswordHeavy,
    ShortswordFlurry,
    ShortswordDance,

    BowHeavy,
    BowVolley,
    BowQuickdraw,

    StaffHeavy,
    StaffBarrage,
    StaffNova,
    OrbitingWards,
    ArcaneShield,
    FrostNova,

    MoreWards,
    SwiftWards,
    ReflectingShield,
    WideShockwave,

    Lockpicking,
    Strength,

    PowerStrike,
    Finisher,
    Opportunity,
    BattleFury,

    Count
};

constexpr int SKILL_COUNT = static_cast<int>(SkillId::Count);

enum class SkillKind
{
    SlottedAbility,  // lives on a button
    Combo,           // the hits after the first in a chain of basic attacks
    FollowUp,        // changes the next attack after something else happens
    Passive,         // always on
    Trait,           // always on; changes how m_prerequisite, an ability, works
};

enum class SkillEffect
{
    None,
    WeaponAttack,  // an attack with the held weapon, shaped by m_attack
    TravellingWave,  // rolls forward from the player, hitting everything in its path
    Heal,
    OrbitingWards,
    ArcaneShield,
    FrostNova,       // a burst around the player that also slows
    CallMeteor,      // a blast that falls on the aimed spot after a moment
    LeapSlam,        // leap to the aimed spot, untouchable, and slam down, stunning
    BladeRush,       // dash through enemies, untouchable, cutting everything on the way
    Whirlwind,       // spin while the button is held, striking all around
    BattleFury,      // for a while, hit harder and faster and build Momentum twice as fast
    Dash,
    Roll,
    FasterLockpicking,
    BreakWalls,
};

// Which combo a chain uses is decided by whether the player is moving when it starts.
enum class ComboStance
{
    Standing,
    Moving,
};

//-----------------------------------------------------------------------------------------
// One learnable skill: what it does, and the habit that teaches it.
//
// A skill becomes possible to learn once its habit reaches half of m_habitScoreToLearn, gets
// likelier as the habit grows, and is certain at the full score. A skill with m_weapon is
// learned only from habits with that weapon and works only while it is held. Every number
// in the table is a placeholder to tune by playing.
//-----------------------------------------------------------------------------------------
struct SkillDefinition
{
    static const SkillDefinition& Get(SkillId id);

    // The combo of this weapon and stance, if there is one.
    static std::optional<SkillId> FindCombo(WeaponKind weapon, ComboStance stance);

    SkillId m_id = SkillId::Dash;
    const char* m_name = "";
    const char* m_description = "";
    // A few words for a list; the description is for a closer look.
    const char* m_summary = "";
    SkillKind m_kind = SkillKind::SlottedAbility;
    std::optional<WeaponKind> m_weapon;
    bool m_isMovementOnly = false;

    ActionKind m_learnedFrom = ActionKind::MovingSeconds;
    float m_habitScoreToLearn = 0.f;
    std::optional<SkillId> m_prerequisite;
    // Part of the Rotation style's fixed kit: given at the start of such a run, never learned.
    bool m_isRotationKit = false;

    // Slotted abilities.
    AbilitySlot m_preferredSlot = AbilitySlot::Count;
    SkillEffect m_effect = SkillEffect::None;
    float m_cooldownSeconds = 0.f;
    float m_chargeSeconds = 0.f;  // 0 fires on press; otherwise hold until charged
    float m_castSeconds = 0.f;    // 0 fires on press; otherwise press once, and it fires this much later
    // The Rotation style's resources: Momentum gained, whether all of it is spent (and needed
    // to use the ability at all), and whether it can only be used during an Opportunity.
    int m_momentumGained = 0;
    bool m_spendsMomentum = false;
    bool m_needsOpportunity = false;
    // Healing, burst speed, lockpick speed, damage shielded, or, for an ability that strikes,
    // its damage as a multiple of the held weapon's.
    float m_effectAmount = 0.f;
    // How long a dash, roll, leap, ward, shield or chill lasts, how long a meteor takes to
    // fall, or the longest a spin can be held.
    float m_effectSeconds = 0.f;
    float m_effectRadius = 0.f;   // a burst's radius, or how far from the player wards circle
    float m_effectRange = 0.f;    // how far a wave rolls, a leap or rush goes, or a meteor can be cast
    float m_effectWidth = 0.f;    // how wide a wave is at the end of its roll, or a rush cuts
    int m_effectCount = 0;        // how many wards

    // The attack a WeaponAttack ability or a FollowUp makes.
    AttackModifiers m_attack;

    // Combos: one entry per hit after the first. Each skill level unlocks one more.
    std::vector<AttackModifiers> m_comboFollowUps;
    ComboStance m_comboStance = ComboStance::Standing;
};
