#include "Game/UI/StartScreen.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/String.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/UI/UISystem.hpp"
#include "Engine/Window/Window.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
std::optional<RunChoice> StartScreen::Show()
{
    constexpr float BUTTON_WIDTH = 300.f;
    constexpr float BUTTON_HEIGHT = 52.f;
    constexpr float ROW_HEIGHT = 66.f;
    constexpr float DESCRIPTION_GAP = 24.f;
    constexpr float ROW_WIDTH = 860.f;
    constexpr float TITLE_SCALE = 4.f;

    const Vec2 screenSize = g_theWindow->GetDimensions();
    const char* title = "CombatLearning";
    const Vec2 titleSize = BitmapFont::GetTextDimensions(title, TITLE_SCALE);
    g_theRenderer->DrawText(Vec2((screenSize.x - titleSize.x) * 0.5f, screenSize.y * 0.08f).GetRounded(),
                            title, Rgba8::WHITE, TITLE_SCALE);

    ShowModeChoice(screenSize.y * 0.18f);
    ShowStyleChoice(screenSize.y * 0.31f);
    ShowTeammateChoice(screenSize.y * 0.42f);

    const float left = (screenSize.x - ROW_WIDTH) * 0.5f;
    const float top = screenSize.y * 0.56f;
    g_theUI->DrawLabel(Vec2(left, top - 34.f), "Choose your weapon to start",
                       g_theUI->GetStyle().m_dimTextColor);

    std::optional<RunChoice> chosen;
    for (int index = 0; index < WEAPON_KIND_COUNT; ++index)
    {
        const WeaponKind kind = static_cast<WeaponKind>(index);
        const WeaponDefinition& weapon = WeaponDefinition::Get(kind);
        const Rect button(left, top + index * ROW_HEIGHT, BUTTON_WIDTH, BUTTON_HEIGHT);

        const KeyCode numberKey = static_cast<KeyCode>(static_cast<int>(KeyCode::Num1) + index);
        if (g_theUI->Button(button, String::Format("%d  %s", index + 1, weapon.m_name)) ||
            g_theInput->WasKeyJustPressed(numberKey))
        {
            chosen = RunChoice{m_selectedMode, m_selectedStyle, kind, m_selectedTeammate};
        }
        g_theRenderer->DrawRect(Rect(button.x - 8.f, button.y, 6.f, button.h), weapon.m_color);
        g_theUI->DrawLabel(Vec2(button.GetRight() + DESCRIPTION_GAP, button.y + 18.f),
                           weapon.m_description, g_theUI->GetStyle().m_dimTextColor);
    }
    return chosen;
}

//-----------------------------------------------------------------------------------------
void StartScreen::ShowModeChoice(float top)
{
    constexpr float BUTTON_WIDTH = 300.f;
    constexpr float BUTTON_HEIGHT = 52.f;
    constexpr float GAP = 20.f;
    const UIStyle& style = g_theUI->GetStyle();
    const float screenWidth = g_theWindow->GetDimensions().x;
    const float rowWidth = BUTTON_WIDTH * GAME_MODE_COUNT + GAP * (GAME_MODE_COUNT - 1);
    const float left = (screenWidth - rowWidth) * 0.5f;

    if (g_theInput->WasKeyJustPressed(KeyCode::M))
    {
        m_selectedMode = static_cast<GameMode>((static_cast<int>(m_selectedMode) + 1) % GAME_MODE_COUNT);
    }

    for (int index = 0; index < GAME_MODE_COUNT; ++index)
    {
        const GameMode mode = static_cast<GameMode>(index);
        const Rect button(left + index * (BUTTON_WIDTH + GAP), top, BUTTON_WIDTH, BUTTON_HEIGHT);
        if (g_theUI->Button(button, GameModeInfo::Get(mode).m_name)) m_selectedMode = mode;
        if (mode == m_selectedMode) g_theRenderer->DrawRectOutline(button, style.m_accentColor, 3.f);
    }

    const char* description = GameModeInfo::Get(m_selectedMode).m_description;
    const Vec2 size = BitmapFont::GetTextDimensions(description, style.m_textScale);
    g_theUI->DrawLabel(Vec2((screenWidth - size.x) * 0.5f, top + BUTTON_HEIGHT + 16.f).GetRounded(),
                       description, style.m_textColor);
    const char* hint = "M to switch mode";
    const Vec2 hintSize = BitmapFont::GetTextDimensions(hint, 1.f);
    g_theRenderer->DrawText(Vec2((screenWidth - hintSize.x) * 0.5f, top + BUTTON_HEIGHT + 44.f).GetRounded(),
                            hint, style.m_dimTextColor, 1.f);
}

