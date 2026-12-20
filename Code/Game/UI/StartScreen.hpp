#pragma once

#include <optional>

#include "Game/Run/CombatStyle.hpp"
#include "Game/Run/GameMode.hpp"
#include "Game/Weapons/WeaponKind.hpp"

struct RunChoice
{
    GameMode m_mode = GameMode::Survival;
    CombatStyle m_style = CombatStyle::LearnByUse;
    WeaponKind m_weapon = WeaponKind::Greatsword;
};

//-----------------------------------------------------------------------------------------
// The menu: pick a mode at the top (or press M) and a combat style (or press C), then a
// weapon (click or number key), which starts the run.
//-----------------------------------------------------------------------------------------
class StartScreen
{
public:
    std::optional<RunChoice> Show();

private:
    void ShowModeChoice(float top);
    void ShowStyleChoice(float top);

    GameMode m_selectedMode = GameMode::Survival;
    CombatStyle m_selectedStyle = CombatStyle::LearnByUse;
};
