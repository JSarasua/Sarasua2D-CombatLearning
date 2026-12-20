#pragma once

#include <optional>

#include "Game/Combat/AttackModifiers.hpp"
#include "Game/Learning/SkillDefinition.hpp"

class ActionRecorder;
class SkillBook;

//-----------------------------------------------------------------------------------------
// The moment after a dash or roll, when the next attack can become a follow-up strike.
//
// It stays open for the movement itself and a short while after. Any weapon attack in that
// time takes it: the habit is recorded either way, and if the matching follow-up skill is
// known, the attack is changed by it.
//-----------------------------------------------------------------------------------------
class FollowUpWindow
{
public:
    void Open(SkillEffect movement, float movementSeconds);
    void Tick(float seconds);

    AttackModifiers TakeForAttack(ActionRecorder& recorder, SkillBook& skills);

    std::optional<SkillEffect> GetOpenMovement() const;

private:
    static constexpr float SECONDS_AFTER_MOVEMENT = 0.6f;

    std::optional<SkillEffect> m_movement;
    float m_secondsLeft = 0.f;
};
