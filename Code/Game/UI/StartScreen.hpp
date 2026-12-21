#pragma once

#include <optional>

#include "Game/Run/CombatStyle.hpp"
#include "Game/Run/GameMode.hpp"
#include "Game/Weapons/WeaponKind.hpp"

// Who plays alongside you on this screen. A controller teammate joins by pressing Start.
enum class Teammate
{
    None,
    Controller,
    Bot,
    Count
};

constexpr int TEAMMATE_COUNT = static_cast<int>(Teammate::Count);

struct RunChoice
{
    GameMode m_mode = GameMode::Survival;
    CombatStyle m_style = CombatStyle::LearnByUse;
    WeaponKind m_weapon = WeaponKind::Greatsword;
    Teammate m_teammate = Teammate::None;
};

//-----------------------------------------------------------------------------------------
// The menu: pick a mode at the top (or press M), a combat style (or press C) and a teammate
// (or press T, or Start on a controller), then a weapon (click or number key), which starts
// the run. A teammate takes the weapon after yours.
//-----------------------------------------------------------------------------------------
class StartScreen
{
public:
    std::optional<RunChoice> Show();

private:
    void ShowModeChoice(float top);
    void ShowStyleChoice(float top);
    void ShowTeammateChoice(float top);
    static const char* GetTeammateName(Teammate teammate);

    GameMode m_selectedMode = GameMode::Survival;
    CombatStyle m_selectedStyle = CombatStyle::LearnByUse;
    Teammate m_selectedTeammate = Teammate::None;
};
