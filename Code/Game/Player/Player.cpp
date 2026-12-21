#include "Game/Player/Player.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Combat/CombatSystem.hpp"
#include "Game/Input/PlayerCommand.hpp"
#include "Game/Learning/SkillLearning.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
Player::Player(WeaponKind startingWeapon, const Vec2& startPosition, CombatStyle style)
    : m_combatStyle(style)
    , m_position(startPosition)
    , m_weapons(startingWeapon)
    , m_slottedAbilities(style)
{
    if (style == CombatStyle::Rotation) LearnRotationKit();
}

//-----------------------------------------------------------------------------------------
void Player::LearnRotationKit()
{
    for (SkillId skill : {SkillId::PowerStrike, SkillId::Finisher, SkillId::Opportunity, SkillId::BattleFury})
    {
        m_skills.Learn(skill);
        m_loadouts.EquipNewlyLearned(skill);
    }
}

//-----------------------------------------------------------------------------------------
void Player::Tick(const PlayerCommand& command, float seconds, CombatSystem& combat)
{
    m_invulnerableSeconds = Max(0.f, m_invulnerableSeconds - seconds);
    m_recorder.Update(seconds);
    m_followUp.Tick(seconds);
    m_shield.Tick(seconds);
    m_rotation.Tick(seconds);

    const bool isMoving = command.moveDirection != Vec2::ZERO;
    LearnFromHits(combat.TakeHitTally(), combat.AreWardsUp(), isMoving, seconds);

    TickWeaponSwap(command);
    TickAim(command);

    const WeaponKind weapon = m_weapons.GetHeld();
    const AbilityContext abilityContext{weapon,           m_position, m_aimDirection, command.aimWorldPosition,
                                        command.moveDirection, WALK_SPEED, GetLoadout(),
                                        m_recorder,       m_skills,   m_mastery,
                                        combat,           m_followUp, m_rotation};
    const AbilityResults results = m_slottedAbilities.Tick(command, seconds, abilityContext);
    m_health = Min(MAX_HEALTH, m_health + results.m_healing);
    if (results.m_shieldAmount > 0.f) m_shield.Raise(results.m_shieldAmount, results.m_shieldSeconds);

    TickMovement(command, seconds);
    combat.FollowPlayerTo(m_position);

    if (m_slottedAbilities.IsSpinning() || m_slottedAbilities.IsCasting()) return;
    const AttackContext attackContext{weapon,   m_position, m_aimDirection, isMoving, m_recorder,
                                      m_skills, m_mastery,  combat,         m_followUp, m_rotation};
    m_primaryAttack.Tick(command.GetSlotButton(AbilitySlot::PrimaryAttack), seconds,
                         attackContext);
}

//-----------------------------------------------------------------------------------------
void Player::RecordAction(ActionKind kind, float amount)
{
    m_recorder.Record(kind, amount);
}

//-----------------------------------------------------------------------------------------
void Player::RecordSkillUse(SkillId skill)
{
    m_skills.RecordUse(skill);
}

//-----------------------------------------------------------------------------------------
void Player::PlaceAt(const Vec2& position)
{
    m_position = position;
}

//-----------------------------------------------------------------------------------------
void Player::Revive(float healthFraction)
{
    m_health = MAX_HEALTH * healthFraction;
    m_invulnerableSeconds = INVULNERABLE_SECONDS_AFTER_REVIVE;
}

//-----------------------------------------------------------------------------------------
bool Player::TryEquip(SkillId skill, AbilitySlot slot)
{
    if (!m_skills.Knows(skill)) return false;
    return m_loadouts.TryEquip(m_weapons.GetHeld(), skill, slot);
}

//-----------------------------------------------------------------------------------------
void Player::Unequip(AbilitySlot slot)
{
    m_loadouts.Unequip(m_weapons.GetHeld(), slot);
}

//-----------------------------------------------------------------------------------------
void Player::NoteSurrounded(float seconds)
{
    m_recorder.Record(ActionKind::SurroundedSeconds, seconds, m_weapons.GetHeld());
}

//-----------------------------------------------------------------------------------------
void Player::NoteCloseCall(float seconds)
{
    m_recorder.Record(ActionKind::CloseCallSeconds, seconds, m_weapons.GetHeld());
}

