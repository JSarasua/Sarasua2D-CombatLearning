#include "Game/Player/Player.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Input/PlayerCommand.hpp"
#include "Game/Learning/SkillLearning.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
Player::Player(WeaponKind startingWeapon)
    : m_weapons(startingWeapon)
{
}

//-----------------------------------------------------------------------------------------
void Player::Tick(const PlayerCommand& command, float seconds, CombatSystem& combat)
{
    m_invulnerableSeconds = Max(0.f, m_invulnerableSeconds - seconds);
    m_recorder.Update(seconds);

    TickWeaponSwap(command);
    TickMovement(command, seconds);
    TickAim(command);

    const bool isMoving = command.moveDirection != Vec2::ZERO;
    const AttackContext attackContext{m_weapons.GetHeld(), m_position, m_aimDirection, isMoving,
                                      m_recorder, m_skills, m_mastery, combat};
    m_primaryAttack.Tick(command.GetSlotButton(AbilitySlot::PrimaryAttack), seconds,
                         attackContext);

    const AbilityContext abilityContext{m_weapons.GetHeld(), m_position, m_aimDirection,
                                        m_loadout, m_skills, m_mastery, combat};
    const AbilityResults results = m_slottedAbilities.Tick(command, seconds, abilityContext);
    m_health = Min(MAX_HEALTH, m_health + results.m_healing);
}

//-----------------------------------------------------------------------------------------
void Player::NoteSurrounded(float seconds)
{
    m_recorder.Record(ActionKind::SurroundedSeconds, seconds);
}

//-----------------------------------------------------------------------------------------
std::vector<SkillId> Player::TryLearnSkills(RandomNumberGenerator& rng)
{
    const std::vector<SkillId> learned = SkillLearning::LearnFromHabits(m_recorder, m_skills, rng);
    for (SkillId skill : learned)
    {
        m_loadout.TryEquipInOpenSlot(skill);
    }
    return learned;
}

//-----------------------------------------------------------------------------------------
void Player::TakeContactDamage(float damage)
{
    if (m_invulnerableSeconds > 0.f || IsDead()) return;
    m_health = Max(0.f, m_health - damage);
    m_recorder.Record(ActionKind::DamageTaken, damage);
    m_invulnerableSeconds = INVULNERABLE_SECONDS_AFTER_HIT;
}

//-----------------------------------------------------------------------------------------
void Player::PickUpWeapon(WeaponKind weapon)
{
    m_weapons.Add(weapon);
}

//-----------------------------------------------------------------------------------------
const Vec2& Player::GetPosition() const
{
    return m_position;
}

//-----------------------------------------------------------------------------------------
Disc2 Player::GetBody() const
{
    return Disc2(m_position, RADIUS);
}

//-----------------------------------------------------------------------------------------
float Player::GetHealth() const
{
    return m_health;
}

//-----------------------------------------------------------------------------------------
float Player::GetMaxHealth() const
{
    return MAX_HEALTH;
}

//-----------------------------------------------------------------------------------------
bool Player::IsDead() const
{
    return m_health <= 0.f;
}

//-----------------------------------------------------------------------------------------
bool Player::IsSprinting() const
{
    return m_isSprinting;
}

//-----------------------------------------------------------------------------------------
const WeaponInventory& Player::GetWeapons() const
{
    return m_weapons;
}

//-----------------------------------------------------------------------------------------
const ActionRecorder& Player::GetRecorder() const
{
    return m_recorder;
}

//-----------------------------------------------------------------------------------------
const SkillBook& Player::GetSkills() const
{
    return m_skills;
}

//-----------------------------------------------------------------------------------------
const WeaponMastery& Player::GetMastery() const
{
    return m_mastery;
}

//-----------------------------------------------------------------------------------------
const AbilityLoadout& Player::GetLoadout() const
{
    return m_loadout;
}

//-----------------------------------------------------------------------------------------
const PrimaryAttackController& Player::GetPrimaryAttack() const
{
    return m_primaryAttack;
}

//-----------------------------------------------------------------------------------------
const SlottedAbilityController& Player::GetSlottedAbilities() const
{
    return m_slottedAbilities;
}

//-----------------------------------------------------------------------------------------
void Player::Render() const
{
    const WeaponDefinition& weapon = WeaponDefinition::Get(m_weapons.GetHeld());
    const bool isFlashing = m_invulnerableSeconds > 0.f &&
                            static_cast<int>(m_invulnerableSeconds * 20.f) % 2 == 0;
    const Rgba8 bodyColor = isFlashing ? Rgba8::WHITE : Rgba8::FromHex(0x4A9CFFFF);

    if (m_isSprinting)
    {
        g_theRenderer->DrawDisc(Disc2(m_position, RADIUS + 6.f),
                                Rgba8::FromHex(0x4A9CFF50));
    }
    g_theRenderer->DrawDisc(GetBody(), bodyColor);
    g_theRenderer->DrawLine(m_position, m_position + m_aimDirection * (RADIUS + 14.f),
                            weapon.m_color, 5.f);

    const float charge = m_slottedAbilities.GetChargeFraction();
    if (charge > 0.f)
    {
        const Rgba8 chargeColor = charge >= 1.f ? Rgba8::YELLOW : weapon.m_color;
        g_theRenderer->DrawDiscOutline(Disc2(m_position, RADIUS + 4.f + 18.f * charge),
                                       chargeColor, 3.f, 32);
    }
}

//-----------------------------------------------------------------------------------------
void Player::TickWeaponSwap(const PlayerCommand& command)
{
    if (command.weaponScrollSteps == 0 || m_weapons.GetCount() < 2) return;
    m_weapons.CycleBy(-command.weaponScrollSteps);
    m_recorder.Record(ActionKind::WeaponSwaps);
}

//-----------------------------------------------------------------------------------------
void Player::TickMovement(const PlayerCommand& command, float seconds)
{
    const bool isMoving = command.moveDirection != Vec2::ZERO;
    const ButtonState& movementButton = command.GetSlotButton(AbilitySlot::Movement);
    const bool hasSprint = m_loadout.IsEquippedIn(SkillId::Sprint, AbilitySlot::Movement);
    m_isSprinting = hasSprint && movementButton.isDown && isMoving;

    float speed = WALK_SPEED;
    if (m_isSprinting)
    {
        const float sprintBonus = (SPRINT_SPEED_MULTIPLIER - 1.f) *
                                  m_skills.GetPowerMultiplier(SkillId::Sprint);
        speed *= 1.f + sprintBonus;
        m_recorder.Record(ActionKind::SprintingSeconds, seconds);
        RecordSprintUses(seconds);
    }

    if (isMoving) m_recorder.Record(ActionKind::MovingSeconds, seconds);
    m_position += command.moveDirection * (speed * seconds);
}

//-----------------------------------------------------------------------------------------
void Player::RecordSprintUses(float seconds)
{
    m_sprintSecondsTowardNextUse += seconds;
    while (m_sprintSecondsTowardNextUse >= SPRINT_SECONDS_PER_USE)
    {
        m_sprintSecondsTowardNextUse -= SPRINT_SECONDS_PER_USE;
        m_skills.RecordUse(SkillId::Sprint);
    }
}

//-----------------------------------------------------------------------------------------
void Player::TickAim(const PlayerCommand& command)
{
    const Vec2 towardAim = command.aimWorldPosition - m_position;
    if (towardAim.GetLengthSquared() > 1.f) m_aimDirection = towardAim.GetNormalized();
}
