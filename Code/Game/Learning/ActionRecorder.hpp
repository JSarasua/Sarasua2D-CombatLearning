#pragma once

#include <array>

#include "Game/Learning/ActionKind.hpp"

//-----------------------------------------------------------------------------------------
// Remembers what the player has been doing.
//
// Each action keeps two numbers. The lifetime total only grows. The habit score fades by
// half every HABIT_HALF_LIFE_SECONDS, so it reflects what the player does now: a style they
// stop using drifts back toward zero.
//-----------------------------------------------------------------------------------------
class ActionRecorder
{
public:
    static constexpr float HABIT_HALF_LIFE_SECONDS = 90.f;

    void Record(ActionKind kind, float amount = 1.f);
    void Update(float seconds);

    float GetHabitScore(ActionKind kind) const;
    float GetLifetimeTotal(ActionKind kind) const;

    static const char* GetActionName(ActionKind kind);

private:
    std::array<float, ACTION_KIND_COUNT> m_habitScores = {};
    std::array<float, ACTION_KIND_COUNT> m_lifetimeTotals = {};
};