//-----------------------------------------------------------------------------------------
void StartScreen::ShowStyleChoice(float top)
{
    constexpr float BUTTON_WIDTH = 300.f;
    constexpr float BUTTON_HEIGHT = 44.f;
    constexpr float GAP = 20.f;
    const UIStyle& style = g_theUI->GetStyle();
    const float screenWidth = g_theWindow->GetDimensions().x;
    const float rowWidth = BUTTON_WIDTH * COMBAT_STYLE_COUNT + GAP * (COMBAT_STYLE_COUNT - 1);
    const float left = (screenWidth - rowWidth) * 0.5f;

    if (g_theInput->WasKeyJustPressed(KeyCode::C))
    {
        m_selectedStyle = static_cast<CombatStyle>((static_cast<int>(m_selectedStyle) + 1) % COMBAT_STYLE_COUNT);
    }

    for (int index = 0; index < COMBAT_STYLE_COUNT; ++index)
    {
        const CombatStyle combatStyle = static_cast<CombatStyle>(index);
        const Rect button(left + index * (BUTTON_WIDTH + GAP), top, BUTTON_WIDTH, BUTTON_HEIGHT);
        if (g_theUI->Button(button, CombatStyleInfo::Get(combatStyle).m_name)) m_selectedStyle = combatStyle;
        if (combatStyle == m_selectedStyle) g_theRenderer->DrawRectOutline(button, style.m_accentColor, 3.f);
    }

    const String description =
        String::Format("%s   (C to switch)", CombatStyleInfo::Get(m_selectedStyle).m_description);
    const Vec2 size = BitmapFont::GetTextDimensions(description, 1.f);
    g_theRenderer->DrawText(Vec2((screenWidth - size.x) * 0.5f, top + BUTTON_HEIGHT + 12.f).GetRounded(),
                            description, style.m_dimTextColor, 1.f);
}

//-----------------------------------------------------------------------------------------
void StartScreen::ShowTeammateChoice(float top)
{
    constexpr float BUTTON_WIDTH = 220.f;
    constexpr float BUTTON_HEIGHT = 40.f;
    constexpr float GAP = 16.f;
    const UIStyle& style = g_theUI->GetStyle();
    const float screenWidth = g_theWindow->GetDimensions().x;
    const float rowWidth = BUTTON_WIDTH * TEAMMATE_COUNT + GAP * (TEAMMATE_COUNT - 1);
    const float left = (screenWidth - rowWidth) * 0.5f;
    const bool isControllerConnected = g_theInput->GetGamepad(0).IsConnected();

    if (g_theInput->WasKeyJustPressed(KeyCode::T))
    {
        m_selectedTeammate = static_cast<Teammate>((static_cast<int>(m_selectedTeammate) + 1) % TEAMMATE_COUNT);
    }
    if (g_theInput->GetGamepad(0).WasButtonJustPressed(GamepadButton::Start)) m_selectedTeammate = Teammate::Controller;

    for (int index = 0; index < TEAMMATE_COUNT; ++index)
    {
        const Teammate teammate = static_cast<Teammate>(index);
        const Rect button(left + index * (BUTTON_WIDTH + GAP), top, BUTTON_WIDTH, BUTTON_HEIGHT);
        if (g_theUI->Button(button, GetTeammateName(teammate))) m_selectedTeammate = teammate;
        if (teammate == m_selectedTeammate) g_theRenderer->DrawRectOutline(button, style.m_accentColor, 3.f);
    }

    String hint = "T to switch.  A teammate takes the weapon after yours; stand by them when they go down.";
    if (m_selectedTeammate == Teammate::Controller && !isControllerConnected)
    {
        hint = "Plug in a controller, or press T for a bot teammate.";
    }
    const Vec2 size = BitmapFont::GetTextDimensions(hint, 1.f);
    g_theRenderer->DrawText(Vec2((screenWidth - size.x) * 0.5f, top + BUTTON_HEIGHT + 10.f).GetRounded(), hint,
                            style.m_dimTextColor, 1.f);
}

//-----------------------------------------------------------------------------------------
const char* StartScreen::GetTeammateName(Teammate teammate)
{
    switch (teammate)
    {
    case Teammate::None: return "Solo";
    case Teammate::Controller: return "+ Controller player";
    case Teammate::Bot: return "+ Bot teammate";
    case Teammate::Count: break;
    }
    return "";
}
