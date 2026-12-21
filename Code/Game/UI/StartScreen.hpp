#pragma once

#include <optional>

#include "Engine/Core/String.hpp"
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

// Playing online: host a new room, or join one by its code.
struct OnlineRequest
{
    bool m_isHosting = false;
    String m_code;
};

//-----------------------------------------------------------------------------------------
// The menu: pick a mode at the top (or press M), a combat style (or press C) and a teammate
// (or press T, or Start on a controller), then a weapon (click or number key), which starts
// the run. A teammate takes the weapon after yours.
//
// In the corner, Host online and Join online lead to a lobby instead; joining first asks
// for the room code. A message (why an online game ended, say) can be shown under the title.
//-----------------------------------------------------------------------------------------
class StartScreen
{
public:
    std::optional<RunChoice> Show();
    std::optional<OnlineRequest> TakeOnlineRequest();
    void SetMessage(const String& message);
    // Esc closes the code box first.
    bool CloseCodeEntry();

private:
    void ShowModeChoice(float top);
    void ShowStyleChoice(float top);
    void ShowTeammateChoice(float top);
    static const char* GetTeammateName(Teammate teammate);
    void ShowOnlineChoice();
    void ShowCodeEntry();

    GameMode m_selectedMode = GameMode::Survival;
    CombatStyle m_selectedStyle = CombatStyle::LearnByUse;
    Teammate m_selectedTeammate = Teammate::None;
    std::optional<OnlineRequest> m_onlineRequest;
    bool m_isEnteringCode = false;
    String m_typedCode;
    String m_message;
};
