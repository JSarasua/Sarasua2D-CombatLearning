#pragma once

#include <vector>

#include "Engine/Math/Disc2.hpp"
#include "Game/Abilities/FollowUpWindow.hpp"
#include "Game/Abilities/WeaponLoadouts.hpp"
#include "Game/Abilities/SlottedAbilityController.hpp"
#include "Game/Combat/DamageLedger.hpp"
#include "Game/Learning/ActionRecorder.hpp"
#include "Game/Learning/SkillBook.hpp"
#include "Game/Learning/WeaponMastery.hpp"
#include "Game/Player/ArcaneShield.hpp"
#include "Game/Player/PrimaryAttackController.hpp"
#include "Game/Player/RotationResources.hpp"
#include "Game/Run/CombatStyle.hpp"
#include "Game/Weapons/HeldWeapon.hpp"

struct PlayerCommand;
class CombatSystem;
class HitTally;
class RandomNumberGenerator;

//-----------------------------------------------------------------------------------------
// The player character, and everything that is theirs: weapons, what they have been doing,
// what they have learned from it, and which button does what.
//-----------------------------------------------------------------------------------------
class Player
{
public:
    Player(WeaponKind startingWeapon, const Vec2& startPosition, CombatStyle style);

    void Tick(const PlayerCommand& command, float seconds, CombatSystem& combat);
    std::vector<SkillId> TryLearnSkills(RandomNumberGenerator& rng);
    // For trying things out: every skill at once, each equipped where it fits.
    void LearnEverything();
    void NoteSurrounded(float seconds);
    void NoteCloseCall(float seconds);
    void RecordAction(ActionKind kind, float amount);
    void RecordSkillUse(SkillId skill);
    void PlaceAt(const Vec2& position);
    // Back on their feet after being downed, with this much of their health.
    void Revive(float healthFraction);

    // Changes the held weapon's loadout. Only a learned skill can be equipped.
    bool TryEquip(SkillId skill, AbilitySlot slot);
    void Unequip(AbilitySlot slot);

    // Returns the damage a reflecting shield sends back at whatever hit it.
    float TakeContactDamage(float damage);
    // Returns the upgrade it replaced, if any.
    std::optional<WeaponUpgradeId> TakeUpgrade(WeaponUpgradeId upgrade);

    const Vec2& GetPosition() const;
    Disc2 GetBody() const;
    float GetHealth() const;
    float GetMaxHealth() const;
    bool IsDead() const;
    bool IsUntouchable() const;

    const HeldWeapon& GetWeapon() const;
    const ActionRecorder& GetRecorder() const;
    const SkillBook& GetSkills() const;
    const WeaponMastery& GetMastery() const;
    // The held weapon's.
    const AbilityLoadout& GetLoadout() const;
    const FollowUpWindow& GetFollowUp() const;
    const PrimaryAttackController& GetPrimaryAttack() const;
    const SlottedAbilityController& GetSlottedAbilities() const;
    // Every hit this run, added up by skill and by each weapon's basic attack.
    const DamageLedger& GetDamageDone() const;
    const RotationResources& GetRotation() const;
    CombatStyle GetCombatStyle() const;
    // From an ability or from holding attack with a weapon that spins.
    bool IsSpinning() const;

    // Each player in a party has their own color.
    void Render(const Rgba8& color) const;

private:
    void RenderCastBar() const;
    void TickMovement(const PlayerCommand& command, float seconds);
    void TickAim(const PlayerCommand& command);
    void LearnFromHits(const HitTally& tally, bool areWardsUp, bool isMoving, float seconds);
    void LearnRotationKit();

    // How much sooner every ability is ready for each basic attack that lands.
    static constexpr float COOLDOWN_SECONDS_PER_BASIC_HIT = 0.15f;

    static constexpr float RADIUS = 16.f;
    static constexpr float MAX_HEALTH = 100.f;
    static constexpr float WALK_SPEED = 220.f;
    static constexpr float SPINNING_WALK_FRACTION = 0.7f;
    static constexpr float INVULNERABLE_SECONDS_AFTER_HIT = 0.6f;
    static constexpr float INVULNERABLE_SECONDS_AFTER_REVIVE = 2.f;

    CombatStyle m_combatStyle = CombatStyle::LearnByUse;
    Vec2 m_position;
    Vec2 m_aimDirection = Vec2::RIGHT;
    float m_health = MAX_HEALTH;
    float m_invulnerableSeconds = 0.f;

    HeldWeapon m_weapon;
    ActionRecorder m_recorder;
    SkillBook m_skills;
    WeaponMastery m_mastery;
    WeaponLoadouts m_loadouts;
    FollowUpWindow m_followUp;
    PrimaryAttackController m_primaryAttack;
    SlottedAbilityController m_slottedAbilities;
    ArcaneShield m_shield;
    RotationResources m_rotation;
    DamageLedger m_damageDone;
};
