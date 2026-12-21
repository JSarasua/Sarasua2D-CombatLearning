#include "Game/UI/LobbyScreen.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/String.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/UI/UISystem.hpp"
#include "Engine/Window/Window.hpp"
#include "Game/Network/OnlineSession.hpp"
#include "Game/Run/Party.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
void LobbyScreen::Show(OnlineSession& session) const
{
    constexpr float CODE_SCALE = 5.f;
    const Vec2 screenSize = g_theWindow->GetDimensions();
    const UIStyle& style = g_theUI->GetStyle();
    const float left = screenSize.x * 0.5f - 420.f;

    if (session.GetPhase() == OnlinePhase::Connecting)
    {
        const char* text = "Connecting...";
        const Vec2 size = BitmapFont::GetTextDimensions(text, 3.f);
        g_theRenderer->DrawText(((screenSize - size) * 0.5f).GetRounded(), text, Rgba8::WHITE, 3.f);
        return;
    }

    g_theUI->DrawLabel(Vec2(left, screenSize.y * 0.07f), "Room code", style.m_dimTextColor);
    g_theRenderer->DrawText(Vec2(left, screenSize.y * 0.07f + 26.f).GetRounded(), session.GetCode(), Rgba8::WHITE,
                            CODE_SCALE);
    g_theUI->DrawLabel(Vec2(left, screenSize.y * 0.07f + 80.f),
                       "Friends choose Join online on the title screen and type this code.",
                       style.m_dimTextColor);

    ShowPlayers(session, left, screenSize.y * 0.30f);
    ShowWeaponChoice(session, left + 440.f, screenSize.y * 0.30f);
    ShowHostChoices(session, left, screenSize.y * 0.72f);
}

//-----------------------------------------------------------------------------------------
void LobbyScreen::ShowPlayers(const OnlineSession& session, float left, float top) const
{
    constexpr float ROW_HEIGHT = 34.f;
    const UIStyle& style = g_theUI->GetStyle();
    g_theUI->DrawLabel(Vec2(left, top), String::Format("Players  %d / %d", static_cast<int>(session.GetLobby().size()),
                                                       OnlineSession::MAX_PLAYERS),
                       style.m_dimTextColor);
    int row = 0;
    for (const auto& [seat, weapon] : session.GetLobby())
    {
        const float y = top + 34.f + static_cast<float>(row) * ROW_HEIGHT;
        g_theRenderer->DrawRect(Rect(left, y, 8.f, 24.f), Party::GetColor(row));
        String line = String::Format("P%d  %s", row + 1, WeaponDefinition::Get(weapon).m_name);
        if (seat == 0) line += "  (host)";
        if (seat == session.GetMyRelaySeat()) line += "  (you)";
        g_theUI->DrawLabel(Vec2(left + 18.f, y + 2.f), line);
        ++row;
    }
}

//-----------------------------------------------------------------------------------------
void LobbyScreen::ShowWeaponChoice(OnlineSession& session, float left, float top) const
{
    constexpr float BUTTON_WIDTH = 260.f;
    constexpr float BUTTON_HEIGHT = 44.f;
    constexpr float ROW_HEIGHT = 54.f;
    const UIStyle& style = g_theUI->GetStyle();
    g_theUI->DrawLabel(Vec2(left, top), "Your weapon", style.m_dimTextColor);

    const auto mine = session.GetLobby().find(session.GetMyRelaySeat());
    for (int index = 0; index < WEAPON_KIND_COUNT; ++index)
    {
        const WeaponKind kind = static_cast<WeaponKind>(index);
        const WeaponDefinition& weapon = WeaponDefinition::Get(kind);
        const Rect button(left, top + 34.f + static_cast<float>(index) * ROW_HEIGHT, BUTTON_WIDTH, BUTTON_HEIGHT);
        const KeyCode numberKey = static_cast<KeyCode>(static_cast<int>(KeyCode::Num1) + index);
        if (g_theUI->Button(button, String::Format("%d  %s", index + 1, weapon.m_name)) ||
            g_theInput->WasKeyJustPressed(numberKey))
        {
            session.ChooseWeapon(kind);
        }
        g_theRenderer->DrawRect(Rect(button.x - 8.f, button.y, 6.f, button.h), weapon.m_color);
        if (mine != session.GetLobby().end() && mine->second == kind)
        {
            g_theRenderer->DrawRectOutline(button, style.m_accentColor, 3.f);
        }
    }
}

//-----------------------------------------------------------------------------------------
void LobbyScreen::ShowHostChoices(OnlineSession& session, float left, float top) const
{
    const UIStyle& style = g_theUI->GetStyle();
    const String settings = String::Format("Mode: %s      Style: %s", GameModeInfo::Get(session.GetMode()).m_name,
                                           CombatStyleInfo::Get(session.GetStyle()).m_name);
    g_theUI->DrawLabel(Vec2(left, top), settings);

    if (!session.IsHost())
    {
        g_theUI->DrawLabel(Vec2(left, top + 34.f), "Waiting for the host to start.   Esc to leave",
                           style.m_dimTextColor);
        return;
    }

    GameMode mode = session.GetMode();
    CombatStyle combatStyle = session.GetStyle();
    const Rect modeButton(left, top + 34.f, 200.f, 40.f);
    const Rect styleButton(left + 214.f, top + 34.f, 200.f, 40.f);
    const Rect startButton(left + 600.f, top + 20.f, 240.f, 60.f);
    if (g_theUI->Button(modeButton, "Mode (M)") || g_theInput->WasKeyJustPressed(KeyCode::M))
    {
        mode = static_cast<GameMode>((static_cast<int>(mode) + 1) % GAME_MODE_COUNT);
    }
    if (g_theUI->Button(styleButton, "Style (C)") || g_theInput->WasKeyJustPressed(KeyCode::C))
    {
        combatStyle = static_cast<CombatStyle>((static_cast<int>(combatStyle) + 1) % COMBAT_STYLE_COUNT);
    }
    session.ChooseSettings(mode, combatStyle);

    const bool isEnterPressed =
        g_theInput->WasKeyJustPressed(KeyCode::Enter) || g_theInput->WasKeyJustPressed(KeyCode::KeypadEnter);
    if (g_theUI->Button(startButton, "Start (Enter)") || isEnterPressed) session.StartRun();
    g_theUI->DrawLabel(Vec2(left, top + 88.f), "Esc to close the room", style.m_dimTextColor);
}
