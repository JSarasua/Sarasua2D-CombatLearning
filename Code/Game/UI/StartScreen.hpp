#pragma once

#include <optional>

#include "Game/Run/GameMode.hpp"
#include "Game/Weapons/WeaponKind.hpp"

struct RunChoice
{
    GameMode m_mode = GameMode::Survival;
    WeaponKind m_weapon = WeaponKind::Greatsword;
};

//-----------------------------------------------------------------------------------------
// The menu: pick a mode at the top (or press M), then a weapon (click or number key), which
// starts the run.
//-----------------------------------------------------------------------------------------
class StartScreen
{
public:
    std::optional<RunChoice> Show();

private:
    void ShowModeChoice(float top);

    GameMode m_selectedMode = GameMode::Survival;
};