//-----------------------------------------------------------------------------------------
std::vector<SkillId> Player::TryLearnSkills(RandomNumberGenerator& rng)
{
    const std::vector<SkillId> learned = SkillLearning::LearnFromHabits(m_recorder, m_skills, rng);
    for (SkillId skill : learned)
    {
        m_loadouts.EquipNewlyLearned(skill);
    }
    return learned;
}

//-----------------------------------------------------------------------------------------
void Player::LearnEverything()
{
    for (int index = 0; index < SKILL_COUNT; ++index)
    {
        const SkillId skill = static_cast<SkillId>(index);
        if (m_skills.Knows(skill) || SkillDefinition::Get(skill).m_isRotationKit) continue;
        m_skills.Learn(skill);
        m_loadouts.EquipNewlyLearned(skill);
    }
}

//-----------------------------------------------------------------------------------------
float Player::TakeContactDamage(float damage)
{
    if (m_invulnerableSeconds > 0.f || IsUntouchable() || IsDead()) return 0.f;
    m_invulnerableSeconds = INVULNERABLE_SECONDS_AFTER_HIT;

    const WeaponKind weapon = m_weapons.GetHeld();
    const float absorbed = m_shield.Absorb(damage);
    const float damageTaken = damage - absorbed;
    m_health = Max(0.f, m_health - damageTaken);
    if (damageTaken > 0.f) m_recorder.Record(ActionKind::DamageTaken, damageTaken, weapon);
    if (absorbed <= 0.f) return 0.f;

    m_recorder.Record(ActionKind::HitsWhileShielded, 1.f, weapon);
    if (!m_skills.Knows(SkillId::ReflectingShield)) return 0.f;
    m_skills.RecordUse(SkillId::ReflectingShield);
    return absorbed * SkillDefinition::Get(SkillId::ReflectingShield).m_effectAmount *
           m_skills.GetPowerMultiplier(SkillId::ReflectingShield);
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
bool Player::IsUntouchable() const
{
    return m_slottedAbilities.IsUntouchable();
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
    return m_loadouts.Get(m_weapons.GetHeld());
}

//-----------------------------------------------------------------------------------------
const FollowUpWindow& Player::GetFollowUp() const
{
    return m_followUp;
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
const RotationResources& Player::GetRotation() const
{
    return m_rotation;
}

//-----------------------------------------------------------------------------------------
CombatStyle Player::GetCombatStyle() const
{
    return m_combatStyle;
}

//-----------------------------------------------------------------------------------------
void Player::Render(const Rgba8& color) const
{
    const WeaponDefinition& weapon = WeaponDefinition::Get(m_weapons.GetHeld());
    const bool isFlashing = m_invulnerableSeconds > 0.f &&
                            static_cast<int>(m_invulnerableSeconds * 20.f) % 2 == 0;
    Rgba8 bodyColor = isFlashing ? Rgba8::WHITE : color;
    if (IsDead()) bodyColor = Rgba8::FromHex(0x5A5F66FF);
    if (IsUntouchable()) bodyColor = bodyColor.WithAlpha(110);

    if (m_slottedAbilities.IsMovementBurstActive())
    {
        const Vec2 trail = m_slottedAbilities.GetMovementBurstVelocity() * -0.04f;
        g_theRenderer->DrawDisc(Disc2(m_position + trail, RADIUS - 2.f), color.WithAlpha(0x50));
        g_theRenderer->DrawDisc(Disc2(m_position + trail * 2.f, RADIUS - 5.f), color.WithAlpha(0x28));
    }
    if (const std::optional<SkillEffect> movement = m_followUp.GetOpenMovement())
    {
        const SkillId followUp = *movement == SkillEffect::Dash ? SkillId::DashStrike
                                                                : SkillId::RollStrike;
        if (m_skills.Knows(followUp))
        {
            const Rgba8 followUpColor = *SkillDefinition::Get(followUp).m_attack.color;
            g_theRenderer->DrawDiscOutline(Disc2(m_position, RADIUS + 3.f), followUpColor, 2.f, 24);
        }
    }
    g_theRenderer->DrawDisc(GetBody(), bodyColor);
    m_shield.Render(GetBody());
    g_theRenderer->DrawLine(m_position, m_position + m_aimDirection * (RADIUS + 14.f),
                            weapon.m_color, 5.f);

    RenderCastBar();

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
    if (isMoving) m_recorder.Record(ActionKind::MovingSeconds, seconds);

    float walkSpeed = WALK_SPEED;
    if (m_slottedAbilities.IsSpinning()) walkSpeed *= SPINNING_WALK_FRACTION;
    if (m_slottedAbilities.IsCasting()) walkSpeed *= SlottedAbilityController::CASTING_WALK_FRACTION;
    const Vec2 velocity = m_slottedAbilities.IsMovementBurstActive()
                              ? m_slottedAbilities.GetMovementBurstVelocity()
                              : command.moveDirection * walkSpeed;
    m_position += velocity * seconds;
}

//-----------------------------------------------------------------------------------------
void Player::LearnFromHits(const HitTally& tally, bool areWardsUp, bool isMoving, float seconds)
{
    m_damageDone.Add(tally.GetDamage());
    const WeaponKind weapon = m_weapons.GetHeld();
    const int basicHits = tally.GetHits(AttackSource::BasicAttack);
    if (basicHits > 0 && m_combatStyle == CombatStyle::LearnByUse)
    {
        m_slottedAbilities.ShortenCooldowns(COOLDOWN_SECONDS_PER_BASIC_HIT * basicHits);
    }
    if (basicHits > 0 && m_combatStyle == CombatStyle::Rotation) m_rotation.OnBasicAttackLanded();

    const int wardHits = tally.GetHits(AttackSource::Wards);
    if (wardHits > 0)
    {
        m_recorder.Record(ActionKind::WardHits, static_cast<float>(wardHits), weapon);
        if (m_skills.Knows(SkillId::MoreWards)) m_skills.RecordUse(SkillId::MoreWards);
    }
    if (areWardsUp && isMoving)
    {
        m_recorder.Record(ActionKind::MovingWithWardsSeconds, seconds, weapon);
    }
    if (tally.GetCrowdedWaves() > 0)
    {
        m_recorder.Record(ActionKind::CrowdedWaves, static_cast<float>(tally.GetCrowdedWaves()), weapon);
        if (m_skills.Knows(SkillId::WideShockwave)) m_skills.RecordUse(SkillId::WideShockwave);
    }
}

//-----------------------------------------------------------------------------------------
void Player::TickAim(const PlayerCommand& command)
{
    const Vec2 towardAim = command.aimWorldPosition - m_position;
    if (towardAim.GetLengthSquared() > 1.f) m_aimDirection = towardAim.GetNormalized();
}

//-----------------------------------------------------------------------------------------
void Player::RenderCastBar() const
{
    const std::optional<SkillId> casting = m_slottedAbilities.GetCastingSkill();
    if (!casting) return;

    constexpr float WIDTH = 70.f;
    constexpr float HEIGHT = 7.f;
    constexpr float GAP_ABOVE_HEAD = 14.f;
    const Rgba8 castColor = Rgba8::FromHex(0xB38CFFFF);
    const Rect bar(m_position.x - WIDTH * 0.5f, m_position.y - RADIUS - GAP_ABOVE_HEAD - HEIGHT, WIDTH, HEIGHT);
    g_theRenderer->DrawRect(bar, Rgba8(0, 0, 0, 170));
    g_theRenderer->DrawRect(Rect(bar.x, bar.y, bar.w * m_slottedAbilities.GetCastFraction(), bar.h), castColor);
    g_theRenderer->DrawRectOutline(bar, Rgba8::FromHex(0xFFFFFF80), 1.f);

    const char* name = SkillDefinition::Get(*casting).m_name;
    const Vec2 nameSize = BitmapFont::GetTextDimensions(name, 1.f);
    g_theRenderer->DrawText(Vec2(m_position.x - nameSize.x * 0.5f, bar.y - nameSize.y - 2.f).GetRounded(), name,
                            castColor, 1.f);
}

//-----------------------------------------------------------------------------------------
const DamageLedger& Player::GetDamageDone() const
{
    return m_damageDone;
}
