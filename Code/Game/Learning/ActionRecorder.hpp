#pragma once

#include <array>
#include <optional>

#include "Game/Learning/ActionKind.hpp"
#include "Game/Weapons/WeaponKind.hpp"

//-----------------------------------------------------------------------------------------
// Remembers what the player has been doing.
//
// Each action keeps two numbers. The lifetime total only grows. The habit score fades by
// half every HABIT_HALF_LIFE_SECONDS, so it reflects what the player does now: a style they
// stop using drifts back toward zero.
//
// An action recorded with a weapon counts for that weapon and for "any weapon"; one
// recorded without a weapon only counts for "any weapon".
//-----------------------------------------------------------------------------------------
class ActionRecorder
{
public:
    static constexpr float HABIT_HALF_LIFE_SECONDS = 90.f;

    void Record(ActionKind kind, float amount = 1.f,
                std::optional<WeaponKind> weapon = std::nullopt);
    void Update(float seconds);

    float GetHabitScore(ActionKind kind, std::optional<WeaponKind> weapon = std::nullopt) const;
    float GetLifetimeTotal(ActionKind kind, std::optional<WeaponKind> weapon = std::nullopt) const;

    static const char* GetActionName(ActionKind kind);

private:
    static constexpr int ANY_WEAPON_INDEX = WEAPON_KIND_COUNT;
    using PerWeaponScores = std::array<float, WEAPON_KIND_COUNT + 1>;

    static int GetWeaponIndex(std::optional<WeaponKind> weapon);

    std::array<PerWeaponScores, ACTION_KIND_COUNT> m_habitScores = {};
    std::array<PerWeaponScores, ACTION_KIND_COUNT> m_lifetimeTotals = {};
};
