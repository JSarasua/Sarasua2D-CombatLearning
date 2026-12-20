#pragma once

#include "Game/Input/PlayerCommand.hpp"

class Run;

//-----------------------------------------------------------------------------------------
// Plays the game without a person, for checking a build from a script. It circles, keeps
// away from crowds, aims at the nearest mob, and changes how it attacks every PHASE_SECONDS
// so every learning rule gets exercised: spam clicking first, then holding. It uses every
// ability it learns.
//-----------------------------------------------------------------------------------------
class AutoPilot
{
public:
    PlayerCommand TakeCommandForTick(const Run& run, float tickSeconds);

private:
    static Vec2 GetAwayFromCrowd(const Run& run);
    void UseSlottedAbilities(const Run& run, float tickSeconds, PlayerCommand& command);
    void PressPrimaryAttack(PlayerCommand& command);
    void HoldPrimaryAttack(PlayerCommand& command);
    void ReleasePrimaryAttack(PlayerCommand& command);

    static constexpr float PHASE_SECONDS = 40.f;
    static constexpr float CROWD_AVOID_DISTANCE = 150.f;
    static constexpr float CIRCLE_RADIUS = 260.f;
    static constexpr float SECONDS_BETWEEN_CLICKS = 0.25f;
    static constexpr float SECONDS_PER_HOLD = 1.2f;
    static constexpr float SECONDS_BETWEEN_WEAPON_SWAPS = 20.f;
    static constexpr float SECONDS_PER_CHARGE = 0.9f;

    float m_elapsedSeconds = 0.f;
    float m_secondsInCurrentPress = 0.f;
    float m_secondsSinceWeaponSwap = 0.f;
    float m_secondsCharging = 0.f;
    bool m_isPrimaryDown = false;
};
