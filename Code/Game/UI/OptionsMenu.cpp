#include "Game/UI/OptionsMenu.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/UI/UISystem.hpp"
#include "Engine/Window/Window.hpp"
#include "Game/PlayData/PlayDataSink.hpp"

//-----------------------------------------------------------------------------------------
std::optional<OptionsChoice> OptionsMenu::Show(bool isRunInProgress, const PlayDataSink& playData) const
{
    constexpr float TITLE_SCALE = 4.f;
    constexpr float BUTTON_WIDTH = 360.f;
    constexpr float BUTTON_HEIGHT = 48.f;
    constexpr float BUTTON_GAP = 14.f;

    const Vec2 screenSize = g_theWindow->GetDimensions();
    g_theRenderer->DrawRect(Rect(0.f, 0.f, screenSize.x, screenSize.y), Rgba8(0, 0, 0, 170));

    const char* title = isRunInProgress ? "Paused" : "Options";
    const Vec2 titleSize = BitmapFont::GetTextDimensions(title, TITLE_SCALE);
    float y = screenSize.y * 0.3f;
    g_theRenderer->DrawText(Vec2((screenSize.x - titleSize.x) * 0.5f, y).GetRounded(), title,
                            Rgba8::WHITE, TITLE_SCALE);

    const float left = (screenSize.x - BUTTON_WIDTH) * 0.5f;
    y += 80.f;
    std::optional<OptionsChoice> choice;
    if (g_theUI->Button(Rect(left, y, BUTTON_WIDTH, BUTTON_HEIGHT), "Resume (Esc)"))
    {
        choice = OptionsChoice::Resume;
    }
    if (isRunInProgress)
    {
        y += BUTTON_HEIGHT + BUTTON_GAP;
        if (g_theUI->Button(Rect(left, y, BUTTON_WIDTH, BUTTON_HEIGHT), "Leave run"))
        {
            choice = OptionsChoice::ReturnToTitle;
        }
    }
    if (PlayDataSink::CanShare())
    {
        y += BUTTON_HEIGHT + BUTTON_GAP;
        const char* label = playData.IsSharing() ? "Share play stats: On" : "Share play stats: Off";
        if (g_theUI->Button(Rect(left, y, BUTTON_WIDTH, BUTTON_HEIGHT), label)) choice = OptionsChoice::ToggleSharing;
        g_theRenderer->DrawText(Vec2(left, y + BUTTON_HEIGHT + 4.f),
                                "Anonymous: how runs go, to balance the game. Nothing about you.",
                                g_theUI->GetStyle().m_dimTextColor, 1.f);
        y += 14.f;
    }
    if (CanQuitGame())
    {
        y += BUTTON_HEIGHT + BUTTON_GAP;
        if (g_theUI->Button(Rect(left, y, BUTTON_WIDTH, BUTTON_HEIGHT), "Quit game"))
        {
            choice = OptionsChoice::QuitGame;
        }
    }
    return choice;
}

//-----------------------------------------------------------------------------------------
bool OptionsMenu::CanQuitGame()
{
#if defined(__EMSCRIPTEN__)
    return false;
#else
    return true;
#endif
}
