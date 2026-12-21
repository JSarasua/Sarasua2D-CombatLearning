#include "Game/Input/AutoPilot.hpp"

#include <cmath>

#include "Game/Run/Run.hpp"

//-----------------------------------------------------------------------------------------
AutoPilot::AutoPilot(int seat)
    : m_seat(seat)
{
}

//-----------------------------------------------------------------------------------------
PlayerCommand AutoPilot::TakeCommandForTick(const Run& run, float tickSeconds)
{
    m_elapsedSeconds += tickSeconds;
    m_secondsInCurrentPress += tickSeconds;
    m_secondsSinceWeaponSwap += tickSeconds;

    PlayerCommand command;
    const Player& player = run.GetPlayer(m_seat);
    const Vec2 position = player.GetPosition();

    // Walk the tangent of a circle around the origin, steering back toward its rim.
    const float distanceFromCenter = position.GetLength();
    const Vec2 outward = distanceFromCenter > 1.f ? position / distanceFromCenter : Vec2::RIGHT;
    const Vec2 tangent = outward.GetRotatedQuarterTurn();
    const float rimCorrection = (CIRCLE_RADIUS - distanceFromCenter) / CIRCLE_RADIUS;
    const Vec2 awayFromCrowd = GetAwayFromCrowd(run);
    const std::optional<Vec2> downedTeammate = FindDownedTeammate(run);
    // Close enough to revive: stay put until they are up, since stepping away starts it over.
    const bool isReviving =
        downedTeammate && position.GetDistanceTo(*downedTeammate) < Party::REVIVE_RADIUS * REVIVE_STAY_FRACTION;
    const std::optional<Vec2> guidePoint =
        downedTeammate ? downedTeammate : run.GetMode().GetGuidePoint(position, run.GetWorld());
    const std::optional<InteractionPrompt>& prompt = run.GetInteractions().GetPrompt();
    command.interactButton.isDown = prompt.has_value();

    if (isReviving || (prompt && prompt->m_canProceed))
    {
        // Stand and revive, or work the lock or wall; the attacks below keep the crowd off.
    }
    else if (guidePoint)
    {
        const Vec2 towardGuide = (*guidePoint - position).GetNormalized();
        command.moveDirection = SteerAroundObstacles(run, (towardGuide + awayFromCrowd).GetNormalized());
    }
    else
    {
        const bool isStandingPhase = std::fmod(m_elapsedSeconds, STANCE_CYCLE_SECONDS) < SECONDS_STANDING;
        const bool isCrowded = awayFromCrowd.GetLength() > 0.3f;
        if (!isStandingPhase || isCrowded)
        {
            command.moveDirection =
                (tangent + outward * rimCorrection + awayFromCrowd * 2.f).GetNormalized();
        }
    }

    const Mob* target = run.GetMobs().FindNearest(position);
    command.aimWorldPosition = target ? target->GetPosition() : position + tangent;

    m_secondsSinceMovementAbility += tickSeconds;
    if (m_secondsSinceMovementAbility >= SECONDS_BETWEEN_MOVEMENT_ABILITIES &&
        command.moveDirection != Vec2::ZERO)
    {
        ButtonState& shift = command.GetSlotButton(AbilitySlot::Movement);
        shift.isDown = true;
        shift.wasPressed = true;
        m_secondsSinceMovementAbility = 0.f;
    }

    const bool isClickingPhase = static_cast<int>(m_elapsedSeconds / PHASE_SECONDS) % 2 == 0;
    if (isClickingPhase)
    {
        if (m_isPrimaryDown)
        {
            ReleasePrimaryAttack(command);
        }
        else if (m_secondsInCurrentPress >= SECONDS_BETWEEN_CLICKS)
        {
            PressPrimaryAttack(command);
        }
    }
    else
    {
        if (!m_isPrimaryDown)
        {
            PressPrimaryAttack(command);
        }
        else if (m_secondsInCurrentPress >= SECONDS_PER_HOLD)
        {
            ReleasePrimaryAttack(command);
        }
        else
        {
            HoldPrimaryAttack(command);
        }
    }

    UseSlottedAbilities(run, tickSeconds, command);

    if (m_secondsSinceWeaponSwap >= SECONDS_BETWEEN_WEAPON_SWAPS &&
        player.GetWeapons().GetCount() > 1)
    {
        command.weaponScrollSteps = 1;
        m_secondsSinceWeaponSwap = 0.f;
    }

    return command;
}

