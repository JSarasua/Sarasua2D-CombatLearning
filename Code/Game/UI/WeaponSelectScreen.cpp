#include "Game/UI/WeaponSelectScreen.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/String.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/UI/UISystem.hpp"
#include "Engine/Window/Window.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
std::optional<WeaponKind> WeaponSelectScreen::Show() const
{
    constexpr float BUTTON_WIDTH = 300.f;
    constexpr float BUTTON_HEIGHT = 52.f;
    constexpr float ROW_HEIGHT = 72.f;
    constexpr float DESCRIPTION_GAP = 24.f;
    constexpr float ROW_WIDTH = 860.f;
    constexpr float TITLE_SCALE = 4.f;

    const Vec2 screenSize = g_theWindow->GetDimensions();
    const char* title = "Choose your weapon";
    const Vec2 titleSize = BitmapFont::GetTextDimensions(title, TITLE_SCALE);
    g_theRenderer->DrawText(Vec2((screenSize.x - titleSize.x) * 0.5f, screenSize.y * 0.2f)
                                .GetRounded(),
                            title, Rgba8::WHITE, TITLE_SCALE);

    const float left = (screenSize.x - ROW_WIDTH) * 0.5f;
    const float top = screenSize.y * 0.35f;

    std::optional<WeaponKind> chosen;
    for (int index = 0; index < WEAPON_KIND_COUNT; ++index)
    {
        const WeaponKind kind = static_cast<WeaponKind>(index);
        const WeaponDefinition& weapon = WeaponDefinition::Get(kind);
        const Rect button(left, top + index * ROW_HEIGHT, BUTTON_WIDTH, BUTTON_HEIGHT);

        if (g_theUI->Button(button, String::Format("%d  %s", index + 1, weapon.m_name)))
        {
            chosen = kind;
        }
        g_theRenderer->DrawRect(Rect(button.x - 8.f, button.y, 6.f, button.h), weapon.m_color);
        g_theUI->DrawLabel(Vec2(button.GetRight() + DESCRIPTION_GAP, button.y + 18.f),
                           weapon.m_description, g_theUI->GetStyle().m_dimTextColor);

        const KeyCode numberKey = static_cast<KeyCode>(static_cast<int>(KeyCode::Num1) + index);
        if (g_theInput->WasKeyJustPressed(numberKey))
        {
            chosen = kind;
        }
    }
    return chosen;
}
