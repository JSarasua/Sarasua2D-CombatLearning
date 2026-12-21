#pragma once

#include <optional>

#include "Game/Input/PlayerCommand.hpp"

class Run;

//-----------------------------------------------------------------------------------------
// Plays the game without a person, for checking a build from a script. It circles, keeps
// away from crowds, aims at the nearest mob, stands still now and then, and changes how it
// attacks every PHASE_SECONDS so every learning rule gets exercised: spam clicking first,
// then holding. It dashes or rolls every few seconds and uses every ability it learns. In a
// mode with a route it follows the mode's guide point and works any lock or wall it reaches.
//-----------------------------------------------------------------------------------------
class AutoPilot
{
public:
    // Plays the player in this seat; in a party, it also goes to help a downed teammate.
    explicit AutoPilot(int seat = 0);

    PlayerCommand TakeCommandForTick(const Run& run, float tickSeconds);

private:
    Vec2 GetAwayFromCrowd(const Run& run) const;
    std::optional<Vec2> FindDownedTeammate(const Run& run) const;
    Vec2 SteerAroundObstacles(const Run& run, const Vec2& desiredDirection);
    void UseSlottedAbilities(const Run& run, float tickSeconds, PlayerCommand& command);
    void PressPrimaryAttack(PlayerCommand& command);
    void HoldPrimaryAttack(PlayerCommand& command);
    void ReleasePrimaryAttack(PlayerCommand& command);

    static constexpr float PHASE_SECONDS = 40.f;
    static constexpr float CROWD_AVOID_DISTANCE = 150.f;
    // How deep inside the revive radius the bot walks before it stops to revive.
    static constexpr float REVIVE_STAY_FRACTION = 0.5f;
    static constexpr float CIRCLE_RADIUS = 260.f;
    static constexpr float SECONDS_BETWEEN_CLICKS = 0.25f;
    static constexpr float SECONDS_PER_HOLD = 1.2f;
    static constexpr float SECONDS_BETWEEN_WEAPON_SWAPS = 20.f;
    static constexpr float SECONDS_PER_CHARGE = 1.1f;
    static constexpr float STANCE_CYCLE_SECONDS = 12.f;
    static constexpr float SECONDS_STANDING = 4.f;
    static constexpr float SECONDS_BETWEEN_MOVEMENT_ABILITIES = 2.f;

    int m_seat = 0;
    float m_elapsedSeconds = 0.f;
    float m_preferredTurnSide = 1.f;
    float m_secondsInCurrentPress = 0.f;
    float m_secondsSinceWeaponSwap = 0.f;
    float m_secondsCharging = 0.f;
    float m_secondsSinceMovementAbility = 0.f;
    bool m_isPrimaryDown = false;
};