//-----------------------------------------------------------------------------------------
Vec2 AutoPilot::SteerAroundObstacles(const Run& run, const Vec2& desiredDirection)
{
    constexpr float LOOK_AHEAD = 40.f;
    constexpr float TURN_STEP_RADIANS = 0.44f;
    constexpr int TURN_STEPS = 7;
    const Disc2 body = run.GetPlayer(m_seat).GetBody();
    const auto isOpen = [&run, &body](const Vec2& direction) {
        return run.GetWorld().IsWalkable(Disc2(body.center + direction * LOOK_AHEAD, body.radius));
    };

    if (isOpen(desiredDirection)) return desiredDirection;
    // Keep turning the same way it last did, so it walks round an obstacle instead of
    // dithering in front of it.
    for (int step = 1; step <= TURN_STEPS; ++step)
    {
        for (float side : {m_preferredTurnSide, -m_preferredTurnSide})
        {
            const Vec2 turned = desiredDirection.GetRotatedRadians(side * TURN_STEP_RADIANS * step);
            if (!isOpen(turned)) continue;
            m_preferredTurnSide = side;
            return turned;
        }
    }
    return desiredDirection;
}

//-----------------------------------------------------------------------------------------
std::optional<Vec2> AutoPilot::FindDownedTeammate(const Run& run) const
{
    const Party& party = run.GetParty();
    for (int seat = 0; seat < party.GetSize(); ++seat)
    {
        if (seat != m_seat && !party.GetMember(seat).IsStanding()) return party.GetPlayer(seat).GetPosition();
    }
    return std::nullopt;
}

//-----------------------------------------------------------------------------------------
Vec2 AutoPilot::GetAwayFromCrowd(const Run& run) const
{
    const Vec2 position = run.GetPlayer(m_seat).GetPosition();
    Vec2 away;
    for (const Mob& mob : run.GetMobs().GetMobs())
    {
        const Vec2 fromMob = position - mob.GetPosition();
        const float distance = fromMob.GetLength();
        if (distance <= 0.f || distance >= CROWD_AVOID_DISTANCE) continue;
        away += fromMob / distance * (1.f - distance / CROWD_AVOID_DISTANCE);
    }
    return away.GetClampedLength(1.f);
}

//-----------------------------------------------------------------------------------------
void AutoPilot::UseSlottedAbilities(const Run& run, float tickSeconds, PlayerCommand& command)
{
    const AbilityLoadout& loadout = run.GetPlayer(m_seat).GetLoadout();
    for (AbilitySlot slot : {AbilitySlot::SecondaryAttack, AbilitySlot::Q, AbilitySlot::E,
                             AbilitySlot::R})
    {
        const std::optional<SkillId> skill = loadout.GetEquipped(slot);
        if (!skill) continue;

        // Like a player following the rotation: spend Momentum only once it is full.
        const SkillDefinition& definition = SkillDefinition::Get(*skill);
        const bool isMomentumFull = run.GetPlayer(m_seat).GetRotation().GetMomentum() >= RotationResources::MAX_MOMENTUM;
        if (definition.m_spendsMomentum && !isMomentumFull) continue;

        ButtonState& button = command.GetSlotButton(slot);
        if (definition.m_chargeSeconds <= 0.f)
        {
            button.isDown = true;
            button.wasPressed = true;
            continue;
        }

        // Charge abilities: hold, then let go once fully charged.
        m_secondsCharging += tickSeconds;
        if (m_secondsCharging >= SECONDS_PER_CHARGE)
        {
            button.wasReleased = true;
            m_secondsCharging = 0.f;
        }
        else
        {
            button.isDown = true;
            button.wasPressed = m_secondsCharging <= tickSeconds;
        }
    }
}

//-----------------------------------------------------------------------------------------
void AutoPilot::PressPrimaryAttack(PlayerCommand& command)
{
    ButtonState& button = command.GetSlotButton(AbilitySlot::PrimaryAttack);
    button.isDown = true;
    button.wasPressed = true;
    m_isPrimaryDown = true;
    m_secondsInCurrentPress = 0.f;
}

//-----------------------------------------------------------------------------------------
void AutoPilot::HoldPrimaryAttack(PlayerCommand& command)
{
    command.GetSlotButton(AbilitySlot::PrimaryAttack).isDown = true;
}

//-----------------------------------------------------------------------------------------
void AutoPilot::ReleasePrimaryAttack(PlayerCommand& command)
{
    command.GetSlotButton(AbilitySlot::PrimaryAttack).wasReleased = true;
    m_isPrimaryDown = false;
    m_secondsInCurrentPress = 0.f;
}
